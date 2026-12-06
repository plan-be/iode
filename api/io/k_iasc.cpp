/**
 *  @header4iode
 * 
 *  Functions to import variables and comments in ASCII format. 
 *  
 *  VAR format (sample is required)
 *  -------------------------------
 *	    sample 1980Y1 1990Y1
 *	    A 1 2 3 na na 4 5
 *	    B 0.1 0.2 -3.14
 *	    .....
 *
 *  CMT format (sample is required)
 *  -------------------------------
 *      A "Description of A" 
 *      B "..."
 *      ...
 *  
 *  List of functions 
 *  -----------------
 *      int read_header(Tokenizer& tok, Sample* smpl)                            Reads the sample (required) in an ASCII variable file.
 *      int read_variable(Tokenizer& tok, char* name, int dim, double* vector) Reads a VAR name and values in an ASCII variable file format. 
 *      int read_header(ImportFromFile* impdef, char* file, int lang)               Opens an ASCII comment file for reading with the YY library functions. 
 *      int read_comment(char* name, char** cmt)                            Reads one comment on the open tokenizer.
 */
#include "api/k_super.h"
#include "api/utils/tokenizer.h"
#include "api/time/period.h"
#include "api/time/sample.h"
#include "api/io/import.h"


/**
 *  Reads the sample (required) in an ASCII variable file.
 *  
 *  @param [in, out] Tokenizer& tok     open tokenizer
 *  @param [out]     Sample*    smpl read Sample on the tokenizer
 *  @return          int        0 on success, -1 if there is an error in the sample
 */
int ImportObjsASCII::read_header(Tokenizer& tok, Sample* smpl)
{
    if(tok.lex() != ASC_SMPL)  
        return -1;

    std::shared_ptr<Sample> rsmpl = tok.read_smpl();
    if(!rsmpl) 
        return -1;

    memcpy(smpl, rsmpl.get(), sizeof(Sample));
    return 0;
}

/**
 *  Reads a VAR name and values in an ASCII variable file format. 
 *       name val1 val2... 
 *  where val<n> is a double or the string na for IODE_NAN values.
 *   
 *  @param [in, out]    Tokenizer& tok     open tokenizer
 *  @param [out]        char*       name    name of the variable (read on tok)
 *  @param [in]         int         dim     nb of elements to read (=sample size)
 *  @param [in, out]    double*  vector  read values (IODE_NAN for na values)
 *  @return             int                 0 on success, -1 if EOF is reached before the VAR name
 */
int ImportObjsASCII::read_variable(Tokenizer& tok, char* name, int dim, double* vector)
{
    int i;

    while(1) {
        switch(tok.lex())  {
            case TOKEN_EOF :
                return -1;
            case TOKEN_WORD :
                if(strcmp(tok.string_value().c_str(), "na") == 0) continue;

                SCR_strlcpy((unsigned char*) name, (unsigned char*) tok.string_value().c_str(), 79); /* JMP 13-02-2013 */
                name[80] = '\0';
                for(i = 0; i < dim; i++) vector[i] = tok.read_real();
                return 0;
        }
    }
} 


// Ascii comments 

/**
 *  Opens an ASCII comment file for reading with a Tokenizer (case sensitive).
 *
 *  @param [in] char*   file       input filename
 *  @param [in] int     lang       language (unused)
 *
 *  @return     int             0 on success, -1 on error
 */
int ImportCommentsASCII::read_header(char* file, int lang)
{
    SCR_strip((unsigned char*) file);
    AYY = std::make_unique<Tokenizer>(file, TOKEN_FILE, imp_keys);
    if(!AYY->is_open())
    {
        AYY.reset();
        kerror(0,std::format("Cannot open '{}'", file));
        return -1;
    }
    AYY->set_case_sensitive(true);

    return 0;
}

/**
 *  Reads one comment on the open tokenizer.
 *
 *  @param [out] char*       name   read name of the comment
 *  @param [out] char**      cmt    allocated read comment
 *  @globals     Tokenizer AYY    tokenizer (opened by read_header())
 *  @return      int                0 on success, -1 on error
 */
int ImportCommentsASCII::read_comment(char* name, char** cmt)
{
    Tokenizer& tok = *AYY;
    int     key;

    key = tok.lex();
    if(key == TOKEN_EOF) goto err;

    if(key == TOKEN_WORD || key == TOKEN_STRING) {
        SCR_strlcpy((unsigned char*) name, (unsigned char*) tok.string_value().c_str(), 79); /* JMP 13-02-2013 */
        name[80] = '\0';
    }
    else goto err;

    key = tok.lex();
    if(key == TOKEN_EOF) return -1;

    if(key == TOKEN_WORD || key == TOKEN_STRING)
        *cmt = (char*) SCR_stracpy((unsigned char*) tok.string_value().c_str());
    else goto err;

    return 0;

err :
    return -1;
}
