/**
 *  @header4iode
 * 
 *  Functions to import variables from the legacy PRN format (obsolete). 
 *  
 *  PRN VAR format
 *  --------------
 *  	"Name" 1960 1961 ... 1990
 *  	"A" 1 2 3 ... 4 5
 *  	"B" 0.1 0.2 ... -3.14
 *      ...
 *  
 *  PRN CMT format
 *  --------------
 *  	"A" "Comment of A"
 *  	"B" "Comment of B"
 *      ...
 *
 *  List of functions 
 *  -----------------
 *  See k_idif.c for a similar group of functions.
 */
#include "api/pch.h"
#include "api/k_super.h"
#include "api/io/import.h"


double ImportObjsPRN::read_real(Tokenizer& tok)
{
    double    val;
    int     minus = 1;

ag:
    switch(tok.lex()) {
        case TOKEN_DOUBLE :
            val = minus * tok.double_value();
            break;
        case TOKEN_LONG   :
            val = minus * tok.long_value();
            break;
        case TOKEN_SPECIAL:
            if(tok.text().c_str()[0] == '-') {
                minus = -1;
                goto ag;
            }
            tok.unread();
            return IODE_NAN;

        case TOKEN_STRING :
        case TOKEN_WORD   :
            if(strcmp("NA", tok.string_value().c_str()) != 0)
                tok.unread();
            return IODE_NAN;
        default :
            tok.unread();
            return IODE_NAN;
    }

    return(val);
}

int ImportObjsPRN::read_variable(Tokenizer& tok, char* name, int dim, double* vector)
{
    int i, key;

    while(1) {
        key = tok.lex();
        switch(key)  {
            case TOKEN_EOF :
                return -1;
            case TOKEN_WORD :
            case TOKEN_STRING :
                if(strcmp(tok.string_value().c_str(), "na") == 0) continue;

                SCR_strlcpy((unsigned char*) name, (unsigned char*) tok.string_value().c_str(), 79); /* JMP 13-02-2013 */
                name[80] = '\0';
                if(key == TOKEN_STRING) SCR_asqz((unsigned char*) name, (unsigned char*) "_");

                for(i = 0; i < dim; i++) vector[i] = read_real(tok);
                return 0;
        }
    }
}

// COMMENTS

int ImportCommentsPRN::read_header(char* file, int lang)
{
    SCR_strip((unsigned char*) file);
    PYY = std::make_unique<Tokenizer>(file, TOKEN_FILE, imp_keys);
    if(!PYY->is_open()) {
        PYY.reset();
        kerror(0,std::format("Cannot open '{}'", file));
        return -1;
    }
    PYY->set_case_sensitive(true);

    return 0;
}

int ImportCommentsPRN::read_comment(char* name, char** cmt)
{
    Tokenizer& tok = *PYY;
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
