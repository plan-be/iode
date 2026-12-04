/**
 *  @header4iode
 * 
 *  Functions to import variables from the legacy GEM (Chronos) format (obsolete). 
 *  
 *  GEM VAR format
 *  -----------------
 *     nobs nser rub .....
 *     subrub[nser1][nobs1] subrub[nser2][nobs1] ...
 *     ....
 *     subrub[nser1][nobs2] subrub[nser1][nobs2] ...
 *
 *  List of functions 
 *  -----------------
 *  See k_idif.c for a similar group of functions.
 */
#include <math.h>

#include "api/pch.h"
#include "api/time/period.h"
#include "api/time/sample.h"
#include "api/utils/tokenizer.h"
#include "api/k_super.h"
#include "api/io/dif.h"
#include "api/io/import.h"


/*  NEW GEM FORMAT
    Reads a GEM file: CRONOS format

    nobs nser rub .....
    subrub[nser1][nobs1] subrub[nser2][nobs1] ...
    ....
    subrub[nser1][nobs2] subrub[nser1][nobs2] ...
*/


int ImportObjsGEM::read_header(Tokenizer& tok, Sample* smpl)
{
    memcpy(&GEM_smpl, smpl, sizeof(Sample));
    GEM_freq = (GEM_smpl.start_period).periodicity;
    GEM_nbper = get_nb_periods_per_year(GEM_smpl.start_period.periodicity);
    if(GEM_nbper < 0) 
    {
        kerror(0, "Please specify FROM and TO period");
        return -1;
    }

    return 0;
}

double ImportObjsGEM::GEM_read_real(Tokenizer& tok)
{
    double    val;
    int     minus = 1, p = 0;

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

        case TOKEN_WORD   :
            if(strcmp("na", tok.string_value().c_str()) != 0)
                tok.unread();
            return IODE_NAN;
        default :
            tok.unread();
            return IODE_NAN;
    }

    if(tok.lex() == TOKEN_WORD) {
        // tok.lex(); /* JMP 16-05-00 */
        p = tok.read_long();
        val *= pow(10.0, (double) p);
    }
    else tok.unread();
    return(val);
}

int ImportObjsGEM::read_variable(Tokenizer& tok, char* name, int dim, double* vector)
{
    int     i, from;

    if(GEM_cser == GEM_nser) {
        GEM_cser = 0;
        GEM_nobs = tok.read_long();
        GEM_nser = tok.read_long();

        if(GEM_nser * GEM_nobs == 0)  return -1;

        if(GEM_mat) SCR_free(GEM_mat);
        GEM_mat = (double *) SCR_malloc(GEM_nser * GEM_nobs * sizeof(double));

        GEM_readrubr(tok);
        tok.skip_to_eol();
        for(i = 0; i < GEM_nobs * GEM_nser; i++) GEM_mat[i] = GEM_read_real(tok);
    }

    GEM_name(name);
    from = GEM_smpl.nb_periods - GEM_nobs;                            /* JMP 16-05-00 */
    if(from < 0) from = 0;                                      /* JMP 16-05-00 */
    for(i = 0; i < from; i++) vector[i] = IODE_NAN;                /* JMP 16-05-00 */
    for(i = from; i < GEM_smpl.nb_periods; i++) {     /* JMP 16-05-00 */
        if(i < dim) vector[i] = GEM_mat[GEM_cser + (i - from) *(GEM_nser)];
    }

    GEM_cser++;

    return 0;
}

int ImportObjsGEM::close()
{
    return 0;
}

int ImportObjsGEM::GEM_readrubr(Tokenizer& tok)
{
    tok.lex();
    strcpy(GEM_rubr, tok.string_value().c_str());
    return 0;
}

int ImportObjsGEM::GEM_name(char* name)
{
    if(GEM_cser < 9) sprintf(name, "%s_0%d", GEM_rubr, GEM_cser + 1);
    else             sprintf(name, "%s_%d", GEM_rubr, GEM_cser + 1);
    return 0;
}
