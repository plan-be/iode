/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"

/***************************************************************/

U_ch    A2M_CURTAG1[41], A2M_CURCTAG[41], A2M_GALIGN;
A2MPPR  *A2M_PPRS;
int     A2M_NB_PPRS;
int     A2M_CUROBJ = 0;
A2MTOP  **A2M_TOPICS = 0;
int     A2M_NB_TOPICS = 0;
int     A2M_CURTOPIC = -1;

/*********** MODIFIABLES PAR PROGRAMME *****************/
U_ch    A2M_CURTAG[41] = "par_0";
U_ch    *A2M_PGHEAD = 0, *A2M_PGFOOT = 0;
U_ch    *A2M_IMGPATH = 0; /* JMP 24-09-10 */
int     A2M_CMDCH = '.', A2M_ESCCH = '\\', A2M_DEFCH = '&',
        A2M_SEPCH = '&';
U_ch    *A2M_IGNORECHARS = 0;
int     A2M_LFON = 0, A2M_BLON = 0,
        A2M_TBREAK = 1, A2M_TPAGE = 0, A2M_GPAGE = 0; /* JMP 08-09-97 */
int     A2M_TSHADING_COL[2] = {4, 4}, A2M_TSHADING_BRUSH[2] = {7, 5};
double  *A2M_TWIDTHS = 0;
int     A2M_NB_TWIDTHS = 0;
int     A2M_TOPS_CASE = 1; /* JMP 21-05-99 */
int     A2M_TOPS_AUTO = 1; /* JMP 21-05-99 */
int     A2M_TOPS_PARTIAL = 0; /* JMP 21-05-99 */
int     A2M_TOPS_TITLE = 0; /* JMP 24-05-99 */

/*NH*/
A2MFILE *A2MFILE::open(char    *filename, int     type)
{
    A2MFILE *af = 0;
    CPPFILE *cpp;
    //int     i;

    A2M_CURTAG1[0] = 0;
    A2M_CURCTAG[0] = 0;
    A2M_PPRS = 0;
    A2M_NB_PPRS = 0;
    A2M_CURTOPIC = -1;
    /*    for(i = 0 ; i < 2 ; i++) {
    	A2M_TSHADING_COL[i] = 4;
    	A2M_TSHADING_BRUSH[i] = 7 - 2 * i;
    	}
    /* JMP 08-09-97 */

    CPP_DIRCH = A2M_CMDCH;
    CPP_DEFCH = A2M_DEFCH;

    cpp = CppOpen(filename, type);
    if(cpp == 0) return(af);
    af = new A2MFILE();
    af->af_cpp = cpp;
    af->create_par_catalog();
    return(af);
}

A2MFILE::~A2MFILE()
{
    if(af_cpp) CppClose(af_cpp);
    SCR_free(af_outfile);
}

/*NH*/
int A2MFILE::close(A2MFILE * af)
{
    if(af == 0) return(0);
    delete af;
    SCR_free(A2M_PGHEAD);
    SCR_free(A2M_PGFOOT);
    A2M_PGFOOT = A2M_PGHEAD = 0;
    SCR_free(A2M_PPRS);
    A2M_PPRS = 0;
    A2M_NB_PPRS = 0;
    return(0);
}

/**
 *  @brief Creates a new paragraph with the tag `tag`. If tag is null, the tag is the current tag
 *         defined by A2M_CURTAG1 (only for the next paragraph) or A2M_CURTAG, or "par_0".
 */
A2MPAR::A2MPAR(char *tag)
{
    if(tag) set_tag((U_ch *)tag);
    else {
        if(A2M_CURTAG1[0]) {
            set_tag(A2M_CURTAG1);
            A2M_CURTAG1[0] = 0;
        }
        else if(A2M_CURTAG[0]) set_tag(A2M_CURTAG);
        else                   set_tag((U_ch *)"par_0");
    }
}

/**
 *  @brief Creates a new paragraph with the tag `tag` and the text `txt`.
 */
A2MPAR::A2MPAR(char *tag, char *txt) : A2MPAR(tag)
{
    ap_strs = A2MSTR::add_par_line(0L, (U_ch *)txt);
}

A2MPAR::~A2MPAR()
{
    A2MSTR::free_list(ap_strs);
    A2MSTR::free_list(ap_as2);
    SCR_free(ap_tag);
}

/*NH*/
int A2MPAR::set_tag(U_ch * tag)
{
    if(this == 0) return(0);
    SCR_free(ap_tag);
    ap_tag = SCR_stracpy(tag);
    return(0);
}


/*NH*/
int A2MSTR::free_list(A2MSTR ** as)
{
    int     i;

    if(as == 0) return(0);
    for(i = 0 ; as[i] ; i++) {
        SCR_free(as[i]->as_txt);
        SCR_free(as[i]->as_ctag);
        SCR_free(as[i]);
    }
    SCR_free(as);
    return(0);
}

A2MTBL::A2MTBL()
{
    at_border = -1;
    at_tspaceb = -10000; /* JMP 15-03-2004 */
    at_tspacea = -10000; /* JMP 15-03-2004 */
}

A2MTOP::A2MTOP()
{
    atp_linkcase = A2M_TOPS_CASE;
    atp_linkpart = A2M_TOPS_PARTIAL;
    atp_linkauto = A2M_TOPS_AUTO;
    atp_linktitle  = A2M_TOPS_TITLE;
}

A2MTOP::~A2MTOP()
{
    SCR_free(atp_keyws);
    SCR_free(atp_keywsu);
}







/*NH*/
int A2MTBL::add_line(int type, int pos)
{
    at_tls = (A2MTL *) SCR_realloc(at_tls, sizeof(A2MTL),
                                       at_nl, at_nl + 1);

    if(type == 0)
        at_tls[at_nl].atl_tcs =
            (A2MTC *) SCR_malloc(at_nc * sizeof(A2MTC));

    at_tls[at_nl].atl_type = type;
    at_tls[at_nl].atl_hbf = pos;
    at_nl++;
    return(0);
}

/*NH*/
int A2MTBL::set_nc(int nc)
{
    int     i;

    if(nc <= at_nc) return(0);
    for(i = 0 ; i < at_nl ; i++)
        at_tls[i].atl_tcs =
            (A2MTC *) SCR_realloc(at_tls[i].atl_tcs, sizeof(A2MTC),
                                  at_nc, nc);

    at_nc = nc;
    return(0);
}


A2MTBL::~A2MTBL()
{
    int     i, j;
    A2MTL   *tl;

    for(i = 0 ; i < at_nl; i++) {
        tl = at_tls + i;
        if(tl->atl_type) continue;
        for(j = 0 ; j < at_nc; j++)
            delete tl->atl_tcs[j].atc_par;
        SCR_free(tl->atl_tcs);
    }

    delete at_title;
    delete at_footnote;
    SCR_free(at_tls);
    SCR_free(at_tag);
    SCR_free(at_widths);
    SCR_free(at_ws);
}

A2MGRF::A2MGRF()
{
    int     i;

    for(i = 0 ; i < 3 ; i++)
        ag_mins[i] = ag_maxs[i] = SCR_NOT_AVAIL;
}


/*NH*/
int A2MGRID::free_list(A2MGRID ** grids)
{
    SCR_free_tbl((U_ch **)grids);
    return(0);
}

/*NH*/
int A2MLAB::free_list(A2MLAB ** labs)
{
    int     i;

    if(labs == 0) return(0);
    for(i = 0 ; labs[i] ; i++) delete labs[i]->al_par;

    SCR_free_tbl((U_ch **)labs);
    return(0);
}

/*NH*/
int A2MGXY::free_list(A2MGXY ** gxy)
{
    int     i;

    if(gxy == 0) return(0);
    for(i = 0 ; gxy[i] ; i++) {
        delete gxy[i]->xy_title;
        SCR_free(gxy[i]->xy_vals);
        SCR_free(gxy[i]);
    }

    SCR_free(gxy);
    return(0);
}

A2MGRF::~A2MGRF()
{
    int     i;

    delete ag_title;
    delete ag_footnote;
    delete ag_header;
    delete ag_footer;
    A2MGXY::free_list(ag_gxy);

    for(i = 0 ; i < 3 ; i++) {
        delete ag_legends[i];
        A2MGRID::free_list(ag_grids[i]);
        A2MLAB::free_list(ag_labs[i]);
    }
}

A2MOBJ::A2MOBJ(int type)
{
    ao_type = type;
    switch(type) {
    case A2M_PAR   :
        ao_ptr = new A2MPAR((char *)0);
        break;
    case A2M_TBL   :
        ao_ptr = new A2MTBL();
        break;
    case A2M_GRF   :
        ao_ptr = new A2MGRF();
        break;
    case A2M_TOPIC :
    case A2M_TOPICALIAS:
        ao_ptr = new A2MTOP();
        break;
    case A2M_PAGE  :
        ao_ptr = new A2MPAGE();
        break;
    case A2M_LINE  :
        ao_ptr = new A2MLINE();
        break;
    case A2M_GOTO  :
        ao_ptr = new A2MGOTO();
        break;
    case A2M_MARGINS :
        ao_ptr = new A2MMARGINS();
        break;
    default :
        break;
    }
}

A2MOBJ::~A2MOBJ()
{
    switch(ao_type) {
    case A2M_PAR :
        delete (A2MPAR *)ao_ptr;
        break;
    case A2M_TBL :
        delete (A2MTBL *)ao_ptr;
        break;
    case A2M_GRF :
        delete (A2MGRF *)ao_ptr;
        break;
    case A2M_TOPIC :
    case A2M_TOPICALIAS :
        delete (A2MTOP *)ao_ptr;
        break;
    case A2M_PAGE :
        delete (A2MPAGE *)ao_ptr;
        break;
    case A2M_LINE :
        delete (A2MLINE *)ao_ptr;
        break;
    case A2M_GOTO :
        delete (A2MGOTO *)ao_ptr;
        break;
    case A2M_MARGINS :
        delete (A2MMARGINS *)ao_ptr;
        break;
    default :
        break;
    }
}

/*NH*/
int A2MFILE::read_var(U_ch ** var)
{
    SCR_free(*var);
    CppSkipSpaces(af_cpp);
    *var = CppReadToChars(af_cpp, (U_ch *)"\n");
    CppGetc(af_cpp); /* read \n */
    return(0);
}

/*NH*/
int A2MFILE::read_int()
{
    int     i;

    i = CppReadLong(af_cpp);
    if(i == EOF) return(-1);
    CppSkipToEol(af_cpp);
    return(i);
}

/*NH*/
int A2MFILE::def_ch(int * escch)
{
    int     ch;

    CppSkipSpaces(af_cpp);
    ch = CppGetc(af_cpp);
    if(ch == EOF) return(0);
    if(ch == '\n') return(0);
    *escch = ch;
    CppSkipToEol(af_cpp);
    return(0);
}

/*NH*/
int A2MFILE::def_par(char * parname)
{
    char    str[51];

    CppSkipSpaces(af_cpp);
    CppReadWord(af_cpp, (U_ch *)str, 50);
    SCR_strlcpy((U_ch *)parname, (U_ch *)str, 40);
    CppSkipToEol(af_cpp);
    return(0);
}

/*NH*/

/*NH*/
A2MOBJ *A2MFILE::read_line(
    int     type
)

{
    A2MOBJ  *ao;
    A2MLINE *al;

    ao = new A2MOBJ(A2M_LINE);
    al = (A2MLINE *)ao->ao_ptr;

    al->al_type = type;
    if(type == 0) al->al_type = (short)CppReadLong(af_cpp);
    CppSkipToEol(af_cpp);
    return(ao);
}

/*NH*/
A2MOBJ *A2MFILE::read_goto()

{
    A2MOBJ  *ao;
    A2MGOTO *ag;

    ao = new A2MOBJ(A2M_GOTO);
    ag = (A2MGOTO *)ao->ao_ptr;

    ag->ag_x = CppReadDbl(af_cpp);
    ag->ag_y = CppReadDbl(af_cpp);
    CppSkipToEol(af_cpp);
    return(ao);
}

/*NH*/
A2MOBJ *A2MFILE::read_margins()

{
    A2MOBJ      *ao;
    A2MMARGINS  *am;

    ao = new A2MOBJ(A2M_MARGINS);
    am = (A2MMARGINS *)ao->ao_ptr;

    am->am_left     = CppReadDbl(af_cpp);
    am->am_right    = CppReadDbl(af_cpp);
    am->am_top      = CppReadDbl(af_cpp);
    am->am_bottom   = CppReadDbl(af_cpp);
    CppSkipToEol(af_cpp);
    return(ao);
}

/*NH*/
/*NH*/
A2MOBJ *A2MFILE::read_page()
{
    A2MOBJ  *ao;
    A2MPAGE *apg;

    ao = new A2MOBJ(A2M_PAGE);
    apg = (A2MPAGE *)ao->ao_ptr;

    CppSkipToEol(af_cpp);
    return(ao);
}

/*NH*/
/*NH*/
A2MOBJ *A2MFILE::read_topic()
{
    A2MOBJ  *ao;
    A2MTOP  *atp;

    ao = new A2MOBJ(A2M_TOPIC);
    atp = (A2MTOP *)ao->ao_ptr;

    A2M_CURTOPIC = atp->atp_nb = (short)CppReadLong(af_cpp);
    atp->atp_level = (short)CppReadLong(af_cpp);
    CppSkipSpaces(af_cpp);
    atp->atp_keyws = CppReadToChars(af_cpp, (U_ch *)"\n");
    if(atp->atp_keyws == 0) atp->atp_keyws = SCR_stracpy((U_ch *)"");
    SCR_strip(atp->atp_keyws);
    atp->atp_keywsu = SCR_stracpy(atp->atp_keyws);
    SCR_upper(atp->atp_keywsu);
    CppSkipToEol(af_cpp);
    atp->atp_lg = (short)strlen((char *)atp->atp_keyws);
    return(ao);
}

/*NH*/
/*NH*/
A2MOBJ *A2MFILE::read_topic_alias()
{
    A2MOBJ  *ao;
    A2MTOP  *atp;

    ao = new A2MOBJ(A2M_TOPICALIAS);
    atp = (A2MTOP *)ao->ao_ptr;

    atp->atp_nb = A2M_CURTOPIC;
    CppSkipSpaces(af_cpp);
    atp->atp_keyws = CppReadToChars(af_cpp, (U_ch *)"\n");
    SCR_strip(atp->atp_keyws);
    atp->atp_keywsu = SCR_stracpy(atp->atp_keyws);
    SCR_upper(atp->atp_keywsu);
    CppSkipToEol(af_cpp);
    atp->atp_lg = (short)strlen((char *)atp->atp_keyws);
    return(ao);
}

/*NH*/
int A2MFILE::read_topic_link(A2MTOP * atp)
{
    char    buf[65];
    int     ch, val;

    while(1) {
        CppSkipSpaces(af_cpp);
        ch = CppGetc(af_cpp);
        if(ch == '\n' || ch == EOF) return(0);
        CppUngetc(af_cpp, ch);
        CppReadWord(af_cpp, (U_ch *)buf, 64);
        SCR_lower((U_ch *)buf);
        if(strcmp(buf, "auto") == 0) {
            val = read_par_chars("NY", 1);
            if(atp) atp->atp_linkauto = val;
        }
        else if(strcmp(buf, "case") == 0) {
            val = read_par_chars("NY", 1);
            if(atp) atp->atp_linkcase = val;
        }
        else if(strcmp(buf, "partial") == 0) {
            val = read_par_chars("NY", 1);
            if(atp) atp->atp_linkpart = val;
        }
        else if(strcmp(buf, "title") == 0) {
            val = read_par_chars("NY", 1);
            if(atp) atp->atp_linktitle = val;
        }
        else {
            print_error((U_ch *)"Syntax error");
            CppSkipToEol(af_cpp);
            return(0);
        }
    }
}

/*NH*/
int A2MFILE::read_topics_link()
{
    char    buf[65];
    int     ch;

    while(1) {
        CppSkipSpaces(af_cpp);
        ch = CppGetc(af_cpp);
        if(ch == '\n' || ch == EOF) return(0);
        CppUngetc(af_cpp, ch);
        CppReadWord(af_cpp, (U_ch *)buf, 64);
        SCR_lower((U_ch *)buf);
        if(strcmp(buf, "auto") == 0)         A2M_TOPS_AUTO = read_par_chars("NY", 1);
        else if(strcmp(buf, "case") == 0)    A2M_TOPS_CASE = read_par_chars("NY", 1);
        else if(strcmp(buf, "partial") == 0) A2M_TOPS_PARTIAL = read_par_chars("NY", 1);
        else if(strcmp(buf, "title") == 0)   A2M_TOPS_TITLE = read_par_chars("NY", 1);
        else {
            print_error((U_ch *)"Syntax error");
            CppSkipToEol(af_cpp);
            return(0);
        }
    }
}


/*NH*/
/*NH*/
A2MOBJ *A2MFILE::read_par()
{
    int     ch, i;
    A2MOBJ  *ao;
    A2MPAR  *ap;
    U_ch    *line;
    U_ch    ignorechars[256]; /* JMP 24-07-2014 */

    ao = new A2MOBJ(A2M_PAR);
    ap = (A2MPAR *)ao->ao_ptr;

    ap->ap_lfon = A2M_LFON;
    while(1) {
        ch = CppGetc(af_cpp);
        if(ch != EOF) CppUngetc(af_cpp, ch);
        if(ch == A2M_CMDCH || ch == EOF) break;
        line = CppReadLine(af_cpp);
        if(line == 0) {
            if(A2M_LFON == 0) break;
            else line = SCR_stracpy((U_ch *)" ");  /* JMP 15-05-99 */
        }
        if(line[0] == 0 && A2M_LFON == 0) { /* JMP 15-05-99 */
            SCR_free(line);
            break;
        }

        if(A2M_LFON == 0) {
            strcpy((char *)ignorechars, " \t\304\315\227"); /* JMP 24-07-2014 */
            if(A2M_IGNORECHARS)
                SCR_strlcpy(ignorechars + strlen((char *)ignorechars), A2M_IGNORECHARS, 200);   /* JMP 24-07-2014 */

            for(i = 0 ; line[i] ; i++)
                if(!U_is_in(line[i], (char *)ignorechars)) break; /* JMP 24-07-2014 */
            if(line[i] == 0) {
                SCR_free(line);
                break;
            }
        }

        if(ap->ap_strs) {
            if(A2M_LFON) ap->ap_strs = A2MSTR::add_par_line(ap->ap_strs, 0L);
            else         ap->ap_strs = A2MSTR::add_par_line(ap->ap_strs, (U_ch *)" ");
        }

        if(A2M_BLON == 0) A2mSupdbl(line, 1);
        ap->ap_strs = A2MSTR::add_par_line(ap->ap_strs, line);
        SCR_free(line);
    }

    if(ap->ap_strs == 0) {
        delete ao;
        ao = 0;
    }

    return(ao);
}

/*NH*/
int A2mSupdbl(U_ch * txt, int ljust)
{
    int     i = 0, j = 0, prev = 1;

    if(ljust == 0)
        for(; txt[i] ; i++, j++) if(txt[i] !=  ' ') break;

    for(; txt[i] ; i++) {
        if(txt[i] != ' ' || prev == 0) {
            txt[j++] = txt[i];
            if(txt[i] == ' ') prev = 1;
            else              prev = 0;
        }
    }

    txt[j] = 0;
    if(j > 0 && txt[j - 1] == ' ') {
        if(ljust || j > 1) txt[j - 1] = 0;
    }
    return(0);
}

/************ TABLES ***************************/

char *A2M_TBLTAGS[] = {
    "Left", "Center", "Right", "Decimal", "Just", ""
};

char *A2M_TBLHBF[] = {
    "Header", "Cell", "Footer"
};

/*NH*/
int A2MFILE::read_tbl_line(A2MTBL * at, int pos)
{
    U_ch    chars[3], *cell, str[51];
    A2MTC   *tc;
    A2MPAR  *ap;
    int     ch, col = 0, tag;

    sprintf((char *)chars, "\n%c", A2M_SEPCH);
    at->add_line(0, pos);

    while(1) {
        if(col >= at->at_nc) {
            at->set_nc(col + 1);
            /*   A2mPrintError(af, "Too many columns");
               CppSkipToEol(af->af_cpp);
               return;
            */
        }
        tc = at->at_tls[at->at_nl - 1].atl_tcs + col;

        ch = CppGetc(af_cpp);

        if(ch == ' ') {         // JMP 6/1/2022 pour accepter les tableaux | 21|... sans avoir 21 colonnes
            tc->atc_ncells = 0; // Si le char 1 == ' ' on le skippe et on ne prend pas l'entier qui
        }                        // suit comme le #cols à regrouper (span)
        else {
            CppUngetc(af_cpp, ch);
            tc->atc_ncells = (short)CppReadLong(af_cpp);
        }

        if(tc->atc_ncells == 0) {
            tc->atc_ncells = 1;
            tc->atc_center = (pos == 1) ? 0 : 1;
        }
        else {
            ch = CppGetc(af_cpp);
            tc->atc_center = U_pos(ch, (U_ch *)"LCRDJN");     /* JMP 17-03-00 */
            if(tc->atc_center < 0) {
                tc->atc_center = 0;
                CppUngetc(af_cpp, ch);
            }
            if(tc->atc_center >= 5) tc->atc_center++; /* JMP 17-03-00 */
        }
        ch = CppGetc(af_cpp);
        tag = 0;
        if(ch == '<') {
            CppSkipSpaces(af_cpp);
            CppReadWord(af_cpp, str, 50);
            CppSkipSpaces(af_cpp);
            ch = CppGetc(af_cpp);
            if(ch != '>') {
                CppUngetc(af_cpp, ch);
                print_error((U_ch *)"Syntax error");
            }
            else tag = 1;
            tc->atc_center = 5; /* JMP 28-01-99 */
        }
        else CppUngetc(af_cpp, ch);

        cell = CppReadToChars(af_cpp, chars);
        if(cell == 0) cell = SCR_stracpy((U_ch *)" ");
        if(tag) ap = new A2MPAR((char *)str);
        else {
            sprintf((char *)str, "%s%s",
                    A2M_TBLHBF[pos], A2M_TBLTAGS[_min_(4,tc->atc_center)]); // CORR JMP 31/3/2017 atc_center = 6 !!
            ap = new A2MPAR((char *)str);
        }
        if(A2M_BLON == 0) A2mSupdbl(cell, col);
        ap->ap_strs = A2MSTR::add_par_line(ap->ap_strs, cell);
        tc->atc_par = ap;
        SCR_free(cell);

        ch = CppGetc(af_cpp);
        if(ch == '\n' || ch == EOF) return(0);
        col += tc->atc_ncells;
    }

}

/*NH*/
int A2MFILE::read_tbl_width(A2MTBL * at)
{
    U_ch    str[51];
    int     j, i = 0;
    /*
    #ifndef WATCOM
        double  atof();
    #endif
    cft stdlib.h
    /* JMP 04-01-98 */

    while(1) {
        CppSkipSpaces(af_cpp);
        CppReadString(af_cpp, str, 255);
        if(str[0] == 0) break;
        if(at->at_widths == 0)
            at->at_widths = (double *) SCR_malloc(at->at_nc * sizeof(double));

        at->at_widths[i] = atof((char *)str);
        if(at->at_widths[i] == 0) at->at_widths[i] = 1.0;
        i++;
        if(i >= at->at_nc) break;
    }

    if(i == 0) {                   /* JMP 18-02-99 */
        SCR_free(at->at_widths);   /* JMP 18-02-99 */
        at->at_widths = 0;         /* JMP 18-02-99 */
    }
    else {
        for(j = i; j < at->at_nc ; j++)
            at->at_widths[j] = at->at_widths[i - 1];
    }

    CppSkipToEol(af_cpp); /* \n */
    return(0);
}

/*NH*/
int A2mReadTblWidths(A2MFILE * af)
{
    U_ch    str[51];
    int     i = 0;
    /*
    #ifndef WATCOM
        double  atof();
    #endif
    cft stdlib.h
    /* JMP 04-01-98 */

    if(A2M_TWIDTHS) {
        SCR_free(A2M_TWIDTHS);
        A2M_TWIDTHS = 0;
        A2M_NB_TWIDTHS = 0;
    }

    while(1) {
        CppSkipSpaces(af->af_cpp);
        CppReadString(af->af_cpp, str, 255);
        if(str[0] == 0) break;
        if(A2M_NB_TWIDTHS % 10 == 0)
            A2M_TWIDTHS = (double *) SCR_realloc(A2M_TWIDTHS,
                                                 sizeof(double),
                                                 A2M_NB_TWIDTHS,
                                                 A2M_NB_TWIDTHS + 10);

        A2M_TWIDTHS[A2M_NB_TWIDTHS] = atof((char *)str);
        if(A2M_TWIDTHS[A2M_NB_TWIDTHS] == 0) A2M_TWIDTHS[A2M_NB_TWIDTHS] = 1.0;
        A2M_NB_TWIDTHS++;
    }

    CppSkipToEol(af->af_cpp); /* \n */
    return(0);
}

/*NH*/
int A2MFILE::read_par_line(A2MPAR ** ap)
{
    U_ch    *txt;

    CppSkipSpaces(af_cpp);
    txt = CppReadToChars(af_cpp, (U_ch *)"\n");
    if(txt && txt[0]) {
        if(*ap == 0) *ap = new A2MPAR(0L);
        else (*ap)->ap_strs = A2MSTR::add_par_line((*ap)->ap_strs, 0L);
        (*ap)->ap_strs = A2MSTR::add_par_line((*ap)->ap_strs, txt);
    }
    SCR_free(txt);
    CppGetc(af_cpp); /* read \n */
    return(0);
}

/*NH*/
A2MOBJ *A2MFILE::read_tbl()
{
    A2MOBJ  *ao = new A2MOBJ(A2M_TBL);
    A2MTBL  *at = (A2MTBL *)ao->ao_ptr;
    U_ch    str[51];
    int     ch, pos = 1, i;

    /* .tb 12 */
    at->at_nc = (short)CppReadLong(af_cpp);
    if(at->at_nc == 0) at->at_nc = 1;
    CppSkipSpaces(af_cpp);
    at->at_tag = CppReadToChars(af_cpp, (U_ch *)"\n");
    CppSkipToEol(af_cpp);

    while(1) {
        ch = CppGetc(af_cpp);
        if(ch == EOF) goto fin;

        /* .tl ou .sep ou .te */
        if(ch == A2M_CMDCH) {
            CppReadWord(af_cpp, str, 50);
            SCR_lower(str);
            if(read_cmd_no_obj((char *)str)) ; /* No action */
            else if(strcmp("twidth", (char *)str) == 0) read_tbl_width(at);

            else if(strcmp("ttitle", (char *)str) == 0)     read_par_line(&(at->at_title));
            else if(strcmp("tfootnote", (char *)str) == 0)  read_par_line(&(at->at_footnote));

            else if(strcmp("tborder", (char *)str) == 0) at->at_border = read_int();
            else if(strcmp("tbody", (char *)str) == 0)   {
                pos = 1;
                CppSkipToEol(af_cpp);
            }
            else if(strcmp("theader", (char *)str) == 0) {
                pos = 0;
                CppSkipToEol(af_cpp);
            }
            else if(strcmp("tfooter", (char *)str) == 0) {
                pos = 2;
                CppSkipToEol(af_cpp);
            }
            else if(strcmp("tspaceb", (char *)str) == 0) {
                at->at_tspaceb = read_int();   /* JMP 15-03-2004 */
            }
            else if(strcmp("tspacea", (char *)str) == 0) {
                at->at_tspacea = read_int();   /* JMP 15-03-2004 */
            }

            else if(strcmp("tl", (char *)str) == 0) {
                at->add_line(1, pos);
                CppSkipToEol(af_cpp);
            }

            else if(strcmp("te", (char *)str) == 0) {
                CppSkipToEol(af_cpp);
                goto fin;
            }
            else {
                CppSkipToEol(af_cpp);
                print_error((U_ch *)"Syntax error");
            }
        }

        /* &nC....&.... */
        else if(ch == A2M_SEPCH)
            read_tbl_line(at, pos);

        else if(ch == '\n') ; /* Skip empty lines */

        else {
            print_error((U_ch *)"Syntax error");
            CppSkipToEol(af_cpp);
        }
    }
fin:
    at->at_title->set_tag((U_ch *)"TableTitle");
    at->at_footnote->set_tag((U_ch *)"TableFootnote");
    for(i = 0 ; i < 2 ; i++) {
        at->at_shadcol[i] = A2M_TSHADING_COL[i];
        at->at_shadbrush[i] = A2M_TSHADING_BRUSH[i];
    }
    at->at_break = A2M_TBREAK;
    at->at_newpage = A2M_TPAGE;
    if(at->at_widths == 0 && A2M_TWIDTHS) {  /* JMP 18-02-99 */
        at->at_widths = (double *) SCR_malloc(at->at_nc * sizeof(double));
        for(i = 0; i < at->at_nc && i < A2M_NB_TWIDTHS ; i++)
            at->at_widths[i] = A2M_TWIDTHS[i];
        if(i > 0) {
            for(; i < at->at_nc ; i++)
                at->at_widths[i] = at->at_widths[i - 1];
        }
    }

    at->end();
    return(ao);
}

/*NH*/
int A2MTBL::end()
{
    int     i, j;
    A2MTC   *tc;

    for(i = 0 ; i < at_nl ; i++) {
        if(at_tls[i].atl_type) continue;
        for(j = 0 ; j < at_nc ; j++) {
            tc = at_tls[i].atl_tcs + j;
            if(tc->atc_ncells == 0) tc->atc_ncells = 1;
            j += tc->atc_ncells - 1;
        }
    }
    return(0);
}

/*NH*/
/********** GRAPHICS **********************/

/*NH*/

int A2MFILE::read_gr_txt(U_ch ** txt)
{
    CppSkipSpaces(af_cpp);
    *txt = CppReadToChars(af_cpp, (U_ch *)"\n");
    CppGetc(af_cpp); /* read \n */
    return(0);
}

/*NH*/
double A2MFILE::read_1dbl()
{
    double  val;

    val = CppReadDbl(af_cpp);
    CppSkipToEol(af_cpp);
    return(val);
}

/*NH*/

/*NH*/
int A2MFILE::read_gr_grids(A2MGRID *** grds)
{
    A2MGRID grd;
    U_ch    str[256];
    int     nl = SCR_tbl_size((U_ch **)*grds);
    /*
    #ifndef WATCOM
        double  atof();
    #endif
    stdarg.h /* JMP 04-01-98 */

    grd.ag_type = 0;
    while(1) {
        CppSkipSpaces(af_cpp);
        CppReadString(af_cpp, str, 255);
        if(str[0] == 0) break;
        if(!U_is_in(str[0], "0123456789.-+")) {
            grd.ag_type = str[0];
            continue;
        }

        grd.ag_val = atof((char *)str);

        SCR_add_ptr((U_ch ***)grds, &nl, 0L);
        (*grds)[nl - 1] = (A2MGRID *)SCR_malloc(sizeof(A2MGRID));
        memcpy((*grds)[nl - 1], &grd, sizeof(A2MGRID));
    }

    CppGetc(af_cpp); /* \n */
    SCR_add_ptr((U_ch ***)grds, &nl, 0L);
    return(0);
}

/*NH*/
int A2MFILE::read_gr_labs(A2MLAB *** labs)
{
    A2MLAB  lab;
    U_ch    *txt;
    int     ch, nl = SCR_tbl_size((U_ch **)*labs);
    /*
    #ifndef WATCOM
        double  atof();
    #endif
    stdarg.h /* JMP 04-01-98 */

    while(1) {
        skip_brackets();
        ch = CppGetc(af_cpp);
        if(U_is_in(ch, "0123456789.-+")) {
            CppUngetc(af_cpp, ch);
            lab.al_val = CppReadDbl(af_cpp);
            continue;
        }
        if(ch == '\n' || ch == EOF) break;
        if(ch != '"') continue;

        txt = CppReadQuotedString(af_cpp);
        lab.al_par = new A2MPAR("GraphLabel");
        lab.al_par->ap_strs = A2MSTR::add_par_line(0L, txt);
        SCR_free(txt);

        SCR_add_ptr((U_ch ***)labs, &nl, 0L);
        (*labs)[nl - 1] = (A2MLAB *)SCR_malloc(sizeof(A2MLAB));
        memcpy((*labs)[nl - 1], &lab, sizeof(A2MLAB));
    }

    SCR_add_ptr((U_ch ***)labs, &nl, 0L);
    return(0);
}

/*NH*/
int A2MFILE::read_gr_grid(short * grid)
{
    int     i;
    U_ch    str[256];

    grid[0] = grid[1] = grid[2] = 'M';
    CppSkipSpaces(af_cpp);
    CppReadString(af_cpp, str, 255);
    CppSkipToChars(af_cpp, (U_ch *)"\n");

    if(strlen((char *)str) > 3) {
        SCR_upper(str);
        if(memcmp(str, "MI", 2) == 0)
            grid[0] = grid[1] = grid[2] = 'm';
        else if(memcmp(str, "NO", 2) == 0)
            grid[0] = grid[1] = grid[2] = 'N';
        return(0);
    }

    for(i = 0; i < (int)strlen((char *)str); i++)
        if(U_is_in(str[i], "MmNnTt") != 0) grid[i] = str[i];

    return(0);
}


/*NH*/
int A2MFILE::read_gr_xy(A2MGXY *** gxys, int axis)
{
    A2MGXY  *gxy;
    U_ch    str[256], ch, *txt;
    int     nl = SCR_tbl_size((U_ch **)*gxys), nxy = 0;
    double  xy[2];
    /*
    #ifndef WATCOM
        double  atof();
    #endif
    stdarg.h /* JMP 04-01-98 */

    SCR_add_ptr((U_ch ***)gxys, &nl, 0L);
    gxy = (*gxys)[nl - 1] = (A2MGXY *)SCR_malloc(sizeof(A2MGXY));
    gxy->xy_axis = axis;

    CppSkipSpaces(af_cpp);
    CppReadString(af_cpp, str, 255);
    gxy->xy_type = str[0];
    CppSkipSpaces(af_cpp);
    ch = CppGetc(af_cpp);
    if(ch == '"') {
        txt = CppReadQuotedString(af_cpp);
        gxy->xy_title = new A2MPAR("GraphHeader");
        gxy->xy_title->ap_strs = A2MSTR::add_par_line(0L, txt);
        SCR_free(txt);
    }
    else CppUngetc(af_cpp, ch);

    while(1) {
        skip_brackets();
        CppReadString(af_cpp, str, 255);
        if(str[0] == 0) break;
        if(U_is_in(str[0], "0123456789.-+")) {
            if(strncmp((char *)str, "-.-", 3) == 0) xy[nxy] = SCR_NAN;
            else xy[nxy] = atof((char *)str);
        }

        if(nxy == 0) {
            nxy = 1;
            continue;
        }

        gxy->xy_vals = (double *) SCR_realloc(gxy->xy_vals, 2 * sizeof(double),
                                              gxy->xy_nobs, gxy->xy_nobs + 1);
        gxy->xy_vals[2 * gxy->xy_nobs]     = xy[0];
        gxy->xy_vals[2 * gxy->xy_nobs + 1] = xy[1];
        gxy->xy_nobs += 1;
        nxy = 0;
    }

    CppGetc(af_cpp); /* \n */
    SCR_add_ptr((U_ch ***)gxys, &nl, 0L);
    return(0);
}

/*NH*/
int A2MFILE::read_align()
{
    U_ch    ch;

    CppSkipSpaces(af_cpp);
    ch = CppGetc(af_cpp);
    if(!U_is_in(ch,  "LMR")) {
        ch = 'L';
        CppUngetc(af_cpp, ch);
    }
    else CppGetc(af_cpp); /* \n */
    return((int) ch);
}

/*NH*/
int A2MFILE::read_gr_ty(A2MGXY *** gxys, int axis)
{
    A2MGXY  *gxy;
    U_ch    str[256], ch, *txt;
    int     nl = SCR_tbl_size((U_ch **)*gxys), nxy = 0;
    double  xy[2],
            align, period, skip;
    /*
    #ifndef WATCOM
        double  atof();
    #endif
    /* JMP 04-01-98 */

    SCR_add_ptr((U_ch ***)gxys, &nl, 0L);
    gxy = (*gxys)[nl - 1] = (A2MGXY *)SCR_malloc(sizeof(A2MGXY));
    gxy->xy_axis = axis;

    CppSkipSpaces(af_cpp);
    CppReadString(af_cpp, str, 255);
    gxy->xy_type = str[0];
    CppSkipSpaces(af_cpp);
    ch = CppGetc(af_cpp);
    if(ch == '"') {
        txt = CppReadQuotedString(af_cpp);
        gxy->xy_title = new A2MPAR("GraphHeader");
        gxy->xy_title->ap_strs = A2MSTR::add_par_line(0L, txt);
        SCR_free(txt);
    }
    else CppUngetc(af_cpp, ch);

    CppSkipSpaces(af_cpp);
    CppReadString(af_cpp, str, 255);
    A2mAnalysePeriod((char *)str, &period, &skip);

    /*
        CppSkipSpaces(af->af_cpp);
        ch = CppGetc(af->af_cpp);
    */
    switch(A2M_GALIGN) {
    case 'L' :
        align = 0.0;
        break;
    case 'M' :
        align = skip/2;
        break;
    case 'R' :
        align = skip;
        break;

    default  :
        align = 0.0;
        CppUngetc(af_cpp, ch);
    }

    while(1) {
        skip_brackets();
        CppReadString(af_cpp, str, 255);
        if(str[0] == 0) break;

        xy[0] = period + align;
        if(U_is_in(str[0], "0123456789.-+")) {
            if(strncmp((char *)str, "-.-", 3) == 0) xy[1] = SCR_NAN;
            else xy[1] = atof((char *)str);
        }
        gxy->xy_vals = (double *) SCR_realloc(gxy->xy_vals, 2 * sizeof(double),
                                              gxy->xy_nobs, gxy->xy_nobs + 1);
        gxy->xy_vals[2 * gxy->xy_nobs]     = xy[0];
        gxy->xy_vals[2 * gxy->xy_nobs + 1] = xy[1];
        gxy->xy_nobs += 1;
        period += skip;
    }

    CppGetc(af_cpp); /* \n */
    SCR_add_ptr((U_ch ***)gxys, &nl, 0L);
    return(0);
}

/*NH JMP 20-02-98 */
int A2MFILE::read_gr_box(A2MGRF * ag)
{
    char    str[256];
    int     br, pct;

    ag->ag_box = (short)CppReadLong(af_cpp);
    CppSkipSpaces(af_cpp);
    CppReadWord(af_cpp, (U_ch *)str, 255);
    ag->ag_fillcolor = U_pos(str[0], (U_ch *)"Bwrgbcmy");
    if(ag->ag_fillcolor < 0) {
        print_error((U_ch *)"Undefined Color");
        ag->ag_fillcolor = 0;
    }

    pct = CppReadLong(af_cpp);
    if(pct >= 50)       br = 8;
    else if(pct >= 25)  br = 7;
    else if(pct >= 12)  br = 6;
    else if(pct >= 6)   br = 5;
    else if(pct >= 3)   br = 4;
    else if(pct >  0)   br = 3;
    else                br = 0;
    ag->ag_fillbrush = br;

    CppSkipToEol(af_cpp);
    return(0);
}


/*NH*/
int A2MFILE::skip_brackets()
{
    int     ch;

    while(1) {
        CppSkipSpaces(af_cpp);
        ch = CppGetc(af_cpp);
        if(U_is_in(ch, ",;()[]{}")) continue;
        CppUngetc(af_cpp, ch);
        return(0);
    }
}

/*NH*/
/*NH*/
A2MOBJ *A2MFILE::read_graph()

{
    A2MOBJ  *ao = new A2MOBJ(A2M_GRF);
    A2MGRF  *ag = (A2MGRF *)ao->ao_ptr;
    U_ch    str[51];
    int     ch, i;
    double  d;

    /* Syntax
    .gb 10 10
    .gbox 2 b 50 -> cadre, colour, pct
    .gheader title1 (mindoc)
    .gfooter footer2 (minidoc)
    .gxtitle title
    .gytitle title
    .gztitle title
    .gxMin val
    .gxMax val
    .gyMin val
    .gyMax val
    .gzMin val
    .gzMax val
    .ggrid Major|Minor|None
    .gxgrid 12.5 3 6 9
    .gygrid 12.5 3 6 9
    .gzgrid 12.5 3 6 9
    .gxlabels (1.5 "Jan'90") ...
    .gylabels (1.5 "Jan'90") ...
    .gzlabels (1.5 "Jan'90") ...
    .gxy L|B|F|S "Title" (0.1 12.5) (2.5 -4.2) ...
    .gxz L|B|F|S "Title" (0.1 12.5) (2.5 -4.2) ...
    .gty L|B|F|S "Title" 1960M1 [ML] 12.6 4.8 7.9
    .gtz L|B|F|S "Title" 1960M1 [ML] 12.6 4.8 7.9

    .gpie "lab1" val1 "lab2" val2 ...
    */

    /* .gb width height */
    A2M_GALIGN = 'L';
    ag->ag_size[0] = CppReadDbl(af_cpp);
    ag->ag_size[1] = CppReadDbl(af_cpp);
    if(ag->ag_size[0] == 0) ag->ag_size[0] = 10.0;
    if(ag->ag_size[1] == 0) ag->ag_size[1] = 10.0;
    CppSkipToEol(af_cpp);

    while(1) {
        ch = CppGetc(af_cpp);
        if(ch == EOF) goto fin;
        if(ch == '\r' || ch == '\n') continue;

        /* .gx ou .go ou .ge */
        if(ch == A2M_CMDCH) {
            CppReadWord(af_cpp, str, 50);
            SCR_lower(str);
            if(read_cmd_no_obj((char *)str)) ; /* No action */
            else if(strcmp("gtitle", (char *)str) == 0)
                read_par_line(&(ag->ag_title));
            else if(strcmp("gfootnote", (char *)str) == 0)
                read_par_line(&(ag->ag_footnote));
            else if(strcmp("gheader", (char *)str) == 0)
                read_par_line(&(ag->ag_header));
            else if(strcmp("gfooter", (char *)str) == 0)
                read_par_line(&(ag->ag_footer));
            else if(strcmp("galign", (char *)str) == 0)
                A2M_GALIGN = read_align();
            else if(strcmp("gxlegend", (char *)str) == 0)
                read_par_line(&(ag->ag_legends[0]));
            else if(strcmp("gylegend", (char *)str) == 0)
                read_par_line(&(ag->ag_legends[1]));
            else if(strcmp("gzlegend", (char *)str) == 0)
                read_par_line(&(ag->ag_legends[2]));

            else if(strcmp("gxmin", (char *)str) == 0)
                ag->ag_mins[0] = read_1dbl();
            else if(strcmp("gxmax", (char *)str) == 0)
                ag->ag_maxs[0] = read_1dbl();
            else if(strcmp("gymin", (char *)str) == 0)
                ag->ag_mins[1] = read_1dbl();
            else if(strcmp("gymax", (char *)str) == 0)
                ag->ag_maxs[1] = read_1dbl();
            else if(strcmp("gzmin", (char *)str) == 0)
                ag->ag_mins[2] = read_1dbl();
            else if(strcmp("gzmax", (char *)str) == 0)
                ag->ag_maxs[2] = read_1dbl();

            else if(strcmp("ggrid", (char *)str) == 0)
                //A2mReadGrGrid(af, &(ag->ag_grid));
                read_gr_grid(ag->ag_grid);

            else if(strcmp("gxgrids", (char *)str) == 0)
                read_gr_grids(&(ag->ag_grids[0]));
            else if(strcmp("gygrids", (char *)str) == 0)
                read_gr_grids(&(ag->ag_grids[1]));
            else if(strcmp("gzgrids", (char *)str) == 0)
                read_gr_grids(&(ag->ag_grids[2]));

            else if(strcmp("gxlabs", (char *)str) == 0)
                read_gr_labs(&(ag->ag_labs[0]));
            else if(strcmp("gylabs", (char *)str) == 0)
                read_gr_labs(&(ag->ag_labs[1]));
            else if(strcmp("gzlabs", (char *)str) == 0)
                read_gr_labs(&(ag->ag_labs[2]));

            else if(strcmp("gxy", (char *)str) == 0)
                read_gr_xy(&(ag->ag_gxy), 0);
            else if(strcmp("gxz", (char *)str) == 0)
                read_gr_xy(&(ag->ag_gxy), 1);

            else if(strcmp("gty", (char *)str) == 0)
                read_gr_ty(&(ag->ag_gxy), 0);
            else if(strcmp("gtz", (char *)str) == 0)
                read_gr_ty(&(ag->ag_gxy), 1);

            else if(strcmp("gbox", (char *)str) == 0)
                read_gr_box(ag);

            else if(strcmp("ge", (char *)str) == 0) {
                CppSkipToEol(af_cpp);
                goto fin;
            }
            else {
                CppSkipToEol(af_cpp);
                print_error((U_ch *)"Syntax error");
            }
        }
        else {
            CppSkipToEol(af_cpp);
            print_error((U_ch *)"Syntax error");
        }
    }
fin:
    ag->ag_title->set_tag((U_ch *)"GraphTitle");
    ag->ag_footnote->set_tag((U_ch *)"GraphFootnote");
    ag->ag_header->set_tag((U_ch *)"GraphHeader");
    ag->ag_footer->set_tag((U_ch *)"GraphFooter");
    for(i = 0 ; i < 3 ; i++) {
        ag->ag_legends[i]->set_tag((U_ch *)"GraphLegend");
        d = ag->ag_mins[i];
        if(d > ag->ag_maxs[i]) {
            ag->ag_mins[i] = ag->ag_maxs[i];
            ag->ag_maxs[i] = d;
        }
    }

    ag->ag_newpage = A2M_GPAGE;
    return(ao);
}

/*NH*/
/*NH*/
A2MOBJ *A2MFILE::read_cmd()
{
    char    str[51];
    A2MOBJ  *ao = 0;

    CppReadWord(af_cpp, (U_ch *)str, 50);

    SCR_lower((U_ch *)str);
    if(read_cmd_no_obj(str)) return(ao);
    else if(strcmp(str, "page")  == 0) {
        return(read_page());
    }
    else if(strcmp(str, "line")  == 0) {
        return(read_line(0));
    }
    else if(strcmp(str, "line1") == 0) {
        return(read_line(1));
    }
    else if(strcmp(str, "line2") == 0) {
        return(read_line(2));
    }
    else if(strcmp(str, "tb")    == 0) {
        return(read_tbl());
    }
    else if(strcmp(str, "gb")    == 0) {
        return(read_graph());
    }
    else if(strcmp(str, "topic") == 0) {
        return(read_topic());
    }
    else if(strcmp(str, "topicalias") == 0) {
        return(read_topic_alias());
    }
    else if(strcmp(str, "goto") == 0) {
        return(read_goto());
    }
    else if(strcmp(str, "margins") == 0) {
        return(read_margins());
    }
    else {
        print_error((U_ch *)"Unrecognized command");
        return(ao);
    }
}

/*NH*/
int A2MFILE::read_cmd_no_obj(char str[51])
{
    /* Lignes ..... ===> comment */ /* JMP 21-05-99 */
    if(str[0] == 0) {               /* JMP 21-05-99 */
        CppSkipToEol(af_cpp);   /* JMP 21-05-99 */
        return(1);                  /* JMP 21-05-99 */
    }

    if(strcmp(str, "cmd") == 0)         {
        def_ch(&A2M_CMDCH);
        CPP_DIRCH = A2M_CMDCH;
        return(1);
    }
    else if(strcmp(str, "esc")    == 0) {
        def_ch(&A2M_ESCCH);
        return(1);
    }
    else if(strcmp(str, "def")    == 0) {
        def_ch(&A2M_DEFCH);    /* JMP 08-05-97 */
        CPP_DEFCH = A2M_DEFCH;
        return(1);
    }
    else if(strcmp(str, "sep")    == 0) {
        def_ch(&A2M_SEPCH);
        return(1);
    }
    else if(strcmp(str, "ignore") == 0) {
        read_var(&A2M_IGNORECHARS);
        return(1);
    }
    else if(strcmp(str, "par")    == 0) {
        def_par((char *)A2M_CURTAG);
        return(1);
    }
    else if(strcmp(str, "font")   == 0) {
        def_par((char *)A2M_CURCTAG);
        return(1);
    }
    else if(strcmp(str, "par1")   == 0) {
        def_par((char *)A2M_CURTAG1);
        return(1);
    }
    else if(strcmp(str, "lf_on")  == 0) {
        A2M_LFON = 1;
        return(1);
    }
    else if(strcmp(str, "lf_off") == 0) {
        A2M_LFON = 0;
        return(1);
    }
    else if(strcmp(str, "bl_on")  == 0) {
        A2M_BLON = 1;
        return(1);
    }
    else if(strcmp(str, "bl_off") == 0) {
        A2M_BLON = 0;
        return(1);
    }
    else if(strcmp(str, "pghead") == 0) {
        read_var(&A2M_PGHEAD);
        return(1);
    }
    else if(strcmp(str, "pgfoot") == 0) {
        read_var(&A2M_PGFOOT);
        return(1);
    }
    else if(strcmp(str, "tshading") == 0) {
        read_tshading();
        return(1);
    }
    else if(strcmp(str, "tbreak") == 0) {
        A2M_TBREAK = read_int();
        return(1);
    }
    else if(strcmp(str, "tpage") == 0)  {
        A2M_TPAGE = read_int();
        return(1);
    }
    else if(strcmp(str, "twidth") == 0) {
        A2mReadTblWidths(this);
        return(1);
    }
    else if(strcmp(str, "gpage") == 0)  {
        A2M_GPAGE = read_int();
        return(1);
    }
    else if(strcmp(str, "pardef") == 0)  {
        read_par_def();
        return(1);
    }
    else if(strcmp(str, "topiclink") == 0)  {
        read_topic_link((A2MTOP *)0);
        return(1);
    }
    else if(strcmp(str, "topicslink") == 0) {
        read_topics_link();
        return(1);
    }
    else if(strcmp(str, "bminidoc")    == 0) {
        read_anchor(0);
        return(1);
    }
    else if(strcmp(str, "imgpath")    == 0) {
        read_var(&A2M_IMGPATH);    /* JMP 24-09-10 */
        return(1);
    }
    else return(0);
}

/*NH*/
int A2MFILE::read_tshading()
{
    char    str[256];
    int     br, pct, col, i;

    for(i = 0 ; i < 2 ; i++) {
        CppSkipSpaces(af_cpp);
        CppReadWord(af_cpp, (U_ch *)str, 255);
        col = U_pos(str[0], (U_ch *)"Bwrgbcmy");
        if(col < 0) {
            print_error((U_ch *)"Undefined Color");
            col = 0;
        }

        pct = CppReadLong(af_cpp);
        if(pct >= 50)       br = 8;
        else if(pct >= 25)  br = 7;
        else if(pct >= 12)  br = 6;
        else if(pct >= 6)   br = 5;
        else if(pct >= 3)   br = 4;
        else if(pct >  0)   br = 3;
        else                br = 0;
        A2M_TSHADING_COL[i] = col;
        A2M_TSHADING_BRUSH[i] = br;
    }

    CppSkipToEol(af_cpp);
    return(0);
}

/*NH*/
/*NH*/
A2MOBJ *A2MFILE::read_obj()
{
    int     ch;
    A2MOBJ  *ao = 0;

    while(1) {
        ch = CppGetc(af_cpp);
        if(ch == EOF) return(ao);
        if(ch == A2M_CMDCH) {
            ao = read_cmd();
            if(ao) return(ao);
        }
        else if(ch != '\n') {
            CppUngetc(af_cpp, ch);
            ao = read_par();
            if(ao) return(ao);
        }
    }
}

/*NH*/
int A2MSTR::add_par_str_alloc(A2MSTR *** as, int * nl)
{
    *as = (A2MSTR **) SCR_realloc(*as, sizeof(A2MSTR *), *nl, 1 + *nl);
    (*as)[*nl] = (A2MSTR *) SCR_malloc(sizeof(A2MSTR));
    (*nl)++;
    return(0);
}

/*NH*/
int A2MSTR::add_par_str(A2MSTR *** as, int * nl, A2MSTR * as_proto)
{
    *as = (A2MSTR **) SCR_realloc(*as, sizeof(A2MSTR *), *nl, 1 + *nl);
    (*as)[*nl] = 0;
    if(as_proto) {
        (*as)[*nl] = (A2MSTR *) SCR_malloc(sizeof(A2MSTR));
        memcpy((*as)[*nl], as_proto, sizeof(A2MSTR));
        (*as)[*nl]->as_type = 0;
    }
    (*nl)++;
    return(0);
}

/*NH*/
/*NH*/
A2MSTR **A2MSTR::add_par_line(
    A2MSTR  **as,
    U_ch    *txt
)
{
    A2MSTR  as_proto;
    int     i, pos, nl = 0, len, chattr = 0, ch;
    char    filename[256], tmp[512];
    U_ch    *A2mHHTopic(U_ch *); /* JMP 18-05-99 */
    U_ch    *txt1 = 0;

    memset(&as_proto, 0, sizeof(A2MSTR));
    if(as) {
        nl = SCR_tbl_size((U_ch**)as);
        if(nl) {
            memcpy(&as_proto, as[nl - 1], sizeof(A2MSTR));
            if(as_proto.as_type == A2M_SEP) {
                nl--;
                SCR_free(as[nl]);
            }
        }
    }

    else {
        memset(&as_proto, 0, sizeof(A2MSTR));
    }

    if(txt == 0) { /* Hardreturn */
        A2MSTR::add_par_str(&as, &nl, &as_proto);
        as[nl - 1]->as_type = A2M_NEWLINE;
        as[nl - 1]->as_txt = 0;
        A2MSTR::add_par_str(&as, &nl, 0L);
        return(as);
    }

    txt1 = txt = A2mHHTopic(txt); /* JMP 18-05-99 */
    while(1) {
        pos = U_pos(A2M_ESCCH, txt);
        if(pos < 0) pos = (int)strlen((char *)txt);
        if(pos > 0) {
            A2MSTR::add_par_str(&as, &nl, &as_proto);
            as[nl - 1]->as_txt = (U_ch *)SCR_malloc(pos + 1);
            memcpy(as[nl - 1]->as_txt, txt, pos);
            chattr = 0;
        }

        if(txt[pos] == 0) {
            if(chattr) {
                A2MSTR::add_par_str(&as, &nl, &as_proto);
                as[nl - 1]->as_type = A2M_SEP;
                as[nl - 1]->as_txt = 0;
            }
            break;
        }

        chattr = 1;
        switch(txt[pos + 1]) {
        case 'b' :
            as_proto.as_fnt.af_bold        = 1;
            break;
        case 'B' :
            as_proto.as_fnt.af_bold        = 0;
            break;
        case 'c' :
            as_proto.as_fnt.af_family      = 'C';
            break;
        case 'C' :
            as_proto.as_fnt.af_family      = 0;
            break;    /* JMP 26-08-99 */
        case 'g' :
            as_proto.as_fnt.af_family      = 'G';
            break;  /* JMP 26-08-99 */
        case 'G' :
            as_proto.as_fnt.af_family      = 0;
            break;
        case 'i' :
            as_proto.as_fnt.af_italic      = 1;
            break;
        case 'I' :
            as_proto.as_fnt.af_italic      = 0;
            break;
        case 'u' :
            as_proto.as_fnt.af_underline   = 1;
            break;
        case 'U' :
            as_proto.as_fnt.af_underline   = 0;
            break;
        case 'o' :
            as_proto.as_fnt.af_strike      = 1;
            break;
        case 'O' :
            as_proto.as_fnt.af_strike      = 0;
            break;

        case 'k' :
            pos++;
            i = U_pos(txt[pos + 1], (U_ch *)"Bwrgbcmy");
            if(i < 0) break;
            as_proto.as_fnt.af_color = i;
            break;

        case 'e' :
            as_proto.as_fnt.af_bold        = 0;
            as_proto.as_fnt.af_italic      = 0;
            as_proto.as_fnt.af_underline   = 0;
            as_proto.as_fnt.af_strike      = 0;
            break;

        case 's' :
            as_proto.as_fnt.af_asize       -= 2;
            break;
        case 'S' :
            as_proto.as_fnt.af_asize       += 2;
            break;

        case '-' :
            as_proto.as_fnt.af_pos         = -1;
            as_proto.as_fnt.af_asize       -= 2;
            break;
        case '+' :
            as_proto.as_fnt.af_pos         = 1;
            as_proto.as_fnt.af_asize       -= 2;
            break;
        case '=' :
            as_proto.as_fnt.af_pos         = 0;
            as_proto.as_fnt.af_asize       = 0;
            break;

        case 'a' :
        case 'A' :
            ch = txt[pos + 2];                   /* JMP 03-09-99 */
            //if(!U_is_in(ch, "<'\"")) break;    /* JMP 03-09-99 *
            if(!U_is_in(ch, "<'\"|")) break;     /* JMP 18-05-11 */
            if(ch == '<') ch = '>';
            len = U_pos(ch, txt + pos + 3);
            if(len < 0) break;
            memcpy(tmp, txt + pos + 3, len);
            tmp[len] = 0;

            // Add image path à filename si défini                  /* JMP 24-09-10 */
            if(A2M_IMGPATH && A2M_IMGPATH[0]) {                     /* JMP 24-09-10 */
                if(A2M_IMGPATH[strlen((char *)A2M_IMGPATH) - 1] != '\\')    /* JMP 24-09-10 */
                    strcat((char *)A2M_IMGPATH, "\\");                      /* JMP 24-09-10 */
                sprintf(filename, "%s%s", A2M_IMGPATH, tmp);        /* JMP 24-09-10 */
            }                                                   /* JMP 24-09-10 */
            else                                                    /* JMP 24-09-10 */
                strcpy(filename, tmp);                              /* JMP 24-09-10 */

            A2MSTR::add_par_str(&as, &nl, &as_proto);

            switch(ch) {
            case '"' :
                if(txt[pos + 1] == 'a')
                    as[nl - 1]->as_type = A2M_IMAGEF;  /* JMP 14-12-97 */
                else
                    as[nl - 1]->as_type = A2M_IMAGEFR; /* JMP 14-12-97 */
                break;
            case '\'' :
                if(txt[pos + 1] == 'a')
                    as[nl - 1]->as_type = A2M_IMAGE;   /* JMP 14-12-97 */
                else
                    as[nl - 1]->as_type = A2M_IMAGER;  /* JMP 14-12-97 */
                break;
            case '|' :                                 /* JMP 18-05-11 */
            case '>' :
                as[nl - 1]->as_type = A2M_ANCHOR;      /* JMP 03-09-99 */
                break;
            }

#ifdef DOS
            SCR_replace((U_ch *)filename, (U_ch *)"/", (U_ch *)"\\");
#else
            SCR_replace(filename, "\\", "/");
#endif

            as[nl - 1]->as_txt = SCR_stracpy((U_ch *)filename);
            pos += len + 2;
            break;

        case 'f' :
        case 'F' :
            ch = txt[pos + 2];                  /* JMP 03-09-99 */
            if(!U_is_in(ch, "<'\"")) break;     /* JMP 03-09-99 */
            if(ch == '<') ch = '>';
            len = U_pos(ch, txt + pos + 3);
            if(len < 0) break;
            memcpy(filename, txt + pos + 3, len);
            filename[len] = 0;
            A2MSTR::add_par_str(&as, &nl, &as_proto);
            as[nl - 1]->as_type = A2M_FNOTE;      /* JMP 03-09-99 */
            as[nl - 1]->as_txt = SCR_stracpy((U_ch *)filename);
            pos += len + 2;
            break;

        case 'h' :
            if(txt[pos + 2] != '<') break;
            len = U_pos('>', txt + pos + 3);
            if(len < 0) break;
            memcpy(filename, txt + pos + 3, len);
            filename[len] = 0;
            A2MSTR::add_par_str(&as, &nl, &as_proto);
            as[nl - 1]->as_type = A2M_TOPIC;
            as[nl - 1]->as_txt = SCR_stracpy((U_ch *)filename);
            pos += len + 2;
            break;

        case 'H' :
            A2MSTR::add_par_str(&as, &nl, &as_proto);
            as[nl - 1]->as_type = A2M_ETOPIC;
            as[nl - 1]->as_txt = 0;
            break;

        case 'l' :                                     /* JMP 29-04-99 */
            if(!U_is_in(txt[pos + 2], "'\"")) break;
            len = U_pos(txt[pos + 2], txt + pos + 3);
            if(len < 0) break;
            memcpy(filename, txt + pos + 3, len);
            filename[len] = 0;
            A2MSTR::add_par_str(&as, &nl, &as_proto);
            as[nl - 1]->as_type = A2M_BHREF;
            as[nl - 1]->as_txt = SCR_stracpy((U_ch *)filename);
            pos += len + 2;
            break;

        case 'L' : /* JMP 29-04-99 */
            A2MSTR::add_par_str(&as, &nl, &as_proto);
            as[nl - 1]->as_type = A2M_EHREF;
            as[nl - 1]->as_txt = 0;
            break;

        case 'p' :
            A2MSTR::add_par_str(&as, &nl, &as_proto);
            as[nl - 1]->as_type = A2M_NEWLINE;
            as[nl - 1]->as_txt = 0;
            break;

        case 't' :
            A2MSTR::add_par_str(&as, &nl, &as_proto);
            as[nl - 1]->as_type = A2M_TAB;
            as[nl - 1]->as_txt = 0;
            break;

        case 0   :
            pos--;
            break;

        default  :
            if(txt[pos + 1] == A2M_ESCCH) {
                A2MSTR::add_par_str(&as, &nl, &as_proto);
                as[nl - 1]->as_txt = (U_ch *)SCR_malloc(2);
                as[nl - 1]->as_txt[0] = A2M_ESCCH;
                break;
            }
            pos--;
            break;
        }

        txt += pos + 2;
    }

    SCR_free(txt1); /* JMP 18-05-99 */
    A2MSTR::add_par_str(&as, &nl, 0L);
    return(as);
}

/* =====================================================================
Cette fonction construit dans un buffer statique un message indiquant le
fichier et la ligne et la colonne dans ce fichier où en est arrivée la
lecture du fichier a2m ouvert.

&EN af  = descripteur du fichier a2m ouvert

&EX
    #include <scr4.h>
    #include <s_a2m.h>

    int A2mPrintError(A2MFILE * af, U_ch * txt)
    {
	PG_display_error("%s : %s", A2mError(af), txt);
    }
&TX
&SA A2mPrintError(), A2mToGdi(), A2mToHtml(), A2mToRtf(), A2mToMif()
======================================================================== */

U_ch *A2MFILE::error_msg()
{
    static char msg[128];

    sprintf(msg, "%s[%d;%d]", af_cpp->filename, af_cpp->cline + 1, /* JMP 11-09-99 */
            af_cpp->ccol + 1); /* JMP 11-09-99 */
    return((U_ch *)msg);
}

/*NH*/
/***************** Catalogue de paragraphes *********************/

/*NH*/
int A2MPPR::find(char * partag)
{
    int     i;

    for(i = 0 ; i < A2M_NB_PPRS ; i++)
        if(strcmp(A2M_PPRS[i].pp_tag, partag) == 0)
            return(i);

    return(-1);
}

/*NH*/
/*NH*/
A2MPPR *A2MPPR::create(
    char    *partag
)
{
    int     i = A2MPPR::find(partag);

    if(i >= 0) return(A2M_PPRS + i);

    A2M_PPRS = (A2MPPR *) SCR_realloc(A2M_PPRS, sizeof(A2MPPR), A2M_NB_PPRS, A2M_NB_PPRS + 1);
    SCR_strlcpy((U_ch *)A2M_PPRS[A2M_NB_PPRS].pp_tag, (U_ch *)partag, 31);
    A2M_PPRS[A2M_NB_PPRS].pp_spaceb = 4;
    A2M_PPRS[A2M_NB_PPRS].pp_spacea = 2;
    A2M_PPRS[A2M_NB_PPRS].pp_fnt.af_family = 'A';
    A2M_PPRS[A2M_NB_PPRS].pp_fnt.af_size = 10;

    A2M_NB_PPRS++;
    return(A2M_PPRS + A2M_NB_PPRS - 1);
}

/*NH*/
int A2MFILE::read_par_string(U_ch * str)
{
    int     ch;

    CppSkipSpaces(af_cpp);
    ch = CppGetc(af_cpp);
    if(ch != '=') {
        CppUngetc(af_cpp, ch);
        print_error((U_ch *)"Syntax error");
        return(-1);
    }
    CppSkipSpaces(af_cpp);
    CppReadWord(af_cpp, str, 64);
    return(0);
}

/*NH*/
int A2MFILE::read_par_val()
{
    char    str[65];

    if(read_par_string((U_ch *)str) < 0) return(0);
    return(atoi(str));
}

/*NH*/
int A2MFILE::read_par_chars(char * chars, int upper)
{
    char    str[65];
    int     pos;

    if(read_par_string((U_ch *)str) < 0) return(0);
    if(upper) SCR_upper((U_ch *)str);
    pos = U_pos(str[0], (U_ch *)chars);
    if(pos < 0) pos = 0;
    return(pos);
}

/*NH*/
int A2MFILE::read_par_char()
{
    char    str[65];

    if(read_par_string((U_ch *)str) < 0) return(0);
    return(SCR_upper_char(str[0]));
}


/*NH*/
int A2MFILE::read_par_alias(A2MPPR * pp)
{
    char    str[65], partag[65];
    int     pos;

    if(read_par_string((U_ch *)str) < 0) return(0);
    pos = A2MPPR::find(str);
    if(pos < 0) return(0);
    strcpy(partag, pp->pp_tag);
    memcpy(pp, A2M_PPRS + pos, sizeof(A2MPPR));
    SCR_strlcpy((U_ch *)pp->pp_tag, (U_ch *)partag, 31);
    return(0);
}

/*NH*/
int A2MFILE::read_par_def()
{
    char    buf[65];
    A2MPPR  *pp;
    int     ch;

    CppSkipSpaces(af_cpp);
    CppReadWord(af_cpp, (U_ch *)buf, 64);
    if(buf[0] == 0) return(0);
    pp = A2MPPR::create(buf);

    while(1) {
        CppSkipSpaces(af_cpp);
        ch = CppGetc(af_cpp);
        if(ch == '\n' || ch == EOF) return(0);
        CppUngetc(af_cpp, ch);
        CppReadWord(af_cpp, (U_ch *)buf, 64);
        SCR_lower((U_ch *)buf);
        if(strcmp(buf, "lmargin") == 0)      pp->pp_lmarg  =  read_par_val();
        else if(strcmp(buf, "spacea") == 0)  pp->pp_spacea =  read_par_val();
        else if(strcmp(buf, "spaceb") == 0)  pp->pp_spaceb =  read_par_val();
        else if(strcmp(buf, "number") == 0)  pp->pp_number =  read_par_val();
        else if(strcmp(buf, "html") == 0)    pp->pp_html   =  read_par_val();
        else if(strcmp(buf, "justify") == 0) pp->pp_just   =  read_par_chars("LCRDJ", 1);
        else if(strcmp(buf, "keepwn") == 0)  pp->pp_keepwn =  read_par_chars("NY", 1);
        else if(strcmp(buf, "newpage") == 0) pp->pp_newpage=  read_par_chars("NY", 1);
        else if(strcmp(buf, "bullet") == 0)  pp->pp_bullet =  read_par_chars("NY", 1);
        else if(strcmp(buf, "color") == 0)   pp->pp_fnt.af_color = read_par_chars("Bwrgbcmy", 0);
        else if(strcmp(buf, "family") == 0)  pp->pp_fnt.af_family =  read_par_char();
        else if(strcmp(buf, "size") == 0)    pp->pp_fnt.af_size =  read_par_val();
        else if(strcmp(buf, "italic") == 0)  pp->pp_fnt.af_italic =  read_par_chars("NY", 1);
        else if(strcmp(buf, "bold") == 0)    pp->pp_fnt.af_bold =  read_par_chars("NY", 1);
        else if(strcmp(buf, "nowrap") == 0)  pp->pp_nowrap =  read_par_chars("NY", 1); /* JMP 24-01-2004 */
        else if(strcmp(buf, "underline") == 0)pp->pp_fnt.af_underline =  read_par_chars("NY", 1);
        else if(strcmp(buf, "copy") == 0)    read_par_alias(pp);
        else {
            print_error((U_ch *)"Syntax error");
            CppSkipToEol(af_cpp);
            return(0);
        }
    }
}



/*NH*/
int A2mReadA2mIni(char * filename)
{
    U_ch    buf[256];

    if(IniReadTxtParm((U_ch *)filename, (U_ch *)"A2M", (U_ch *)"ESC", buf, 255) == 0)
        if(buf[0]) A2M_ESCCH = buf[0];
    if(IniReadTxtParm((U_ch *)filename, (U_ch *)"A2M", (U_ch *)"CMD", buf, 255) == 0)
        if(buf[0]) A2M_CMDCH = buf[0];
    if(IniReadTxtParm((U_ch *)filename, (U_ch *)"A2M", (U_ch *)"DEFCH", buf, 255) == 0)
        if(buf[0]) A2M_DEFCH = buf[0];
    if(IniReadTxtParm((U_ch *)filename, (U_ch *)"A2M", (U_ch *)"SEP", buf, 255) == 0)
        if(buf[0]) A2M_SEPCH = buf[0];
    if(IniReadTxtParm((U_ch *)filename, (U_ch *)"A2M", (U_ch *)"PAR", buf, 40) == 0)
        strcpy((char *)A2M_CURTAG, (char *)buf);

    IniReadNumParm((U_ch *)filename, (U_ch *)"A2M", (U_ch *)"LF_ON",       &A2M_LFON);
    IniReadNumParm((U_ch *)filename, (U_ch *)"A2M", (U_ch *)"BL_ON",       &A2M_BLON);
    IniReadNumParm((U_ch *)filename, (U_ch *)"A2M", (U_ch *)"TBREAK",      &A2M_TBREAK);
    IniReadNumParm((U_ch *)filename, (U_ch *)"A2M", (U_ch *)"TPAGE",       &A2M_TPAGE);
    IniReadNumParm((U_ch *)filename, (U_ch *)"A2M", (U_ch *)"GPAGE",       &A2M_GPAGE);
    return(0);
}


char    A2M_PER_CH[] = "YSQMWD";
int     A2M_PER_NB[] = {1, 2, 4, 12, 52, 365};

/*NH*/
int A2mAnalysePeriod(char * str, double * period, double * skip)
{
    int     i, j, nb_per, year, sub;

    *period = *skip = 0.0;
    for(i = 0; i < 4; i++)
        if(!SCR_is_num(str[i])) break;
    if(i == 0) goto fin;

    nb_per = U_pos(toupper(str[i]), (U_ch *)A2M_PER_CH);
    if(nb_per < 0) goto fin;

    str[i] = 0;
    year = atoi(str);
    str[i] = A2M_PER_CH[nb_per];

    i++;
    j = i;
    while(SCR_is_num(str[i])) i++;
    str[i] = 0;
    sub = atoi(str + j);
    if(A2M_PER_NB[nb_per] < sub) goto fin;

    *skip = 1.0/A2M_PER_NB[nb_per];
    *period = (double) year + *skip * (sub - 1);

fin:
    return(0);
}

/*NH*/
/*------------- READ TOPICS --------------------*/
int A2mTopicSort(const void* c1, const void* c2)
{
    A2MTOP *t1 = (A2MTOP *)c1;
    A2MTOP *t2 = (A2MTOP *)c2;

    if(t1->atp_lg < t2->atp_lg) return(1);
    return(-1);
}


/*NH*/
int A2mAdd1Topic(A2MOBJ *ao)
{
    A2MTOP  *atp;

    atp = (A2MTOP *)ao->ao_ptr;
    if(A2M_NB_TOPICS % 100 == 0)
        A2M_TOPICS = (A2MTOP **) SCR_realloc(A2M_TOPICS,
                                             sizeof(A2MTOP *), A2M_NB_TOPICS, A2M_NB_TOPICS + 100);
    A2M_TOPICS[A2M_NB_TOPICS] = atp;
    A2M_NB_TOPICS++;
    ao->ao_ptr = 0;
    return(0);
}



/*NH*/
int A2MFILE::read_all_topics()
{
    int     ch;
    A2MOBJ  *ao;
    A2MTOP  *atp;
    char    str[51];

    while(1) {
        ch = CppGetc(af_cpp);
        if(ch == EOF) break;
        else if(ch == '\n') continue;
        else if(ch == A2M_CMDCH) {
            CppReadWord(af_cpp, (U_ch *)str, 50);
            SCR_lower((U_ch *)str);
            if(strcmp(str, "cmd") == 0) {
                def_ch(&A2M_CMDCH);
                CPP_DIRCH = A2M_CMDCH;
            }
            else if(strcmp(str, "def") == 0) {
                def_ch(&A2M_DEFCH);
                CPP_DEFCH = A2M_DEFCH;
            }
            else if(strcmp(str, "topiclink") == 0) {
                atp = 0;
                if(A2M_NB_TOPICS) atp = A2M_TOPICS[A2M_NB_TOPICS - 1];
                read_topic_link(atp);
            }
            else if(strcmp(str, "topicslink") == 0) {
                read_topics_link();
            }
            else if(strcmp(str, "topic") == 0) {
                ao = read_topic();
                A2mAdd1Topic(ao);
                delete ao;
            }
            else if(strcmp(str, "topicalias") == 0) {
                ao = read_topic_alias();
                A2mAdd1Topic(ao);
                delete ao;
            }
            else if(strcmp(str, "bminidoc") == 0) {
                read_anchor(1);
            }
            else
                CppSkipToEol(af_cpp);
        }
        else
            CppSkipToEol(af_cpp);
    }

    return(0);
}

/*NH*/
int A2mReadTopics(char * a2mfile)
{
    A2MFILE *af;
    CPPFILE *cpp;
    int     oldcmdch = A2M_CMDCH;
    int     olddefch = A2M_DEFCH;
    int     tcase    = A2M_TOPS_CASE;
    int     tauto    = A2M_TOPS_AUTO;
    int     ttitle   = A2M_TOPS_TITLE;
    int     tpartial = A2M_TOPS_PARTIAL;

    CPP_DIRCH = A2M_CMDCH;
    CPP_DEFCH = A2M_DEFCH;

    cpp = CppOpen(a2mfile, 0);
    if(cpp == 0) return(-1);
    af = new A2MFILE();
    af->af_cpp = cpp;

    A2mFreeTopics();
    af->read_all_topics();
        qsort(A2M_TOPICS, A2M_NB_TOPICS, sizeof(A2MTOP *),
            (int (*)(const void *, const void *))A2mTopicSort);

    delete af;

    A2M_CMDCH = oldcmdch;
    A2M_DEFCH = olddefch;
    A2M_TOPS_CASE = tcase;
    A2M_TOPS_AUTO = tauto;
    A2M_TOPS_TITLE = ttitle;
    A2M_TOPS_PARTIAL = tpartial;

    return(0);
}
/*NH*/
int A2mFreeTopics()
{
    int     i;

    for(i = 0 ; i < A2M_NB_TOPICS ; i++)
        delete A2M_TOPICS[i];

    SCR_free(A2M_TOPICS);
    A2M_TOPICS = 0;
    A2M_NB_TOPICS = 0;
    A2mFreeAnchors();
    return(0);
}

/*NH*/
U_ch *A2mHHTopic(U_ch *line)
{
    A2MTOP  *atp;
    int     i;
    U_ch    txt[2048], txtu[2048], rtxt[2048];

    if(strlen((char *)line) > 2000 || A2M_HTML_AUTOLINK == 0) /* JMP 20-10-01 */
        return(SCR_stracpy(line));
    strcpy((char *)txt, (char *)line);
    strcpy((char *)txtu, (char *)txt);
    SCR_upper(txtu);
    for(i = 0 ; i < A2M_NB_TOPICS ; i++) {
        atp = A2M_TOPICS[i];
        if(atp->atp_nb == A2M_CURTOPIC) continue;
        if(atp->atp_linkauto == 0) continue;

//        if(A2mHHKeepKw(A2M_TOPICS[i]) == 0) continue;
        if(A2mHHReplace1(rtxt, txt, txtu, atp)) {
            strcpy((char *)txt, (char *)rtxt);
            strcpy((char *)txtu, (char *)txt);
            SCR_upper(txtu);
        }
    }
    return(SCR_stracpy(txt));
}


/*NH*/
int A2mHHKeepKw(U_ch * keyw)
{
    int     i;

    if(keyw[0] == 0) return(0);
    for(i = 0 ; keyw[i] ; i++)
        if(keyw[i] != '_' && !SCR_is_anum(keyw[i])) return(0);
    return(1);
}

#define lettre(x)   (SCR_is_anum(x) || (x) == '_')
/*NH*/
int A2mHHCalcPosH(U_ch * txt, int pos, int * posH)
{
    int     i;

    if(pos == 0) return(-1);
    for(i = pos - 1 ; i >= 0 ; i--) {
        if(txt[i] != A2M_ESCCH) continue;
        if(U_is_in(txt[i + 1], "LH")) return(-1);
        if(!U_is_in(txt[i + 1], "hl")) continue;
        for(i = i + 2 ; txt[i] ; i++) {
            if(txt[i] != A2M_ESCCH || !U_is_in(txt[i + 1], "LH")) continue;
            *posH = i + 2;
            return(0);
        }
    }
    return(-1);
}

/*NH*/
int A2mHHCalcPosA(U_ch * txt, int shift, int pos, int * posH)
{
    int     i;

    if(shift + pos == 0) return(-1);
    for(i = shift + pos - 1 ; i >= shift ; i--) {
        if(txt[i] != A2M_ESCCH) continue;
        if(!U_is_in(txt[i + 1], "aA")) continue;
        for(i = i + 3 ; txt[i] ; i++) {
            if(!U_is_in(txt[i], "'\"")) continue;
            *posH = i + 1;
            return(0);
        }
    }
    return(-1);
}
/*NH*/
int A2mHHReplace1(U_ch* res, U_ch* txt, U_ch* txtu, A2MTOP* atp)
{
    U_ch    *keyw = atp->atp_keyws, *line = txt;
    int     ch, pos, shift = 0, posH, rc = 0;
    int     lgkw = (int)strlen((char *)keyw);
    U_ch    esch[3], escH[3], buf[128];

    strcpy((char *)esch, " h");
    strcpy((char *)escH, " H");
    escH[0] = esch[0] = A2M_ESCCH;

    if(atp->atp_linkcase == 0) {
        line = txtu;
        keyw = atp->atp_keywsu;
    }

    res[0] = 0;
    while(1) {
        pos = U_index(line + shift, keyw);
        if(pos < 0) {
            strcat((char *)res, (char *)txt + shift);
            return(rc);
        }

        /* Check partiel */
        if(atp->atp_linkpart == 0) {
            if(((shift + pos > 0 && lettre(txt[shift + pos - 1])) &&
                    !(shift + pos > 1 && txt[shift + pos - 2] == A2M_ESCCH)) ||
                    (lettre(txt[shift + pos + lgkw]))) {
                ch = txt[shift + pos + lgkw];
                txt[shift + pos + lgkw] = 0;
                strcat((char *)res, (char *)txt + shift);
                txt[shift + pos + lgkw] = ch;
                shift += pos + lgkw;
                rc = 1;
                continue;
            }
        }

        if(A2mHHCalcPosH(txt, shift + pos, &posH) == 0) {
            ch = txt[posH];
            txt[posH] = 0;
            strcat((char *)res, (char *)txt + shift);
            txt[posH] = ch;
            shift = posH;
            rc = 1;
            continue;
        }

        if(A2mHHCalcPosA(txt, shift, pos, &posH) == 0) {
            ch = txt[posH];
            txt[posH] = 0;
            strcat((char *)res, (char *)txt + shift);
            txt[posH] = ch;
            shift = posH;
            rc = 1;
            continue;
        }

        ch = txt[shift + pos];
        txt[shift + pos] = 0;
        strcat((char *)res, (char *)txt + shift);
        txt[shift + pos] = ch;
        ch = txt[shift + pos + lgkw];
        txt[shift + pos + lgkw] = 0;
        strcat((char *)res, (char *)esch);
        sprintf((char *)buf, "<%d>", atp->atp_nb);
        strcat((char *)res, (char *)buf);
        strcat((char *)res, (char *)txt + shift + pos);
        strcat((char *)res, (char *)escH);
        txt[shift + pos + lgkw] = ch;
        shift += pos + lgkw;
        rc = 1;
    }
}


/****************** ANCHORS *****************************/

int         A2M_NB_ANCHORS = 0, A2M_IN_ANCHOR = 0;
A2MANCHOR   **A2M_ANCHORS = 0;

/*NH*/
int A2MFILE::read_anchor(int save)
{
    A2MANCHOR   *aa;
    int         ch, nl = 0;
    U_ch        str[128];
    A2MOBJ      *ao;

    if(save) {
        if(A2M_NB_ANCHORS % 100 == 0)
            A2M_ANCHORS = (A2MANCHOR **) SCR_realloc(A2M_ANCHORS,
                          sizeof(A2MANCHOR *), A2M_NB_ANCHORS, A2M_NB_ANCHORS + 100);
        aa = A2M_ANCHORS[A2M_NB_ANCHORS] = (A2MANCHOR *) SCR_malloc(sizeof(A2MANCHOR));
        A2M_NB_ANCHORS++;
    }

    CppSkipSpaces(af_cpp);
    CppReadWord(af_cpp, str, 19);
    if(save) strcpy((char *)aa->aa_name, (char *)str);
    CppSkipToEol(af_cpp);
    A2M_IN_ANCHOR++;
    while(1) {
        if(save)
            aa->aa_aos = (A2MOBJ **) SCR_realloc(aa->aa_aos, sizeof(A2MOBJ),
                                                 aa->aa_nb_aos, aa->aa_nb_aos + 1);
        ao = read_obj();
        if(save) aa->aa_aos[aa->aa_nb_aos++] = ao;
        else     delete ao;

        while(1) {
            ch = CppGetc(af_cpp);
            if(!SCR_is_space(ch)) break; /* JMP 29-03-00 */
        }
        if(ch == EOF) break;
        if(ch == A2M_CMDCH) {
            CppReadWord(af_cpp, str, 120);
            if(strcmp((char *)str, "eminidoc") != 0) {
                CppRecord(af_cpp, str);
                CppUngetc(af_cpp, A2M_CMDCH);
            }
            else {
                CppSkipToEol(af_cpp);
                break;
            }
        }

        if(ao == 0) break;
    }
    A2M_IN_ANCHOR--;
    return(0);
}

/*NH*/
int A2mFreeAnchors()
{
    int     i, j;

    for(i = 0 ; i < A2M_NB_ANCHORS ; i++)
        for(j = 0 ; j < A2M_ANCHORS[i]->aa_nb_aos ; j++)
            delete A2M_ANCHORS[i]->aa_aos[j];

    SCR_free(A2M_ANCHORS);
    A2M_ANCHORS = 0;
    A2M_NB_ANCHORS = 0;
    return(0);
}

/*NH*/
int A2mFindAnchor(char *ref)
{
    int     i;

    for(i = 0 ; i < A2M_NB_ANCHORS ; i++)
        if(strcmp((char *)A2M_ANCHORS[i]->aa_name, ref) == 0) return(i);

    return(-1);
}


int     A2M_NB_FNOTES = 0;
char    **A2M_FNOTES = 0;

/*NH*/
int A2mFreeFNotes()
{
    if(A2M_NB_FNOTES == 0) return(0);

    SCR_add_ptr((U_ch***)&A2M_FNOTES, &A2M_NB_FNOTES, 0L);
    SCR_free_tbl((U_ch**)A2M_FNOTES);

    A2M_NB_FNOTES = 0;
    A2M_FNOTES = 0;
    return(0);
}

/*NH*/
int A2mAddFNote(char* ref)
{
    SCR_add_ptr((U_ch***)&A2M_FNOTES, &A2M_NB_FNOTES, (U_ch *)ref);
    return(0);
}




