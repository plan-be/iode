/**
 * @header4iode
 * 
 * Functions to load and save ascii definitions of IODE EQ objects.
 *
 *     bool load_asc(const std::string& filename)
 *     bool save_asc(const std::string& filename)
 *
 */
#include "api/pch.h"
#include "api/b_errors.h"
#include "api/k_super.h"
#include "api/utils/utils.h"
#include "api/objs/objs.h"
#include "api/objs/pack.h"
#include "api/objs/equations.h"
#include "api/ascii/ascii.h"

/**
 * Keywords recognized by YYTokenizer::lex() in an EQS ascii file (.ae).
 */
static const std::vector<YYKeyword> EQS_KEYWORDS = {
    { "{",            EQ_ASCII_OPEN },
    { "}",            EQ_ASCII_CLOSE },
    { "BLOCK",        EQ_ASCII_BLK },
    { "COMMENT",      EQ_ASCII_CMT },
    { "DATE",         EQ_ASCII_DATE },
    { "INF",          EQ_ASCII_INF },
    { "INSTRUMENTS",  EQ_ASCII_INSTR },
    { "GLS",          EQ_ASCII_GLS },
    { "LSQ",          EQ_ASCII_LSQ },
    { "SAMPLE",       EQ_ASCII_SMPL },
    { "ZELLNER",      EQ_ASCII_ZEL },
    { "MAXLIK",       EQ_ASCII_MAXLIK },

    { "STDEV",        EQ_ASCII_STDEV },
    { "MEANY",        EQ_ASCII_MEANY },
    { "SSRES",        EQ_ASCII_SSRES },
    { "STDERR",       EQ_ASCII_STDERR },
    { "FSTAT",        EQ_ASCII_FSTAT },
    { "R2",           EQ_ASCII_R2 },
    { "R2ADJ",        EQ_ASCII_R2ADJ },
    { "DW",           EQ_ASCII_DW },
    { "LOGLIK",       EQ_ASCII_LOGLIK }
};


/**
 *  Reads on an opened YY stream (file or string) the ascii definition of an IODE EQ. 
 *  Subfn of load_asc().
 *   
 *  Splits the LEC expression in multiple lines of max 60 chars.
 *  
 *  @param [in, out]  yy      YYTokenizer&    stream to read data from
 *  @param [in]       name    std::string     equation name
 *  @return std::shared_ptr<Equation>         a new allocated EQ or nullptr on error
 */
static std::shared_ptr<Equation> read_eq(YYTokenizer& yy, const std::string& name)
{
    int keyw;
    std::string lec;

    std::string endo(name);
    IodeEquationMethod method = EQ_LSQ;
    
    if((keyw = yy.lex()) != EQ_ASCII_OPEN)
    {
        yy.unread();
        lec = K_wrap(K_read_str(yy).value_or(""), 60);
        if(lec.empty())
        {
            kerror(0, "%s: Expected LEC definition for equation '%s', [%s]",
                   lec.c_str(), name.c_str(), yy.error().c_str());
            return nullptr;
        }
        
        std::shared_ptr<Equation> eq_ptr = std::make_shared<Equation>(endo, lec, 
            method, "", "", "", "", "", false);
        return eq_ptr;
    }

    lec = K_wrap(K_read_str(yy).value_or(""), 60);
    if(lec.empty())
    {
        kerror(0, "%s: Expected LEC definition for equation '%s', [%s]",
               lec.c_str(), name.c_str(), yy.error().c_str());
        return nullptr;
    }

    bool exit = false;
    long date = 0L;
    std::string block;
    std::string comment;
    std::string instruments;
    std::shared_ptr<Sample> smpl = nullptr;
    float tests[EQS_NBTESTS] = { 0.0f };
    while(!exit) 
    {
        keyw = yy.lex();
        switch(keyw)
        {
            case YY_WORD :
            case YY_EOF  :
                yy.unread();
                [[fallthrough]];
            case EQ_ASCII_CLOSE:
                exit = true;
                break;
            
            case EQ_ASCII_DATE :            
                date = K_read_long(yy);
                break;

            case EQ_ASCII_LSQ :
                method = EQ_LSQ;
                break;
            case EQ_ASCII_ZEL :
                method = EQ_ZELLNER;
                break;
            case EQ_ASCII_INF :
                method = EQ_INSTRUMENTAL;
                break;
            case EQ_ASCII_GLS :
                method = EQ_GLS;
                break;
            case EQ_ASCII_MAXLIK :
                method = EQ_MAX_LIKELIHOOD;
                break;

            case EQ_ASCII_SMPL :
            {
                smpl = K_read_smpl(yy);
                if(!smpl)
                {
                    kerror(0, "Failed to read sample for equation '%s', [%s]", name.c_str(), yy.error().c_str());
                    return nullptr;
                }
                break;
            }

            case EQ_ASCII_BLK  :
            {
                block = K_read_str(yy).value_or("");
                if(block.empty())
                {
                    kerror(0, "Missing block value for equation '%s', [%s]", name.c_str(), yy.error().c_str());
                    return nullptr;
                }
                break;
            }

            case EQ_ASCII_CMT  :
            {
                comment = K_read_str(yy).value_or("");
                if(comment.empty())
                {
                    kerror(0, "Missing comment value for equation '%s', [%s]", name.c_str(), yy.error().c_str());
                    return nullptr;
                }
                break;
            }

            case EQ_ASCII_INSTR:
            {
                instruments = K_read_str(yy).value_or("");
                if(instruments.empty())
                {
                    kerror(0, "Missing instruments value for equation '%s', [%s]", name.c_str(), yy.error().c_str());
                    return nullptr;
                }
                break;
            }

            case EQ_ASCII_STDEV :
                tests[EQ_STDEV] = (float) K_read_real(yy);
                break;
            case EQ_ASCII_MEANY :
                tests[EQ_MEANY] = (float) K_read_real(yy);
                break;
            case EQ_ASCII_SSRES :
                tests[EQ_SSRES] = (float) K_read_real(yy);
                break;
            case EQ_ASCII_STDERR :
                tests[EQ_STDERR] = (float) K_read_real(yy);
                break;
            case EQ_ASCII_FSTAT :
                tests[EQ_FSTAT] = (float) K_read_real(yy);
                break;
            case EQ_ASCII_R2 :
                tests[EQ_R2] = (float) K_read_real(yy);
                break;
            case EQ_ASCII_R2ADJ :
                tests[EQ_R2ADJ] = (float) K_read_real(yy);
                break;
            case EQ_ASCII_DW :
                tests[EQ_DW] = (float) K_read_real(yy);
                break;
            case EQ_ASCII_LOGLIK :
                tests[EQ_LOGLIK] = (float) K_read_real(yy);
                break;

            default :
                kerror(0, "Incorrect entry for equation '%s':\n%s", name.c_str(), yy.error().c_str());
                break;
        }
    }

    Period from_period = (smpl.get() != nullptr) ? smpl->start_period : Period();
    Period to_period = (smpl.get() != nullptr) ? smpl->end_period : Period();
    std::shared_ptr<Equation> eq_ptr = std::make_shared<Equation>(endo, lec, 
        method, from_period.to_string(), to_period.to_string(), comment, instruments, 
        block, false);
    memcpy(eq_ptr->tests.data(), tests, EQS_NBTESTS * sizeof(float));
    eq_ptr->date = date;
    return eq_ptr;
}

/**
 *  Loads EQs from an ASCII file into a new KDB.
 *  
 *  Syntax of EQ ascii definitions 
 *  ------------------------------
 *  
 *     EQNAME {
 *        "LEC expression := LEC expression"
 *        [COMMENT "text" ]       free comment
 *        [{LSQ|ZELLNER|INF|GLS}] estimation method
 *        [Sample from to]                estimation sample
 *        [DATE yyyymmdd]                 date of estimation
 *        [BLOC "eq1;eq2;..."]            bloc of simultaneous estimated equations
 *        [INSTRUMENTS "lec1;lec2..."]    instruments for INF method
 *        [STDEV double]                  standard deviation
 *        [MEANY double]                  mean of left side term 
 *        [SSRES double]                  Sum of squares of residuals
 *        [STDERR double]                 Standard error
 *        [FSTAT double]                  F-Stat
 *        [R2 double]                     R-square
 *        [R2ADJ double]                  R-square adj
 *        [DW double]                     Durbin-Watson : 
 *        [LOGLIK double]                 Log likelihood : 
 *     }
 *  
 *  Example
 *  -------
 *  
 *  
 *    ACAF {
 *      	"(ACAF/VAF[-1]) :=acaf1+acaf2*GOSF[-1]+
 *             acaf4*(TIME=1995)"
 *      	LSQ
 *      	BLOCK "ACAF"
 *      	SAMPLE 1980Y1 1996Y1
 *      	DATE 19980612
 *      	STDEV 0.00426990026608109
 *      	MEANY 0.00818466581404209
 *      	SSRES 5.19944878760725e-05
 *      	STDERR 0.00192714610602707
 *      	FSTAT 32.273193359375
 *      	R2 0.8217613697052
 *      	R2ADJ 0.796298682689667
 *      	DW 2.32934594154358
 *      	LOGLIK 83.8075256347656
 *    }
 *    
 *    ACAG {
 *      	"ACAG := ACAG[-1]+r VBBP[-1]+(0.006*VBBP[-1]*(TIME=2001)-0.008*(TIME=2008))"
 *      	LSQ
 *      	BLOCK "ACAG"
 *      	COMMENT " "
 *     }
 *  
 *  
 *  Errors are displayed by a call to the function kerror().
 *  For each read equation, kmsg() is called to send a message to the user. 
 *  
 *  The implementations of kerror() and kmsg() depend on the context.
 *  
 *  @param [in] filename     char*   ascii file to be read or
 *                                   string containing the definition of the EQ 
*   @param [in]   db_global  int     1 for DB_GLOBAL, 0 for DB_STANDALONE
 *  @return                  KDB*    NULL or allocated KDB of EQs
 *  
 */
bool KDBEquations::load_asc(const std::string& filename)
{
    int cmpt = 0;

    std::string trim_filename = trim(filename);
    std::unique_ptr<YYTokenizer> yy = open_ascii(trim_filename, EQS_KEYWORDS);
    if(!yy)
    {
        std::string error_msg = "Cannot open file '" + trim_filename + "'";
        kwarning(error_msg.c_str());
        return false;
    }

    clear();  /* clear current KDB */

    /* READ FILE */
    while(1)
    {
        switch(yy->read())
        {
            case YY_COMMENT :
                break;
            case YY_EOF :
            {
                if(cmpt)
                {
                    std::string asc_filename = set_file_extension(trim_filename, ASCII_EQUATIONS);
                    this->set_fullpath(asc_filename);
                }
                return true;
            }
            case YY_WORD :
            {
                std::string name = ascii_object_name(*yy);
                std::shared_ptr<Equation> eq_ptr = read_eq(*yy, name);
                if(!eq_ptr)
                {
                    kwarning("%s : equation not defined", yy->error().c_str());
                    return false;
                }

                if(eq_ptr->block.empty())
                    eq_ptr->block = name;

                std::string key = this->to_key(name);
                try
                {
                    kmsg("Reading object %d : %s", cmpt+1, key.c_str());
                    this->add_obj_ptr(key, eq_ptr);
                    cmpt++;
                }
                catch(const std::exception&)
                {
                    kwarning("%s : %s", name.c_str(), L_error());
                }
                break;
            }
            default :
            {
                kwarning("Incorrect entry : %s", yy->error().c_str());
                break;
            }
        }
    }
}

/**
 *  Prints the value of a statistical test on fd. 
 *  If the value of the test is 0 or NaN , does not print anything. 
 *  
 *  @param [in, out]    fd      FILE*       output stream    
 *  @param [in]         txt     char*       keyword of the test (ex. "DW")
 *  @param [in]         val     double   value of the stat test
 *  @return 
 *  
 */

static void print_test(FILE* fd, char* txt, double val)
{
    if(val != 0 && IODE_IS_A_NUMBER(val)) fprintf(fd, "\t%s %.8lg\n", txt, val); /* JMP 05-09-2022 : .15 -> .8 */
    //if(val != 0 && IODE_IS_A_NUMBER(val)) fprintf(fd, "\t%s %lg\n", txt, val); /* JMP 05-09-2022 */
}

/**
 *  Saves on the stream fd the ascii representation of one EQ.

 *  @see read_eq() the detailed syntax of an ascii equation. 
 *  
 *  @param [in, out]    fd      FILE*       output stream    
 *  @param [in]         eq      Equation*   pointer to the EQ to print  
 *  @param [in]         name    char*       equation endo (i.e. equation name)
 *  
 */
static void print_eq(FILE* fd, std::shared_ptr<Equation> eq, const std::string& name)
{
    fprintf(fd, "{\n\t\"%s\"\n", (char*) eq->lec.c_str());

    switch(eq->method) 
    {
    case 0 :
        fprintf(fd, "\tLSQ\n");
        break;
    case 1 :
        fprintf(fd, "\tZELLNER\n");
        break;
    case 2 :
        fprintf(fd, "\tINF\n");
        break;
    case 3 :
        fprintf(fd, "\tGLS\n");
        break;
    case 4 :
        fprintf(fd, "\tMAXLIK\n");
        break;
    default: 
        fprintf(fd, "\t/* UNKNOWN ESTIMATION METHOD: %d*/\n", eq->method);
        break;
    }

    std::string block = trim(eq->block);
    if(block.empty()) 
        block = name;
    fprintf(fd, "\tBLOCK \"%s\"\n", eq->block.c_str());

    std::string comment = eq->get_comment_oem();
    comment = trim(comment);
    if(!comment.empty())
    {
        fprintf(fd, "\tCOMMENT ");
        SCR_fprintf_esc(fd, (char*) comment.c_str(), 1);
        fprintf(fd, "\n");
    }

    std::string instruments = eq->get_instruments_oem();
    instruments = trim(instruments);
    if(!instruments.empty())
        fprintf(fd, "\tINSTRUMENTS \"%s\"\n", instruments.c_str());

    // Estimated equation => Sample not null 30/10/2023
    if(eq->sample.nb_periods != 0) 
    {   
        std::string from = eq->sample.start_period.to_string();
        std::string to   = eq->sample.end_period.to_string();
        fprintf(fd, "\tSAMPLE %s %s\n", (char*) from.c_str(), (char*) to.c_str());
        
        //if(eq->date != 0L)
        fprintf(fd, "\tDATE %ld\n", eq->date);

        print_test(fd, "STDEV",  eq->tests[EQ_STDEV]);
        print_test(fd, "MEANY",  eq->tests[EQ_MEANY]);
        print_test(fd, "SSRES",  eq->tests[EQ_SSRES]);
        print_test(fd, "STDERR", eq->tests[EQ_STDERR]);
        print_test(fd, "FSTAT",  eq->tests[EQ_FSTAT]);
        print_test(fd, "R2",     eq->tests[EQ_R2]);
        print_test(fd, "R2ADJ",  eq->tests[EQ_R2ADJ]);
        print_test(fd, "DW",     eq->tests[EQ_DW]);
        print_test(fd, "LOGLIK", eq->tests[EQ_LOGLIK]);
    }
    
    fprintf(fd, "}\n");
}

/**
 *  Saves a KDB of EQs into an ascii file (.ae) or to the stdout.
 *  
 *  @see KE_load_asc() for the syntax. 
 *  
 *  @param [in] kdb         KDB*    KDB of EQs
 *  @param [in] filename    char*   name of the output file or "-" to write the result on the stdout.
 *  @return                 int     0 on success, -1 if the file cannot be written.
 *  
 */
bool KDBEquations::save_asc(const std::string& filename)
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

    bool success = true;
    for(const std::string& name : obj_names)
    {
        try
        {
            std::shared_ptr<Equation> eq_ptr = k_objs.at(name);
            fprintf(fd, "%s ", name.c_str());
            print_eq(fd, eq_ptr, name);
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
