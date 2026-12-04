/**
 *  @header4iode
 * 
 *  Functions to import variables in rotated ASCII format.
 *  
 *  VAR format (sample is required)
 *  -------------------------------
 *  	sample 1980Y1 1990Y1
 *  	A B C
 *  	1 2 3
 *      4.2 na 5.4
 *  	na na 4 
 *  	.....
 *  
 *  List of functions 
 *  -----------------
 *      int read_header(Tokenizer& tok, Sample* smpl)                               Reads the sample (required) and the list of VARs in a rotated ASCII variable file.
 *      int read_variable(Tokenizer& tok, char* name, int* shift, double* value) Reads one value in an ASCII variable file format. 
 *      int close()                                                      Frees the allocated vars during the rotated ASCII file import session.
 */
#include "api/utils/tokenizer.h"
#include "api/time/period.h"
#include "api/time/sample.h"
#include "api/io/import.h"


/**
 *  Reads the sample (required) and the list of VARs in a rotated ASCII variable file.
 *  Stores the list of VAR names (to be read) in RASC_toc.
 *    
 *  @param [in, out] Tokenizer& tok     open tokenizer
 *  @param [out]     Sample*    smpl read Sample on the tokenizer
 *  @return          int        0 on success, -1 if there is an error in the sample
 */
int ImportObjsRevertASCII::read_header(Tokenizer& tok, Sample* smpl)
{
    if(tok.lex() != ASC_SMPL) 
        return -1;

    std::shared_ptr<Sample> rsmpl = tok.read_smpl();
    if(!rsmpl) 
        return -1;
    
    memcpy(smpl, rsmpl.get(), sizeof(Sample));

    int done = 0;
    RASC_toc.clear();
    while(!done)
    {
        switch(tok.lex())
        {
            case TOKEN_EOF :
                RASC_toc.clear();
                return -1;
            case TOKEN_WORD :
                RASC_toc.push_back(std::string(tok.string_value().c_str()));
                break;
            default :
                tok.unread();
                done = 1;
                break;
        }
    }

    return 0;
}

/**
 *  Reads one value in an ASCII variable file format. 
 *      RASC_cv gives the position of the current VAR in RASC_toc table of names.
 *      RASC_cy gives the position of the current period 
 *  
 *  These 2 vars are adapted at each call.
 *   
 *  @param [in, out]    Tokenizer& tok     open tokenizer
 *  @param [out]        char*       name    name of the variable (= RASC_toc[RASC_cv])
 *  @param [out]        int*        shift   read period position 
 *  @param [in, out]    double*  value   read value (IODE_NAN for na values)
 *  @return             int                 0 on success, -1 if EOF is reached before the first value
 *                                          or if the file does not contain any VAR name
 */
int ImportObjsRevertASCII::read_numerical_value(Tokenizer& tok, char* name, int* shift, double* value)
{
    if(tok.lex() == TOKEN_EOF) return -1;
    else tok.unread();

    if(RASC_toc.empty())
        return -1;

    if(RASC_cv >= (int) RASC_toc.size()) {
        RASC_cv = 0;
        RASC_cy ++;
        *shift = RASC_cy;
    }
    strcpy(name, RASC_toc[RASC_cv].c_str());
    *value = tok.read_real();
    RASC_cv ++;

    return 0;
}

/**
 *  Frees the allocated vars during the rotated ASCII file import session.
 *  
 *  @return     int     O always
 *  
 */
int ImportObjsRevertASCII::close()
{
    RASC_toc.clear();
    RASC_cv = RASC_cy = 0;
    return 0;
}
