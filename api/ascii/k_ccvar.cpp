#include "scr4.h"

#include "api/b_errors.h"
#include "api/k_super.h"
#include "api/objs/objs.h"
#include "api/objs/variables.h"
#include "api/ascii/ascii.h"


char* KDBVariables::CSV_SEP = 0;
char* KDBVariables::CSV_DEC = 0;
char* KDBVariables::CSV_NAN = 0;
char* KDBVariables::CSV_AXES = 0;
int   KDBVariables::CSV_NBDEC = 15;

/**
 *  Reads one series on the stream YY. Subfunction of load_yy().
 
 *  The series is read until the next token is neither a number nor the token "na" (not a number).
 *  The missing values till the end of the sample are fixed to na.
 *  
 *  @param [in, out] kdb    KDBVariables&   KDB of vars
 *  @param [in, out] tok    Tokenizer&    open stream
 *  @param [in]      name   std::string     name of the variable that will be read .
 *  @return                 int             0 on success, -1 if the var <name> cannot be created.
 *
 */
static int read_vec(KDBVariables& kdb, Tokenizer& tok, const std::string& name)
{
    std::shared_ptr<Sample> smpl = kdb.get_sample();
    if(!smpl)
    {
        kerror(0, std::format("{} : undefined sample", tok.error()));
        return -1;
    }
    int nb_periods = smpl->nb_periods;

    std::shared_ptr<Variable> var_ptr = std::make_shared<Variable>();
    
    /* READ AT MOST nobs OBSERVATIONS */
    var_ptr->reserve(nb_periods);
    for(int t = 0; t < nb_periods; t++)  
        var_ptr->push_back(tok.read_real());

    /* CONTINUE READING UNTIL END OF VALUES */
    while(1)
    {
        int keyw = tok.lex();
        if((keyw == TOKEN_WORD && tok.string_value() != "na") || keyw == TOKEN_EOF)
            break;
    }
    tok.unread();

    std::string key = kdb.to_key(name);
    try
    {
        kdb.add_obj_ptr(key, var_ptr);
    }
    catch(const std::exception&)
    {
        kerror(0, std::format("{} : unable to create {}", tok.error(), key));
        return -1;
    }

    return 0;
}

/**
 *  Subfn of load_asc().
 *  Reads ascii definitions of IODE variables from an opened YY stream and returns a new KDB*. 
 *  
 *  
 *  The YY stream must be opened and can be a file or a string.
 *  
 *  @see http://www.xon.be/scr4/libs1/libs157.htm for more information on YY.
 *    
 *  @param [in, out]    tok        Tokenizer&    stream to read data from
 *  @param [in]         ask        int             see load_asc_type_ask()
 */
static bool load_yy(KDBVariables& kdb, Tokenizer& tok, int ask)
{
    kdb.clear();

    // The keyword sample must be the first on the YY stream */
    // if not:
    //    - if ask == 1: the user must provide the sample via a call to kas->sample
    //    - else:        the function returns NULL
    std::shared_ptr<Sample> smpl = nullptr;
    if(tok.lex() != SMPL)
    {
        if(!ask)
        {
            kwarning(std::format("{} Expected sample definition", tok.error()));
            kdb.clear();
            return false;
        }
        else
        {
            tok.unread();
            smpl = kasksmpl();
        }
    }
    else 
        smpl = tok.read_smpl();

    if(!smpl) 
    {
        kdb.clear();
        return false;
    }
    
    kdb.set_sample(*smpl);

    int cmpt = 0;
    while(1)
    {
        switch(tok.lex())
        {
            case TOKEN_EOF :
                return true;
            case TOKEN_WORD :
            {
                if(smpl->nb_periods == 0)
                {
                    kwarning(std::format("{} : undefined sample", tok.error()));
                    kdb.clear();
                    return false;
                }
                std::string name = tok.object_name();
                kmsg(std::format("Reading object {} : {}", cmpt+1, name));
                if(read_vec(kdb, tok, name) == 0)
                    cmpt++;
                break;
            }
            default :
                kwarning(std::format("Incorrect entry : {}", tok.error()));
                break;
        }
    }
}

/**
 *  Loads variables from an ASCII file or from a string.
 *  
 *  @param [in] file_or_string char*  file or string to interpret
 *  @param [in] type        int    1 => file_or_string is a string containing the var definitions, 
 *                                 0 => file_or_string is a file name 
 *  @param [in] ask         int    1 => if and the sample definition is not present on the YY stream, calls kas->sample to get the sample from the user.
 *                                 0 => if and the sample definition is not present on the YY stream, quit the function and returns NULL
 *  @param [in] db_global    int   1 for DB_GLOBAL, 0 for DB_STANDALONE
 *  @return                  KDB*  NULL or new KDB of variables
 *  
 */
bool KDBVariables::load_asc_type_ask(const std::string& file_or_string, int type, int ask)
{
    int yytype;
    if(type == 0)
        yytype = K_ISFILE(file_or_string.c_str()) ? TOKEN_FILE : TOKEN_STDIN;
    else
        yytype = TOKEN_MEM;

    Tokenizer tok(file_or_string, yytype, VARIABLE_KEYWORDS);
    if(!tok.is_open())
    {
        kwarning(std::format("Cannot open '{}'", file_or_string));
        return false;
    }
    tok.set_case_sensitive(true);

    return load_yy(*this, tok, ask);
}

/**
 *  Loads variables from an ASCII file into a new KDB. On success, adds extension to ".av" to 
 *  filename in kd->filepath.
 *  
 *  @param [in] filename    char* ascii file to read
 *  @param [in] db_global   int   1 for DB_GLOBAL, 0 for DB_STANDALONE
 *  @return                 KDB*  NULL or new KDB of variables
 *  
 */
bool KDBVariables::load_asc(const std::string& filename)
{
    std::string trim_filename = trim(filename);
    std::string asc_filename = set_file_extension(trim_filename, ASCII_VARIABLES);

    bool success = load_asc_type_ask(asc_filename, 0, 0);

    if(success)
        this->set_fullpath(asc_filename);

    return success;
}

/**
 *  Prints the representation of one value on fd. For NaN value, prints "na". 
 *  
 *  @param [in, out]    fd      FILE *      output stream    
 *  @param [in]         val     double   value to print  
 *  @return 
 *  
 */
static void print_val(FILE* fd, double val)
{
    if(IODE_IS_A_NUMBER(val))
#ifdef REALD
        fprintf(fd, "%.15lg ", (double)(val)); /* JMP 09-04-98 */
#else
        fprintf(fd, "%.8lg ", (double)(val)); /* JMP 09-04-98 */
#endif
    else
        fprintf(fd, "na ");
}

/**
 *  Saves a KDB of vars into a ascii file (.av).
 *  
 *  @param [in] kdb         KDB*    KDB of vars to save in ascii.
 *  @param [in] filename    char*   name of the output file or "-" to write the result to the stdout.
 *  @return                 int     0 on success, -1 if the file cannot be written.
 *  
 */
bool KDBVariables::save_asc(const std::string& filename)
{
    FILE* fd;
    std::string error_msg;

    if(filename[0] == '-') 
        fd = stdout;
    else 
    {
        std::string trim_filename = trim(filename);
        std::string error_msg = "Cannot create '" + trim_filename + "'"; 
        char* c_filename = (char*) trim_filename.c_str();
        fd = fopen(c_filename, "w+");
        if(fd == 0)
        {
            kwarning(error_msg.c_str());
            return false;
        }
    }

    std::shared_ptr<Sample> smpl = this->get_sample();
    if(!smpl) 
    {
        kwarning("Cannot save the Variables to an ascii file -> sample is empty");
        if(filename[0] != '-')
            fclose(fd);
        return false;
    }
    fprintf(fd, "sample %s ", (char*) smpl->start_period.to_string().c_str());
    fprintf(fd, "%s\n", (char*) smpl->end_period.to_string().c_str());

    bool success = true;
    for(const std::string& name : obj_names) 
    {
        try
        {
            std::shared_ptr<Variable> var_ptr = k_objs.at(name);
            fprintf(fd, "%s ", name.c_str());
            for(const double& value: *var_ptr) 
                print_val(fd, value);
            fprintf(fd, "\n");
        }
        catch(const std::exception& e) 
        {
            error_msg += std::string(e.what());
            kwarning(error_msg.c_str());
            success = false;
        }
    }

    if(filename[0] != '-') 
        fclose(fd);

    return success;
}

/* --------------- CSV Files -------------------- */

/**
 *  Saves a KDB of variables in a csv file à la LArray.
 *  
 *  The following global variables can be modified to customize the output :
 *  
 *    - char *CSV_SEP = 0;       // cell separator     (default ",")
 *    - char *CSV_DEC = 0;       // decimal separator (default ".")
 *    - char *CSV_NAN = 0;       // NaN representation (default "")
 *    - char *CSV_AXES = 0;      // name of the axis for the variable name (default "var") or NULL for all variables
 *    - int  CSV_NBDEC = 15;     // number of decimals
 *  
 *  
 *  @param [in] kdb      KDB*       KDB of vars to save
 *  @param [in] filename char*      output file or "-" for stdout 
 *  @param [in] smpl     std::shared_ptr<Sample>    sample to save
 *  @param [in] varlist  char**     list of variables to save in the file
 *  @return 
 *  
 */
bool KDBVariables::save_csv(const std::string& filename, const std::vector<std::string>& varlist, std::shared_ptr<Sample> smpl)
{
    FILE        *fd;
    char        fmt[80], buf[256], *sep, *dec, *nan, *axes;
    double      *val;

    // Parameters : sep, dec, nbdec, nan,
    sep = this->CSV_SEP;
    dec = this->CSV_DEC;
    nan = this->CSV_NAN;
    // default cell separator and decimal separator
    // (the scr4 globals SCR_sLIST and SCR_sDECIMAL, which are never modified)
    // note: sep and dec are only read below: they never write into the string literals
    if(sep == 0 || sep[0] == 0)
        sep = (char*) ",";
    if(dec == 0 || dec[0] == 0)
        dec = (char*) ".";
    if(this->CSV_NBDEC < 0 || this->CSV_NBDEC > 15)
        strcpy(fmt, "%lg");
    else
        sprintf(fmt, "%%.%dlg", this->CSV_NBDEC);
    if(nan == 0) 
        nan = "";

    axes = this->CSV_AXES;
    if(axes == 0 || axes[0] == 0) 
        axes = "var";

    // sample : if CSV_Sample == NULL => tout le sample
    if(!smpl)
        smpl = this->get_sample();
    
    if(!smpl) 
    {
        kwarning("Cannot save the Variables to a CSV file -> sample is empty");
        return false;
    }

    // Open file
    if(filename[0] == '-') 
        fd = stdout;
    else 
    {
        std::string trim_filename = trim(filename);
        char* c_filename = (char*) trim_filename.c_str();
        fd = fopen(c_filename, "w+");
        if(fd == 0)
        {
            std::string error_msg = "Cannot create '" + trim_filename + "'";
            kwarning(error_msg.c_str());
            return false;
        }
    }

    // line 0
    fprintf(fd, "%s\\time", axes);
    for(int i = 0 ; i < smpl->nb_periods ; i++) 
    {
        if(smpl->start_period.periodicity == 'Y')
            fprintf(fd, "%s%d", sep, smpl->start_period.year + i);
        else 
        {
            Period period = smpl->start_period.shift(i);
            fprintf(fd, "%s%s", sep, (char*) period.to_string().c_str());
        }
    }
    fprintf(fd, "\n");

    // list of variables
    std::set<std::string> lst;
    if(varlist.size() == 0)
        lst = this->get_names();
    else
    {
        for(const std::string& var_name: varlist) 
            lst.insert(to_upper(var_name));
    }

    // next lines
    for(const std::string& var_name: lst) 
    {
        fprintf(fd, "%s", var_name.c_str());
        if(this->contains(var_name)) 
        {
            val = this->get_var_ptr(var_name);
            for(int j = 0; j < smpl->nb_periods; j++, val++) 
            {
                if(IODE_IS_A_NUMBER(*val)) 
                {
                    sprintf(buf, fmt, (double)(*val));
                    if(dec[0] != '.') SCR_replace((unsigned char *) buf, (unsigned char *) ".", (unsigned char *) dec);
                }
                else 
                    strcpy(buf, nan);
                fprintf(fd, "%s%s", sep, buf);
            }
        }
        fprintf(fd, "\n");
    }

    if(filename[0] != '-') 
        fclose(fd);

    return true;
}
