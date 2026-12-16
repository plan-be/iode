/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"

/***************************************************************/

std::string A2M_CURTAG1, A2M_CURCTAG;
U_ch    A2M_GALIGN;
int     A2M_CUROBJ = 0;
int     A2M_CURTOPIC = -1;

/*********** MODIFIABLES PAR PROGRAMME *****************/
std::string A2M_IMGPATH;  /* JMP 24-09-10 */
std::string A2M_IGNORECHARS;
std::vector<double> A2M_TWIDTHS;

/*NH*/
/**
 *  @brief Opens the A2M file `filename` (type 0) or a memory stream (type 2). Check is_open() after
 *         the construction.
 */
A2MFILE::A2MFILE(const std::string& filename, int type)
{
    A2M_CURTAG1.clear();
    A2M_CURCTAG.clear();
    A2M_CURTOPIC = -1;

    CPP_DIRCH = A2M_CMDCH;
    CPP_DEFCH = A2M_DEFCH;

    af_cpp.reset(CppOpen((char *)filename.c_str(), type));
    if(!af_cpp) return;
    create_par_catalog();
}

/*NH*/
/**
 *  @brief Closes the file (see af_cpp and af_fda2m). If it was open, resets the page header and
 *         footer (A2M_PGHEAD, A2M_PGFOOT).
 */
A2MFILE::~A2MFILE()
{
    if(!is_open()) return;
    A2M_PGHEAD.reset();
    A2M_PGFOOT.reset();
}

/**
 *  @brief Creates a new paragraph with the tag `tag`. If tag is empty, the tag is the current tag
 *         defined by A2M_CURTAG1 (only for the next paragraph) or A2M_CURTAG, or "par_0".
 */
A2MPAR::A2MPAR(const std::shared_ptr<A2MPPRCAT>& pprs, const std::string& tag) : ap_pprs(pprs)
{
    if(!tag.empty()) set_tag(tag);
    else {
        if(!A2M_CURTAG1.empty()) {
            set_tag(A2M_CURTAG1);
            A2M_CURTAG1.clear();
        }
        else if(!A2M_CURTAG.empty()) set_tag(A2M_CURTAG);
        else                   set_tag("par_0");
    }
}

/**
 *  @brief Creates a new paragraph with the tag `tag` and the text `txt`.
 */
A2MPAR::A2MPAR(const std::shared_ptr<A2MPPRCAT>& pprs, const std::string& tag, const std::string& txt) : A2MPAR(pprs, tag)
{
    add_line(txt);
}

A2MPAR::~A2MPAR()
{
}

/*NH*/
void A2MPAR::set_tag(const std::string& tag)
{
    ap_tag = tag;
}

/**
 *  @brief Returns the properties of the tag of the paragraph in its catalog.
 */
A2MPPR A2MPAR::get_ppr() const
{
    if(ap_pprs) return ap_pprs->get(ap_tag);
    return A2MPPR();
}

/**
 *  @brief Sets ap_ppr to the properties of the tag of the paragraph in its catalog.
 */
void A2MPAR::set_ppr()
{
    ap_ppr = get_ppr();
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

A2MTOP::~A2MTOP() = default;







/*NH*/
int A2MTBL::add_line(int type, int pos)
{
    A2MTL&  tl = at_tls.emplace_back();

    if(type == 0) tl.atl_tcs.resize(at_nc);
    tl.atl_type = type;
    tl.atl_hbf = pos;
    return(0);
}

/*NH*/
int A2MTBL::set_nc(int nc)
{
    if(nc <= at_nc) return(0);
    for(A2MTL& tl : at_tls)
        tl.atl_tcs.resize(nc);
    if(!at_widths.empty()) at_widths.resize(nc, at_widths.back());

    at_nc = nc;
    return(0);
}


A2MTBL::~A2MTBL() = default;

A2MGRF::A2MGRF()
{
    int     i;

    for(i = 0 ; i < 3 ; i++)
        ag_mins[i] = ag_maxs[i] = SCR_NOT_AVAIL;
}


A2MGRF::~A2MGRF()
{
}

A2MOBJ::A2MOBJ(int type, const std::shared_ptr<A2MPPRCAT>& pprs)
{
    ao_type = type;
    switch(type) {
    case A2M_PAR   :
        ao_ptr = std::make_unique<A2MPAR>(pprs);
        break;
    case A2M_TBL   :
        ao_ptr = std::make_unique<A2MTBL>();
        break;
    case A2M_GRF   : {
        auto ag = std::make_unique<A2MGRF>();
        ag->ag_pprs = pprs;
        ao_ptr = std::move(ag);
        break;
        }
    case A2M_TOPIC :
    case A2M_TOPICALIAS:
        ao_ptr = std::make_unique<A2MTOP>();
        break;
    case A2M_PAGE  :
        ao_ptr = std::make_unique<A2MPAGE>();
        break;
    case A2M_LINE  :
        ao_ptr = std::make_unique<A2MLINE>();
        break;
    case A2M_GOTO  :
        ao_ptr = std::make_unique<A2MGOTO>();
        break;
    case A2M_MARGINS :
        ao_ptr = std::make_unique<A2MMARGINS>();
        break;
    default :
        break;
    }
}

/*NH*/
std::string A2MFILE::read_var()
{
    CppSkipSpaces(af_cpp.get());
    U_ch *txt = CppReadToChars(af_cpp.get(), (U_ch *)"\n");
    std::string var = txt ? (char *)txt : "";
    SCR_free(txt);
    CppGetc(af_cpp.get()); /* read \n */
    return(var);
}


/*NH*/
int A2MFILE::read_int()
{
    int     i;

    i = CppReadLong(af_cpp.get());
    if(i == EOF) return(-1);
    CppSkipToEol(af_cpp.get());
    return(i);
}

/*NH*/
int A2MFILE::def_ch(int& escch)
{
    int     ch;

    CppSkipSpaces(af_cpp.get());
    ch = CppGetc(af_cpp.get());
    if(ch == EOF) return(0);
    if(ch == '\n') return(0);
    escch = ch;
    CppSkipToEol(af_cpp.get());
    return(0);
}

/*NH*/
std::string A2MFILE::def_par()
{
    char    str[51];

    CppSkipSpaces(af_cpp.get());
    CppReadWord(af_cpp.get(), (U_ch *)str, 50);
    CppSkipToEol(af_cpp.get());
    return(std::string(str).substr(0, 40));
}

/*NH*/

/*NH*/
std::unique_ptr<A2MOBJ> A2MFILE::read_line(
    int     type
)

{
    std::unique_ptr<A2MOBJ> ao;
    A2MLINE *al;

    ao = std::make_unique<A2MOBJ>(A2M_LINE);
    al = ao->get<A2MLINE>();

    al->al_type = type;
    if(type == 0) al->al_type = (short)CppReadLong(af_cpp.get());
    CppSkipToEol(af_cpp.get());
    return(ao);
}

/*NH*/
std::unique_ptr<A2MOBJ> A2MFILE::read_goto()

{
    std::unique_ptr<A2MOBJ> ao;
    A2MGOTO *ag;

    ao = std::make_unique<A2MOBJ>(A2M_GOTO);
    ag = ao->get<A2MGOTO>();

    ag->ag_x = CppReadDbl(af_cpp.get());
    ag->ag_y = CppReadDbl(af_cpp.get());
    CppSkipToEol(af_cpp.get());
    return(ao);
}

/*NH*/
std::unique_ptr<A2MOBJ> A2MFILE::read_margins()

{
    std::unique_ptr<A2MOBJ> ao;
    A2MMARGINS  *am;

    ao = std::make_unique<A2MOBJ>(A2M_MARGINS);
    am = ao->get<A2MMARGINS>();

    am->am_left     = CppReadDbl(af_cpp.get());
    am->am_right    = CppReadDbl(af_cpp.get());
    am->am_top      = CppReadDbl(af_cpp.get());
    am->am_bottom   = CppReadDbl(af_cpp.get());
    CppSkipToEol(af_cpp.get());
    return(ao);
}

/*NH*/
/*NH*/
std::unique_ptr<A2MOBJ> A2MFILE::read_page()
{
    std::unique_ptr<A2MOBJ> ao;
    A2MPAGE *apg;

    ao = std::make_unique<A2MOBJ>(A2M_PAGE);
    apg = ao->get<A2MPAGE>();

    CppSkipToEol(af_cpp.get());
    return(ao);
}

/*NH*/
/*NH*/
std::unique_ptr<A2MOBJ> A2MFILE::read_topic()
{
    std::unique_ptr<A2MOBJ> ao;
    A2MTOP  *atp;

    ao = std::make_unique<A2MOBJ>(A2M_TOPIC);
    atp = ao->get<A2MTOP>();

    A2M_CURTOPIC = atp->atp_nb = (short)CppReadLong(af_cpp.get());
    atp->atp_level = (short)CppReadLong(af_cpp.get());
    CppSkipSpaces(af_cpp.get());
    read_topic_keyws(*atp);
    CppSkipToEol(af_cpp.get());
    return(ao);
}

/**
 *  @brief Reads the keywords of a topic up to the end of the line and sets atp_keyws,
 *         atp_keywsu (uppercase) and atp_lg.
 */
void A2MFILE::read_topic_keyws(A2MTOP& atp)
{
    U_ch    *keyws = CppReadToChars(af_cpp.get(), (U_ch *)"\n");

    if(keyws == 0) keyws = SCR_stracpy((U_ch *)"");
    SCR_strip(keyws);
    atp.atp_keyws = (char *)keyws;
    SCR_upper(keyws);
    atp.atp_keywsu = (char *)keyws;
    SCR_free(keyws);
    atp.atp_lg = (short)atp.atp_keyws.size();
}

/*NH*/
/*NH*/
std::unique_ptr<A2MOBJ> A2MFILE::read_topic_alias()
{
    std::unique_ptr<A2MOBJ> ao;
    A2MTOP  *atp;

    ao = std::make_unique<A2MOBJ>(A2M_TOPICALIAS);
    atp = ao->get<A2MTOP>();

    atp->atp_nb = A2M_CURTOPIC;
    CppSkipSpaces(af_cpp.get());
    read_topic_keyws(*atp);
    CppSkipToEol(af_cpp.get());
    return(ao);
}

/*NH*/
// atp receives the link options read
int A2MFILE::read_topic_link(A2MTOP& atp)
{
    char    buf[65];
    int     ch, val;

    while(1) {
        CppSkipSpaces(af_cpp.get());
        ch = CppGetc(af_cpp.get());
        if(ch == '\n' || ch == EOF) return(0);
        CppUngetc(af_cpp.get(), ch);
        CppReadWord(af_cpp.get(), (U_ch *)buf, 64);
        SCR_lower((U_ch *)buf);
        if(strcmp(buf, "auto") == 0) {
            val = read_par_chars("NY", 1);
            atp.atp_linkauto = val;
        }
        else if(strcmp(buf, "case") == 0) {
            val = read_par_chars("NY", 1);
            atp.atp_linkcase = val;
        }
        else if(strcmp(buf, "partial") == 0) {
            val = read_par_chars("NY", 1);
            atp.atp_linkpart = val;
        }
        else if(strcmp(buf, "title") == 0) {
            val = read_par_chars("NY", 1);
            atp.atp_linktitle = val;
        }
        else {
            print_error("Syntax error");
            CppSkipToEol(af_cpp.get());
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
        CppSkipSpaces(af_cpp.get());
        ch = CppGetc(af_cpp.get());
        if(ch == '\n' || ch == EOF) return(0);
        CppUngetc(af_cpp.get(), ch);
        CppReadWord(af_cpp.get(), (U_ch *)buf, 64);
        SCR_lower((U_ch *)buf);
        if(strcmp(buf, "auto") == 0)         A2M_TOPS_AUTO = read_par_chars("NY", 1);
        else if(strcmp(buf, "case") == 0)    A2M_TOPS_CASE = read_par_chars("NY", 1);
        else if(strcmp(buf, "partial") == 0) A2M_TOPS_PARTIAL = read_par_chars("NY", 1);
        else if(strcmp(buf, "title") == 0)   A2M_TOPS_TITLE = read_par_chars("NY", 1);
        else {
            print_error("Syntax error");
            CppSkipToEol(af_cpp.get());
            return(0);
        }
    }
}


/*NH*/
/*NH*/
std::unique_ptr<A2MOBJ> A2MFILE::read_par()
{
    int     ch, i;
    std::unique_ptr<A2MOBJ> ao;
    A2MPAR  *ap;
    U_ch    *line;
    U_ch    ignorechars[256]; /* JMP 24-07-2014 */

    ao = std::make_unique<A2MOBJ>(A2M_PAR, af_pprs);
    ap = ao->get<A2MPAR>();

    ap->ap_lfon = A2M_LFON;
    while(1) {
        ch = CppGetc(af_cpp.get());
        if(ch != EOF) CppUngetc(af_cpp.get(), ch);
        if(ch == A2M_CMDCH || ch == EOF) break;
        line = CppReadLine(af_cpp.get());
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
            if(!A2M_IGNORECHARS.empty())
                SCR_strlcpy(ignorechars + strlen((char *)ignorechars), (U_ch *)A2M_IGNORECHARS.c_str(), 200);   /* JMP 24-07-2014 */

            for(i = 0 ; line[i] ; i++)
                if(!U_is_in(line[i], (char *)ignorechars)) break; /* JMP 24-07-2014 */
            if(line[i] == 0) {
                SCR_free(line);
                break;
            }
        }

        if(!ap->ap_strs.no_line()) {
            if(A2M_LFON) ap->add_newline();
            else         ap->add_line(" ");
        }

        std::string txt = (char *)line;
        SCR_free(line);
        if(A2M_BLON == 0) A2mSupdbl(txt, 1);
        ap->add_line(txt);
    }

    if(ap->ap_strs.no_line()) ao.reset();

    return(ao);
}

/*NH*/
int A2mSupdbl(std::string& txt, int ljust)
{
    size_t  i = 0, j = 0;
    int     prev = 1;

    if(ljust == 0)
        for(; i < txt.size() ; i++, j++) if(txt[i] !=  ' ') break;

    for(; i < txt.size() ; i++) {
        if(txt[i] != ' ' || prev == 0) {
            txt[j++] = txt[i];
            if(txt[i] == ' ') prev = 1;
            else              prev = 0;
        }
    }

    txt.resize(j);
    if(j > 0 && txt[j - 1] == ' ') {
        if(ljust || j > 1) txt.resize(j - 1);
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
int A2MFILE::read_tbl_line(A2MTBL& at, int pos)
{
    U_ch    chars[3], *cell, str[51];
    A2MTC   *tc;
    A2MPAR  *ap;
    int     ch, col = 0, tag;

    sprintf((char *)chars, "\n%c", A2M_SEPCH);
    at.add_line(0, pos);

    while(1) {
        if(col >= at.at_nc) {
            at.set_nc(col + 1);
            /*   A2mPrintError(af, "Too many columns");
               CppSkipToEol(af->af_cpp.get());
               return;
            */
        }
        tc = &at.at_tls.back().atl_tcs[col];

        ch = CppGetc(af_cpp.get());

        if(ch == ' ') {         // JMP 6/1/2022 pour accepter les tableaux | 21|... sans avoir 21 colonnes
            tc->atc_ncells = 0; // Si le char 1 == ' ' on le skippe et on ne prend pas l'entier qui
        }                        // suit comme le #cols à regrouper (span)
        else if(ch == '-' || ch == '+') {   // a signed number (e.g. "&-5.3") is the text of the cell, not a span
            CppUngetc(af_cpp.get(), ch);
            tc->atc_ncells = 0;
        }
        else {
            CppUngetc(af_cpp.get(), ch);
            tc->atc_ncells = (short)CppReadLong(af_cpp.get());
            if(tc->atc_ncells < 0) tc->atc_ncells = 0;
        }

        if(tc->atc_ncells == 0) {
            tc->atc_ncells = 1;
            tc->atc_center = (pos == 1) ? 0 : 1;
        }
        else {
            ch = CppGetc(af_cpp.get());
            tc->atc_center = U_pos(ch, (U_ch *)"LCRDJN");     /* JMP 17-03-00 */
            if(tc->atc_center < 0) {
                tc->atc_center = 0;
                CppUngetc(af_cpp.get(), ch);
            }
            if(tc->atc_center >= 5) tc->atc_center++; /* JMP 17-03-00 */
        }
        ch = CppGetc(af_cpp.get());
        tag = 0;
        if(ch == '<') {
            CppSkipSpaces(af_cpp.get());
            CppReadWord(af_cpp.get(), str, 50);
            CppSkipSpaces(af_cpp.get());
            ch = CppGetc(af_cpp.get());
            if(ch != '>') {
                CppUngetc(af_cpp.get(), ch);
                print_error("Syntax error");
            }
            else tag = 1;
            tc->atc_center = 5; /* JMP 28-01-99 */
        }
        else CppUngetc(af_cpp.get(), ch);

        cell = CppReadToChars(af_cpp.get(), chars);
        if(cell == 0) cell = SCR_stracpy((U_ch *)" ");
        if(tag) {
            // the tag is set explicitly: an empty tag (<>) must not take A2M_CURTAG1 or A2M_CURTAG
            ap = new A2MPAR(af_pprs, "par_0");
            ap->set_tag((char *)str);
        }
        else {
            sprintf((char *)str, "%s%s",
                    A2M_TBLHBF[pos], A2M_TBLTAGS[_min_(4,tc->atc_center)]); // CORR JMP 31/3/2017 atc_center = 6 !!
            ap = new A2MPAR(af_pprs, (char *)str);
        }
        std::string celltxt = (char *)cell;
        SCR_free(cell);
        if(A2M_BLON == 0) A2mSupdbl(celltxt, col);
        ap->add_line(celltxt);
        tc->atc_par.reset(ap);

        ch = CppGetc(af_cpp.get());
        if(ch == '\n' || ch == EOF) return(0);
        col += tc->atc_ncells;
    }

}

/*NH*/
int A2MFILE::read_tbl_width(A2MTBL& at)
{
    U_ch    str[256];     // CppReadString(..., 255)
    int     j, i = 0;
    /*
    #ifndef WATCOM
        double  atof();
    #endif
    cft stdlib.h
    /* JMP 04-01-98 */

    while(1) {
        CppSkipSpaces(af_cpp.get());
        CppReadString(af_cpp.get(), str, 255);
        if(str[0] == 0) break;
        if(at.at_widths.empty())
            at.at_widths.assign(at.at_nc, 0.0);

        at.at_widths[i] = atof((char *)str);
        if(at.at_widths[i] == 0) at.at_widths[i] = 1.0;
        i++;
        if(i >= at.at_nc) break;
    }

    if(i == 0) {                   /* JMP 18-02-99 */
        at.at_widths.clear();     /* JMP 18-02-99 */
    }
    else {
        for(j = i; j < at.at_nc ; j++)
            at.at_widths[j] = at.at_widths[i - 1];
    }

    CppSkipToEol(af_cpp.get()); /* \n */
    return(0);
}

/*NH*/
int A2mReadTblWidths(A2MFILE * af)
{
    U_ch    str[256];     // CppReadString(..., 255)
    int     i = 0;
    /*
    #ifndef WATCOM
        double  atof();
    #endif
    cft stdlib.h
    /* JMP 04-01-98 */

    A2M_TWIDTHS.clear();

    while(1) {
        CppSkipSpaces(af->af_cpp.get());
        CppReadString(af->af_cpp.get(), str, 255);
        if(str[0] == 0) break;
        double width = atof((char *)str);
        A2M_TWIDTHS.push_back(width == 0 ? 1.0 : width);
    }

    CppSkipToEol(af->af_cpp.get()); /* \n */
    return(0);
}

/*NH*/
int A2MFILE::read_par_line(std::unique_ptr<A2MPAR>& ap)
{
    U_ch    *txt;

    CppSkipSpaces(af_cpp.get());
    txt = CppReadToChars(af_cpp.get(), (U_ch *)"\n");
    if(txt && txt[0]) {
        if(!ap) ap = std::make_unique<A2MPAR>(af_pprs);
        else ap->add_newline();
        ap->add_line((char *)txt);
    }
    SCR_free(txt);
    CppGetc(af_cpp.get()); /* read \n */
    return(0);
}

/*NH*/
std::unique_ptr<A2MOBJ> A2MFILE::read_tbl()
{
    auto    ao = std::make_unique<A2MOBJ>(A2M_TBL);
    A2MTBL  *at = ao->get<A2MTBL>();
    U_ch    str[51];
    int     ch, pos = 1, i;

    /* .tb 12 */
    at->at_nc = (short)CppReadLong(af_cpp.get());
    if(at->at_nc <= 0) at->at_nc = 1;
    CppSkipSpaces(af_cpp.get());
    U_ch    *tag = CppReadToChars(af_cpp.get(), (U_ch *)"\n");
    if(tag) at->at_tag = (char *)tag;
    SCR_free(tag);
    CppSkipToEol(af_cpp.get());

    while(1) {
        ch = CppGetc(af_cpp.get());
        if(ch == EOF) goto fin;

        /* .tl ou .sep ou .te */
        if(ch == A2M_CMDCH) {
            CppReadWord(af_cpp.get(), str, 50);
            SCR_lower(str);
            if(read_cmd_no_obj((char *)str)) ; /* No action */
            else if(strcmp("twidth", (char *)str) == 0) read_tbl_width(*at);

            else if(strcmp("ttitle", (char *)str) == 0)     read_par_line(at->at_title);
            else if(strcmp("tfootnote", (char *)str) == 0)  read_par_line(at->at_footnote);

            else if(strcmp("tborder", (char *)str) == 0) at->at_border = read_int();
            else if(strcmp("tbody", (char *)str) == 0)   {
                pos = 1;
                CppSkipToEol(af_cpp.get());
            }
            else if(strcmp("theader", (char *)str) == 0) {
                pos = 0;
                CppSkipToEol(af_cpp.get());
            }
            else if(strcmp("tfooter", (char *)str) == 0) {
                pos = 2;
                CppSkipToEol(af_cpp.get());
            }
            else if(strcmp("tspaceb", (char *)str) == 0) {
                at->at_tspaceb = read_int();   /* JMP 15-03-2004 */
            }
            else if(strcmp("tspacea", (char *)str) == 0) {
                at->at_tspacea = read_int();   /* JMP 15-03-2004 */
            }

            else if(strcmp("tl", (char *)str) == 0) {
                at->add_line(1, pos);
                CppSkipToEol(af_cpp.get());
            }

            else if(strcmp("te", (char *)str) == 0) {
                CppSkipToEol(af_cpp.get());
                goto fin;
            }
            else {
                CppSkipToEol(af_cpp.get());
                print_error("Syntax error");
            }
        }

        /* &nC....&.... */
        else if(ch == A2M_SEPCH)
            read_tbl_line(*at, pos);

        else if(ch == '\n') ; /* Skip empty lines */

        else {
            print_error("Syntax error");
            CppSkipToEol(af_cpp.get());
        }
    }
fin:
    if(at->at_title) at->at_title->set_tag("TableTitle");
    if(at->at_footnote) at->at_footnote->set_tag("TableFootnote");
    for(i = 0 ; i < 2 ; i++) {
        at->at_shadcol[i] = A2M_TSHADING_COL[i];
        at->at_shadbrush[i] = A2M_TSHADING_BRUSH[i];
    }
    at->at_break = A2M_TBREAK;
    at->at_newpage = A2M_TPAGE;
    if(at->at_widths.empty() && !A2M_TWIDTHS.empty()) {  /* JMP 18-02-99 */
        at->at_widths.assign(at->at_nc, 0.0);
        for(i = 0; i < at->at_nc && i < (int)A2M_TWIDTHS.size() ; i++)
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

    for(i = 0 ; i < (int)at_tls.size() ; i++) {
        if(at_tls[i].atl_type) continue;
        for(j = 0 ; j < at_nc ; j++) {
            tc = &at_tls[i].atl_tcs[j];
            if(tc->atc_ncells <= 0) tc->atc_ncells = 1;
            // the last cell of a line may span past the last column (its span is read before
            // the next columns are added): the outputs read at_widths[] / at_ws[] up to j + span
            if(j + tc->atc_ncells > at_nc) tc->atc_ncells = at_nc - j;
            j += tc->atc_ncells - 1;
        }
    }
    return(0);
}

/*NH*/
/********** GRAPHICS **********************/

/*NH*/

std::string A2MFILE::read_gr_txt()
{
    CppSkipSpaces(af_cpp.get());
    U_ch *txt = CppReadToChars(af_cpp.get(), (U_ch *)"\n");
    std::string res = txt ? (char *)txt : "";
    SCR_free(txt);
    CppGetc(af_cpp.get()); /* read \n */
    return(res);
}

/*NH*/
double A2MFILE::read_1dbl()
{
    double  val;

    val = CppReadDbl(af_cpp.get());
    CppSkipToEol(af_cpp.get());
    return(val);
}

/*NH*/

/*NH*/
int A2MFILE::read_gr_grids(std::vector<A2MGRID>& grds)
{
    A2MGRID grd;
    U_ch    str[256];

    grd.ag_type = 0;
    while(1) {
        CppSkipSpaces(af_cpp.get());
        CppReadString(af_cpp.get(), str, 255);
        if(str[0] == 0) break;
        if(!U_is_in(str[0], "0123456789.-+")) {
            grd.ag_type = str[0];
            continue;
        }

        grd.ag_val = atof((char *)str);
        grds.push_back(grd);
    }

    CppGetc(af_cpp.get()); /* \n */
    return(0);
}

/*NH*/
int A2MFILE::read_gr_labs(std::vector<A2MLAB>& labs)
{
    U_ch    *txt;
    int     ch;
    double  val = 0;

    while(1) {
        skip_brackets();
        ch = CppGetc(af_cpp.get());
        if(U_is_in(ch, "0123456789.-+")) {
            CppUngetc(af_cpp.get(), ch);
            val = CppReadDbl(af_cpp.get());
            continue;
        }
        if(ch == '\n' || ch == EOF) break;
        if(ch != '"') continue;

        txt = CppReadQuotedString(af_cpp.get());
        A2MLAB& lab = labs.emplace_back();
        lab.al_val = val;
        lab.al_par = std::make_unique<A2MPAR>(af_pprs, "GraphLabel");
        if(txt) lab.al_par->add_line((char *)txt);
        else    lab.al_par->add_newline();     // "": no text read (as in the C version)
        SCR_free(txt);
    }

    return(0);
}

/*NH*/
int A2MFILE::read_gr_grid(std::array<short, 3>& grid)
{
    int     i;
    U_ch    str[256];

    grid[0] = grid[1] = grid[2] = 'M';
    CppSkipSpaces(af_cpp.get());
    CppReadString(af_cpp.get(), str, 255);
    CppSkipToChars(af_cpp.get(), (U_ch *)"\n");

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
int A2MFILE::read_gr_xy(std::vector<A2MGXY>& gxys, int axis)
{
    A2MGXY  *gxy;
    U_ch    str[256], ch, *txt;
    int     nxy = 0;
    double  xy[2];
    /*
    #ifndef WATCOM
        double  atof();
    #endif
    stdarg.h /* JMP 04-01-98 */

    gxy = &gxys.emplace_back();
    gxy->xy_axis = axis;

    CppSkipSpaces(af_cpp.get());
    CppReadString(af_cpp.get(), str, 255);
    gxy->xy_type = str[0];
    CppSkipSpaces(af_cpp.get());
    ch = CppGetc(af_cpp.get());
    if(ch == '"') {
        txt = CppReadQuotedString(af_cpp.get());
        gxy->xy_title = std::make_unique<A2MPAR>(af_pprs, "GraphHeader");
        if(txt) gxy->xy_title->add_line((char *)txt);
        else    gxy->xy_title->add_newline();     // "": no text read (as in the C version)
        SCR_free(txt);
    }
    else CppUngetc(af_cpp.get(), ch);

    while(1) {
        skip_brackets();
        CppReadString(af_cpp.get(), str, 255);
        if(str[0] == 0) break;
        xy[nxy] = SCR_NAN;  // not a number: missing value (the value was not set)
        if(U_is_in(str[0], "0123456789.-+")) {
            if(strncmp((char *)str, "-.-", 3) == 0) xy[nxy] = SCR_NAN;
            else xy[nxy] = atof((char *)str);
        }

        if(nxy == 0) {
            nxy = 1;
            continue;
        }

        gxy->xy_vals.push_back(xy[0]);
        gxy->xy_vals.push_back(xy[1]);
        nxy = 0;
    }

    CppGetc(af_cpp.get()); /* \n */
    return(0);
}

/*NH*/
int A2MFILE::read_align()
{
    U_ch    ch;

    CppSkipSpaces(af_cpp.get());
    ch = CppGetc(af_cpp.get());
    if(!U_is_in(ch,  "LMR")) {
        CppUngetc(af_cpp.get(), ch);    // the char read is kept (it was replaced by 'L')
        ch = 'L';
    }
    else CppGetc(af_cpp.get()); /* \n */
    return((int) ch);
}

/*NH*/
int A2MFILE::read_gr_ty(std::vector<A2MGXY>& gxys, int axis)
{
    A2MGXY  *gxy;
    U_ch    str[256], ch, *txt;
    int     nxy = 0;
    double  xy[2],
            align, period, skip;
    /*
    #ifndef WATCOM
        double  atof();
    #endif
    /* JMP 04-01-98 */

    gxy = &gxys.emplace_back();
    gxy->xy_axis = axis;

    CppSkipSpaces(af_cpp.get());
    CppReadString(af_cpp.get(), str, 255);
    gxy->xy_type = str[0];
    CppSkipSpaces(af_cpp.get());
    ch = CppGetc(af_cpp.get());
    if(ch == '"') {
        txt = CppReadQuotedString(af_cpp.get());
        gxy->xy_title = std::make_unique<A2MPAR>(af_pprs, "GraphHeader");
        if(txt) gxy->xy_title->add_line((char *)txt);
        else    gxy->xy_title->add_newline();     // "": no text read (as in the C version)
        SCR_free(txt);
    }
    else CppUngetc(af_cpp.get(), ch);

    CppSkipSpaces(af_cpp.get());
    CppReadString(af_cpp.get(), str, 255);
    A2mAnalysePeriod((char *)str, period, skip);

    /*
        CppSkipSpaces(af->af_cpp.get());
        ch = CppGetc(af->af_cpp.get());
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
        break;
    }

    while(1) {
        skip_brackets();
        CppReadString(af_cpp.get(), str, 255);
        if(str[0] == 0) break;

        xy[0] = period + align;
        xy[1] = SCR_NAN;    // not a number: missing value (the previous value was kept)
        if(U_is_in(str[0], "0123456789.-+")) {
            if(strncmp((char *)str, "-.-", 3) == 0) xy[1] = SCR_NAN;
            else xy[1] = atof((char *)str);
        }
        gxy->xy_vals.push_back(xy[0]);
        gxy->xy_vals.push_back(xy[1]);
        period += skip;
    }

    CppGetc(af_cpp.get()); /* \n */
    return(0);
}

/*NH JMP 20-02-98 */
int A2MFILE::read_gr_box(A2MGRF& ag)
{
    char    str[256];
    int     br, pct;

    ag.ag_box = (short)CppReadLong(af_cpp.get());
    CppSkipSpaces(af_cpp.get());
    CppReadWord(af_cpp.get(), (U_ch *)str, 255);
    ag.ag_fillcolor = U_pos(str[0], (U_ch *)"Bwrgbcmy");
    if(ag.ag_fillcolor < 0) {
        print_error("Undefined Color");
        ag.ag_fillcolor = 0;
    }

    pct = CppReadLong(af_cpp.get());
    if(pct >= 50)       br = 8;
    else if(pct >= 25)  br = 7;
    else if(pct >= 12)  br = 6;
    else if(pct >= 6)   br = 5;
    else if(pct >= 3)   br = 4;
    else if(pct >  0)   br = 3;
    else                br = 0;
    ag.ag_fillbrush = br;

    CppSkipToEol(af_cpp.get());
    return(0);
}


/*NH*/
int A2MFILE::skip_brackets()
{
    int     ch;

    while(1) {
        CppSkipSpaces(af_cpp.get());
        ch = CppGetc(af_cpp.get());
        if(U_is_in(ch, ",;()[]{}")) continue;
        CppUngetc(af_cpp.get(), ch);
        return(0);
    }
}

/*NH*/
/*NH*/
std::unique_ptr<A2MOBJ> A2MFILE::read_graph()

{
    auto    ao = std::make_unique<A2MOBJ>(A2M_GRF, af_pprs);
    A2MGRF  *ag = ao->get<A2MGRF>();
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
    ag->ag_size[0] = CppReadDbl(af_cpp.get());
    ag->ag_size[1] = CppReadDbl(af_cpp.get());
    if(ag->ag_size[0] == 0) ag->ag_size[0] = 10.0;
    if(ag->ag_size[1] == 0) ag->ag_size[1] = 10.0;
    CppSkipToEol(af_cpp.get());

    while(1) {
        ch = CppGetc(af_cpp.get());
        if(ch == EOF) goto fin;
        if(ch == '\r' || ch == '\n') continue;

        /* .gx ou .go ou .ge */
        if(ch == A2M_CMDCH) {
            CppReadWord(af_cpp.get(), str, 50);
            SCR_lower(str);
            if(read_cmd_no_obj((char *)str)) ; /* No action */
            else if(strcmp("gtitle", (char *)str) == 0)
                read_par_line(ag->ag_title);
            else if(strcmp("gfootnote", (char *)str) == 0)
                read_par_line(ag->ag_footnote);
            else if(strcmp("gheader", (char *)str) == 0)
                read_par_line(ag->ag_header);
            else if(strcmp("gfooter", (char *)str) == 0)
                read_par_line(ag->ag_footer);
            else if(strcmp("galign", (char *)str) == 0)
                A2M_GALIGN = read_align();
            else if(strcmp("gxlegend", (char *)str) == 0)
                read_par_line(ag->ag_legends[0]);
            else if(strcmp("gylegend", (char *)str) == 0)
                read_par_line(ag->ag_legends[1]);
            else if(strcmp("gzlegend", (char *)str) == 0)
                read_par_line(ag->ag_legends[2]);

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
                read_gr_grid(ag->ag_grid);

            else if(strcmp("gxgrids", (char *)str) == 0)
                read_gr_grids(ag->ag_grids[0]);
            else if(strcmp("gygrids", (char *)str) == 0)
                read_gr_grids(ag->ag_grids[1]);
            else if(strcmp("gzgrids", (char *)str) == 0)
                read_gr_grids(ag->ag_grids[2]);

            else if(strcmp("gxlabs", (char *)str) == 0)
                read_gr_labs(ag->ag_labs[0]);
            else if(strcmp("gylabs", (char *)str) == 0)
                read_gr_labs(ag->ag_labs[1]);
            else if(strcmp("gzlabs", (char *)str) == 0)
                read_gr_labs(ag->ag_labs[2]);

            else if(strcmp("gxy", (char *)str) == 0)
                read_gr_xy(ag->ag_gxy, 0);
            else if(strcmp("gxz", (char *)str) == 0)
                read_gr_xy(ag->ag_gxy, 1);

            else if(strcmp("gty", (char *)str) == 0)
                read_gr_ty(ag->ag_gxy, 0);
            else if(strcmp("gtz", (char *)str) == 0)
                read_gr_ty(ag->ag_gxy, 1);

            else if(strcmp("gbox", (char *)str) == 0)
                read_gr_box(*ag);

            else if(strcmp("ge", (char *)str) == 0) {
                CppSkipToEol(af_cpp.get());
                goto fin;
            }
            else {
                CppSkipToEol(af_cpp.get());
                print_error("Syntax error");
            }
        }
        else {
            CppSkipToEol(af_cpp.get());
            print_error("Syntax error");
        }
    }
fin:
    if(ag->ag_title) ag->ag_title->set_tag("GraphTitle");
    if(ag->ag_footnote) ag->ag_footnote->set_tag("GraphFootnote");
    if(ag->ag_header) ag->ag_header->set_tag("GraphHeader");
    if(ag->ag_footer) ag->ag_footer->set_tag("GraphFooter");
    for(i = 0 ; i < 3 ; i++) {
        if(ag->ag_legends[i]) ag->ag_legends[i]->set_tag("GraphLegend");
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
std::unique_ptr<A2MOBJ> A2MFILE::read_cmd()
{
    char    str[51];

    CppReadWord(af_cpp.get(), (U_ch *)str, 50);

    SCR_lower((U_ch *)str);
    if(read_cmd_no_obj(str)) return(nullptr);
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
        print_error("Unrecognized command");
        return(nullptr);
    }
}

/*NH*/
int A2MFILE::read_cmd_no_obj(const std::string& str)
{
    /* Lignes ..... ===> comment */ /* JMP 21-05-99 */
    if(str.empty()) {               /* JMP 21-05-99 */
        CppSkipToEol(af_cpp.get());   /* JMP 21-05-99 */
        return(1);                  /* JMP 21-05-99 */
    }

    if(str == "cmd")         {
        def_ch(A2M_CMDCH);
        CPP_DIRCH = A2M_CMDCH;
        return(1);
    }
    else if(str == "esc") {
        def_ch(A2M_ESCCH);
        return(1);
    }
    else if(str == "def") {
        def_ch(A2M_DEFCH);    /* JMP 08-05-97 */
        CPP_DEFCH = A2M_DEFCH;
        return(1);
    }
    else if(str == "sep") {
        def_ch(A2M_SEPCH);
        return(1);
    }
    else if(str == "ignore") {
        A2M_IGNORECHARS = read_var();
        return(1);
    }
    else if(str == "par") {
        A2M_CURTAG = def_par();
        return(1);
    }
    else if(str == "font") {
        A2M_CURCTAG = def_par();
        return(1);
    }
    else if(str == "par1") {
        A2M_CURTAG1 = def_par();
        return(1);
    }
    else if(str == "lf_on") {
        A2M_LFON = 1;
        return(1);
    }
    else if(str == "lf_off") {
        A2M_LFON = 0;
        return(1);
    }
    else if(str == "bl_on") {
        A2M_BLON = 1;
        return(1);
    }
    else if(str == "bl_off") {
        A2M_BLON = 0;
        return(1);
    }
    else if(str == "pghead") {
        A2M_PGHEAD = read_var();
        return(1);
    }
    else if(str == "pgfoot") {
        A2M_PGFOOT = read_var();
        return(1);
    }
    else if(str == "tshading") {
        read_tshading();
        return(1);
    }
    else if(str == "tbreak") {
        A2M_TBREAK = read_int();
        return(1);
    }
    else if(str == "tpage")  {
        A2M_TPAGE = read_int();
        return(1);
    }
    else if(str == "twidth") {
        A2mReadTblWidths(this);
        return(1);
    }
    else if(str == "gpage")  {
        A2M_GPAGE = read_int();
        return(1);
    }
    else if(str == "pardef")  {
        read_par_def();
        return(1);
    }
    else if(str == "topiclink")  {
        A2MTOP  dummy;              // options read but not kept
        read_topic_link(dummy);
        return(1);
    }
    else if(str == "topicslink") {
        read_topics_link();
        return(1);
    }
    else if(str == "bminidoc") {
        read_anchor(0);
        return(1);
    }
    else if(str == "imgpath") {
        A2M_IMGPATH = read_var();    /* JMP 24-09-10 */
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
        CppSkipSpaces(af_cpp.get());
        CppReadWord(af_cpp.get(), (U_ch *)str, 255);
        col = U_pos(str[0], (U_ch *)"Bwrgbcmy");
        if(col < 0) {
            print_error("Undefined Color");
            col = 0;
        }

        pct = CppReadLong(af_cpp.get());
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

    CppSkipToEol(af_cpp.get());
    return(0);
}

/*NH*/
/*NH*/
std::unique_ptr<A2MOBJ> A2MFILE::read_obj()
{
    int     ch;
    std::unique_ptr<A2MOBJ> ao;

    while(1) {
        ch = CppGetc(af_cpp.get());
        if(ch == EOF) return(nullptr);
        if(ch == A2M_CMDCH) {
            ao = read_cmd();
            if(ao) return(ao);
        }
        else if(ch != '\n') {
            CppUngetc(af_cpp.get(), ch);
            ao = read_par();
            if(ao) return(ao);
        }
    }
}

/// Is ch (not 0) in the string set ?
static bool a2m_is_in(int ch, const char *set)
{
    return ch != 0 && strchr(set, ch) != nullptr;
}

/// Position of ch in txt or -1 if not found
static int a2m_pos(int ch, const U_ch *txt)
{
    if(ch == 0) return(-1);     // as U_pos(): strchr() would find the terminating NUL
    const char *p = strchr((const char *)txt, ch);
    return p ? (int)(p - (const char *)txt) : -1;
}

/**
 *  @brief Adds the line `txt` (with A2M attributes) to the paragraph. Expands the topics (A2mHHTopic()),
 *         uses the current A2M_ESCCH and A2M_IMGPATH.
 */
void A2MPAR::add_line(const std::string& txt)
{
    ap_strs.add_line(A2mHHTopic(txt), A2M_ESCCH, A2M_IMGPATH);  /* JMP 18-05-99 */
}

/**
 *  @brief Adds a hard return to the paragraph.
 */
void A2MPAR::add_newline()
{
    ap_strs.add_newline();
}

/**
 *  @brief Removes the trailing A2M_SEP substring, if any, and returns the attributes of the last
 *         substring (prototype of the next substrings).
 */
A2MSTR A2MSTRLIST::last_proto()
{
    A2MSTR  as_proto;

    if(!strs.empty()) {
        as_proto = strs.back();
        if(as_proto.as_type == A2M_SEP) strs.pop_back();
    }
    return(as_proto);
}

/**
 *  @brief Appends a hard return to the list.
 */
void A2MSTRLIST::add_newline()
{
    A2MSTR  as_proto = last_proto();

    add(A2M_NEWLINE, as_proto);
}

/**
 *  @brief Appends the substrings of the A2M line `line` to the list.
 *
 *  @param [in] line    A2M text, with attributes introduced by the escape char `escch`
 *  @param [in] escch   escape character (A2M_ESCCH)
 *  @param [in] imgpath path prepended to the image filenames (A2M_IMGPATH), may be empty
 */
void A2MSTRLIST::add_line(const std::string& line, int escch, const std::string& imgpath)
{
    A2MSTR  as_proto = last_proto();
    const U_ch *txt = (const U_ch *)line.c_str();

    has_lines = true;
    int     i, pos, len, chattr = 0, ch;
    std::string filename;

    while(1) {
        pos = a2m_pos(escch, txt);
        if(pos < 0) pos = (int)strlen((char *)txt);
        if(pos > 0) {
            add(0, as_proto).as_txt.assign((const char *)txt, pos);
            chattr = 0;
        }

        if(txt[pos] == 0) {
            if(chattr) {
                add(A2M_SEP, as_proto);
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
            if(txt[pos + 2] == 0) break;    // no color letter at the end of the line
            pos++;
            i = a2m_pos(txt[pos + 1], (U_ch *)"Bwrgbcmy");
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
            //if(!a2m_is_in(ch, "<'\"")) break;    /* JMP 03-09-99 *
            if(!a2m_is_in(ch, "<'\"|")) break;     /* JMP 18-05-11 */
            if(ch == '<') ch = '>';
            len = a2m_pos(ch, txt + pos + 3);
            if(len < 0) break;
            filename.assign((const char *)txt + pos + 3, len);

            // Add image path à filename si défini                  /* JMP 24-09-10 */
            if(!imgpath.empty()) {                                  /* JMP 24-09-10 */
                std::string path = imgpath;
                if(path.back() != '\\') path += '\\';
                filename = path + filename;
            }                                                       /* JMP 24-09-10 */

            add(0, as_proto);

            switch(ch) {
            case '"' :
                if(txt[pos + 1] == 'a')
                    strs.back().as_type = A2M_IMAGEF;  /* JMP 14-12-97 */
                else
                    strs.back().as_type = A2M_IMAGEFR; /* JMP 14-12-97 */
                break;
            case '\'' :
                if(txt[pos + 1] == 'a')
                    strs.back().as_type = A2M_IMAGE;   /* JMP 14-12-97 */
                else
                    strs.back().as_type = A2M_IMAGER;  /* JMP 14-12-97 */
                break;
            case '|' :                                 /* JMP 18-05-11 */
            case '>' :
                strs.back().as_type = A2M_ANCHOR;      /* JMP 03-09-99 */
                break;
            }

#ifdef DOS
            std::replace(filename.begin(), filename.end(), '/', '\\');
#else
            std::replace(filename.begin(), filename.end(), '\\', '/');
#endif

            strs.back().as_txt = filename;
            pos += len + 2;
            break;

        case 'f' :
        case 'F' :
            ch = txt[pos + 2];                  /* JMP 03-09-99 */
            if(!a2m_is_in(ch, "<'\"")) break;     /* JMP 03-09-99 */
            if(ch == '<') ch = '>';
            len = a2m_pos(ch, txt + pos + 3);
            if(len < 0) break;
            add(A2M_FNOTE, as_proto).as_txt.assign((const char *)txt + pos + 3, len); /* JMP 03-09-99 */
            pos += len + 2;
            break;

        case 'h' :
            if(txt[pos + 2] != '<') break;
            len = a2m_pos('>', txt + pos + 3);
            if(len < 0) break;
            add(A2M_TOPIC, as_proto).as_txt.assign((const char *)txt + pos + 3, len);
            pos += len + 2;
            break;

        case 'H' :
            add(A2M_ETOPIC, as_proto);
            break;

        case 'l' :                                     /* JMP 29-04-99 */
            if(!a2m_is_in(txt[pos + 2], "'\"")) break;
            len = a2m_pos(txt[pos + 2], txt + pos + 3);
            if(len < 0) break;
            add(A2M_BHREF, as_proto).as_txt.assign((const char *)txt + pos + 3, len);
            pos += len + 2;
            break;

        case 'L' : /* JMP 29-04-99 */
            add(A2M_EHREF, as_proto);
            break;

        case 'p' :
            add(A2M_NEWLINE, as_proto);
            break;

        case 't' :
            add(A2M_TAB, as_proto);
            break;

        case 0   :
            pos--;
            break;

        default  :
            if(txt[pos + 1] == escch) {
                add(0, as_proto).as_txt.assign(1, (char)escch);
                break;
            }
            pos--;
            break;
        }

        txt += pos + 2;
    }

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

std::string A2MFILE::error_msg() const
{
    CPPFILE *cpp = af_cpp.get();
    // filename is null when the a2m text is read from memory (A2MFILE::mem_*(), W_*() functions)
    std::string filename = cpp->filename ? (char *)cpp->filename : "";

    return filename + "[" + std::to_string(cpp->cline + 1) + ";"
           + std::to_string(cpp->ccol + 1) + "]";  /* JMP 11-09-99 */
}

/*NH*/
/***************** Catalogue de paragraphes *********************/

/*NH*/
int A2MPPRCAT::find(const std::string& partag) const
{
    int     i;

    for(i = 0 ; i < (int)pprs.size() ; i++)
        if(partag.substr(0, 31) == pprs[i].pp_tag)
            return(i);

    return(-1);
}

/*NH*/
/*NH*/
A2MPPR& A2MPPRCAT::create(const std::string& partag)
{
    int     i = find(partag);

    if(i >= 0) return(pprs[i]);

    A2MPPR  pp;
    pp.pp_tag = partag.substr(0, 31);
    pp.pp_spaceb = 4;
    pp.pp_spacea = 2;
    pp.pp_fnt.af_family = 'A';
    pp.pp_fnt.af_size = 10;
    pprs.push_back(pp);
    return(pprs.back());
}

/*NH*/
int A2MFILE::read_par_string(std::string& str)
{
    int     ch;
    U_ch    buf[65];

    str.clear();
    CppSkipSpaces(af_cpp.get());
    ch = CppGetc(af_cpp.get());
    if(ch != '=') {
        CppUngetc(af_cpp.get(), ch);
        print_error("Syntax error");
        return(-1);
    }
    CppSkipSpaces(af_cpp.get());
    CppReadWord(af_cpp.get(), buf, 64);
    str = (char *)buf;
    return(0);
}

/*NH*/
int A2MFILE::read_par_val()
{
    std::string str;

    if(read_par_string(str) < 0) return(0);
    return(atoi(str.c_str()));
}

/*NH*/
int A2MFILE::read_par_chars(const std::string& chars, int upper)
{
    std::string str;

    if(read_par_string(str) < 0 || str.empty()) return(0);
    if(upper) SCR_upper((U_ch *)str.data());
    size_t pos = chars.find(str[0]);
    if(pos == std::string::npos) return(0);
    return((int)pos);
}

/*NH*/
int A2MFILE::read_par_char()
{
    std::string str;

    if(read_par_string(str) < 0) return(0);
    return(SCR_upper_char(str[0]));
}


/*NH*/
int A2MFILE::read_par_alias(A2MPPR& pp)
{
    std::string str;
    int     pos;

    if(read_par_string(str) < 0) return(0);
    pos = af_pprs->find(str);
    if(pos < 0) return(0);
    std::string partag = pp.pp_tag;
    pp = (*af_pprs)[pos];
    pp.pp_tag = partag;
    return(0);
}

/*NH*/
int A2MFILE::read_par_def()
{
    char    buf[65];
    int     ch;

    CppSkipSpaces(af_cpp.get());
    CppReadWord(af_cpp.get(), (U_ch *)buf, 64);
    if(buf[0] == 0) return(0);
    A2MPPR& pp = af_pprs->create(buf);

    while(1) {
        CppSkipSpaces(af_cpp.get());
        ch = CppGetc(af_cpp.get());
        if(ch == '\n' || ch == EOF) return(0);
        CppUngetc(af_cpp.get(), ch);
        CppReadWord(af_cpp.get(), (U_ch *)buf, 64);
        SCR_lower((U_ch *)buf);
        if(strcmp(buf, "lmargin") == 0)      pp.pp_lmarg  =  read_par_val();
        else if(strcmp(buf, "spacea") == 0)  pp.pp_spacea =  read_par_val();
        else if(strcmp(buf, "spaceb") == 0)  pp.pp_spaceb =  read_par_val();
        else if(strcmp(buf, "number") == 0)  pp.pp_number =  read_par_val();
        else if(strcmp(buf, "html") == 0)    pp.pp_html   =  read_par_val();
        else if(strcmp(buf, "justify") == 0) pp.pp_just   =  read_par_chars("LCRDJ", 1);
        else if(strcmp(buf, "keepwn") == 0)  pp.pp_keepwn =  read_par_chars("NY", 1);
        else if(strcmp(buf, "newpage") == 0) pp.pp_newpage=  read_par_chars("NY", 1);
        else if(strcmp(buf, "bullet") == 0)  pp.pp_bullet =  read_par_chars("NY", 1);
        else if(strcmp(buf, "color") == 0)   pp.pp_fnt.af_color = read_par_chars("Bwrgbcmy", 0);
        else if(strcmp(buf, "family") == 0)  pp.pp_fnt.af_family =  read_par_char();
        else if(strcmp(buf, "size") == 0)    pp.pp_fnt.af_size =  read_par_val();
        else if(strcmp(buf, "italic") == 0)  pp.pp_fnt.af_italic =  read_par_chars("NY", 1);
        else if(strcmp(buf, "bold") == 0)    pp.pp_fnt.af_bold =  read_par_chars("NY", 1);
        else if(strcmp(buf, "nowrap") == 0)  pp.pp_nowrap =  read_par_chars("NY", 1); /* JMP 24-01-2004 */
        else if(strcmp(buf, "underline") == 0)pp.pp_fnt.af_underline =  read_par_chars("NY", 1);
        else if(strcmp(buf, "copy") == 0)    read_par_alias(pp);
        else {
            print_error("Syntax error");
            CppSkipToEol(af_cpp.get());
            return(0);
        }
    }
}



/*NH*/
int A2mReadA2mIni(const std::string& filename)
{
    U_ch    buf[256];

    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"A2M", (U_ch *)"ESC", buf, 255) == 0)
        if(buf[0]) A2M_ESCCH = buf[0];
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"A2M", (U_ch *)"CMD", buf, 255) == 0)
        if(buf[0]) A2M_CMDCH = buf[0];
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"A2M", (U_ch *)"DEFCH", buf, 255) == 0)
        if(buf[0]) A2M_DEFCH = buf[0];
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"A2M", (U_ch *)"SEP", buf, 255) == 0)
        if(buf[0]) A2M_SEPCH = buf[0];
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"A2M", (U_ch *)"PAR", buf, 40) == 0)
        A2M_CURTAG = (char *)buf;

    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"A2M", (U_ch *)"LF_ON",       &A2M_LFON);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"A2M", (U_ch *)"BL_ON",       &A2M_BLON);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"A2M", (U_ch *)"TBREAK",      &A2M_TBREAK);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"A2M", (U_ch *)"TPAGE",       &A2M_TPAGE);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"A2M", (U_ch *)"GPAGE",       &A2M_GPAGE);
    return(0);
}


char    A2M_PER_CH[] = "YSQMWD";
int     A2M_PER_NB[] = {1, 2, 4, 12, 52, 365};

/*NH*/
int A2mAnalysePeriod(const std::string& str, double& period, double& skip)
{
    size_t  i, j;
    int     nb_per, year, sub;

    period = skip = 0.0;
    for(i = 0; i < 4; i++)
        if(!SCR_is_num(str[i])) break;      // str[str.size()] == 0
    if(i == 0) return(0);

    nb_per = U_pos(toupper((unsigned char)str[i]), (U_ch *)A2M_PER_CH);
    if(nb_per < 0) return(0);
    year = atoi(str.substr(0, i).c_str());

    i++;
    j = i;
    while(SCR_is_num(str[i])) i++;
    sub = atoi(str.substr(j, i - j).c_str());
    if(A2M_PER_NB[nb_per] < sub) return(0);

    skip = 1.0/A2M_PER_NB[nb_per];
    period = (double) year + skip * (sub - 1);
    return(0);
}

/*NH*/
/*------------- READ TOPICS --------------------*/


/*NH*/
int A2mAdd1Topic(A2MOBJ& ao)
{
    std::unique_ptr<A2MTOP> *atp = std::get_if<std::unique_ptr<A2MTOP>>(&ao.ao_ptr);

    if(atp) A2M_TOPICS.push_back(std::move(*atp));     // A2M_TOPICS takes the ownership of the topic
    ao.ao_ptr = std::monostate();
    return(0);
}



/*NH*/
int A2MFILE::read_all_topics()
{
    int     ch;
    char    str[51];

    while(1) {
        ch = CppGetc(af_cpp.get());
        if(ch == EOF) break;
        else if(ch == '\n') continue;
        else if(ch == A2M_CMDCH) {
            CppReadWord(af_cpp.get(), (U_ch *)str, 50);
            SCR_lower((U_ch *)str);
            if(strcmp(str, "cmd") == 0) {
                def_ch(A2M_CMDCH);
                CPP_DIRCH = A2M_CMDCH;
            }
            else if(strcmp(str, "def") == 0) {
                def_ch(A2M_DEFCH);
                CPP_DEFCH = A2M_DEFCH;
            }
            else if(strcmp(str, "topiclink") == 0) {
                if(!A2M_TOPICS.empty())
                    read_topic_link(*A2M_TOPICS.back());
                else {
                    A2MTOP  dummy;      // options read but not kept
                    read_topic_link(dummy);
                }
            }
            else if(strcmp(str, "topicslink") == 0) {
                read_topics_link();
            }
            else if(strcmp(str, "topic") == 0) {
                A2mAdd1Topic(*read_topic());
            }
            else if(strcmp(str, "topicalias") == 0) {
                A2mAdd1Topic(*read_topic_alias());
            }
            else if(strcmp(str, "bminidoc") == 0) {
                read_anchor(1);
            }
            else
                CppSkipToEol(af_cpp.get());
        }
        else
            CppSkipToEol(af_cpp.get());
    }

    return(0);
}

/*NH*/
int A2mReadTopics(const std::string& a2mfile)
{
    int     oldcmdch = A2M_CMDCH;
    int     olddefch = A2M_DEFCH;
    int     tcase    = A2M_TOPS_CASE;
    int     tauto    = A2M_TOPS_AUTO;
    int     ttitle   = A2M_TOPS_TITLE;
    int     tpartial = A2M_TOPS_PARTIAL;

    std::optional<std::string> pghead = A2M_PGHEAD;   // not kept by the destruction of af
    std::optional<std::string> pgfoot = A2M_PGFOOT;

    auto af = std::make_unique<A2MFILE>(a2mfile, 0);
    if(!af->is_open()) return(-1);

    A2mFreeTopics();
    af->read_all_topics();
        // longest keywords first
        std::stable_sort(A2M_TOPICS.begin(), A2M_TOPICS.end(),
            [](const std::unique_ptr<A2MTOP>& t1, const std::unique_ptr<A2MTOP>& t2) { return t1->atp_lg > t2->atp_lg; });

    af.reset();
    A2M_PGHEAD = pghead;
    A2M_PGFOOT = pgfoot;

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
    A2M_TOPICS.clear();
    A2mFreeAnchors();
    return(0);
}

/*NH*/
/**
 *  @brief Returns `txt` in uppercase (SCR_upper()).
 */
static std::string A2mUpper(const std::string& txt)
{
    std::string txtu = txt;

    SCR_upper((U_ch *)txtu.data());
    return(txtu);
}

/*NH*/
std::string A2mHHTopic(const std::string& line)
{
    A2MTOP  *atp;
    int     i;
    std::string txt, txtu, rtxt;

    if(line.size() > 2000 || A2M_HTML_AUTOLINK == 0) /* JMP 20-10-01 */
        return(line);
    txt = line;
    txtu = A2mUpper(txt);
    for(i = 0 ; i < (int)A2M_TOPICS.size() ; i++) {
        atp = A2M_TOPICS[i].get();
        if(atp->atp_nb == A2M_CURTOPIC) continue;
        if(atp->atp_linkauto == 0) continue;

//        if(A2mHHKeepKw(A2M_TOPICS[i]) == 0) continue;
        if(A2mHHReplace1(rtxt, txt, txtu, *atp)) {
            txt = rtxt;
            txtu = A2mUpper(txt);
        }
    }
    return(txt);
}


/*NH*/
int A2mHHKeepKw(const U_ch * keyw)
{
    int     i;

    if(keyw[0] == 0) return(0);
    for(i = 0 ; keyw[i] ; i++)
        if(keyw[i] != '_' && !SCR_is_anum(keyw[i])) return(0);
    return(1);
}

// x is a char of a std::string: unsigned for the accented letters (CP850 > 127), as U_ch in the C version
#define lettre(x)   (SCR_is_anum((unsigned char)(x)) || (x) == '_')
/*NH*/
int A2mHHCalcPosH(const std::string& txt, int pos, int * posH)
{
    int     i;

    if(pos == 0) return(-1);
    for(i = pos - 1 ; i >= 0 ; i--) {
        if((unsigned char)txt[i] != A2M_ESCCH) continue;
        if(U_is_in(txt[i + 1], "LH")) return(-1);
        if(!U_is_in(txt[i + 1], "hl")) continue;
        for(i = i + 2 ; i < (int)txt.size() ; i++) {
            if((unsigned char)txt[i] != A2M_ESCCH || !U_is_in(txt[i + 1], "LH")) continue;
            *posH = i + 2;
            return(0);
        }
    }
    return(-1);
}

/*NH*/
int A2mHHCalcPosA(const std::string& txt, int shift, int pos, int * posH)
{
    int     i;

    if(shift + pos == 0) return(-1);
    for(i = shift + pos - 1 ; i >= shift ; i--) {
        if((unsigned char)txt[i] != A2M_ESCCH) continue;
        if(!U_is_in(txt[i + 1], "aA")) continue;
        for(i = i + 3 ; i < (int)txt.size() ; i++) {
            if(!U_is_in(txt[i], "'\"")) continue;
            *posH = i + 1;
            return(0);
        }
    }
    return(-1);
}
/*NH*/
int A2mHHReplace1(std::string& res, const std::string& txt, const std::string& txtu, A2MTOP& atp)
{
    const std::string& line = (atp.atp_linkcase == 0) ? txtu : txt;
    const std::string& keyw = (atp.atp_linkcase == 0) ? atp.atp_keywsu : atp.atp_keyws;
    int     pos, shift = 0, posH, rc = 0;
    int     lgkw = (int)keyw.size();
    std::string esch = {(char)A2M_ESCCH, 'h'};
    std::string escH = {(char)A2M_ESCCH, 'H'};

    res.clear();
    if(keyw.empty()) {      // topic without keywords: no link (find("") would match everywhere)
        res = txt;
        return(0);
    }
    while(1) {
        size_t found = line.find(keyw, shift);
        if(found == std::string::npos) {
            res.append(txt, shift);
            return(rc);
        }
        pos = (int)found - shift;

        /* Check partiel */
        if(atp.atp_linkpart == 0) {
            if(((shift + pos > 0 && lettre(txt[shift + pos - 1])) &&
                    !(shift + pos > 1 && (unsigned char)txt[shift + pos - 2] == A2M_ESCCH)) ||
                    (lettre(txt[shift + pos + lgkw]))) {
                res.append(txt, shift, pos + lgkw);
                shift += pos + lgkw;
                rc = 1;
                continue;
            }
        }

        if(A2mHHCalcPosH(txt, shift + pos, &posH) == 0) {
            res.append(txt, shift, posH - shift);
            shift = posH;
            rc = 1;
            continue;
        }

        if(A2mHHCalcPosA(txt, shift, pos, &posH) == 0) {
            res.append(txt, shift, posH - shift);
            shift = posH;
            rc = 1;
            continue;
        }

        res.append(txt, shift, pos);
        res += esch;
        res += "<" + std::to_string(atp.atp_nb) + ">";
        res.append(txt, shift + pos, lgkw);
        res += escH;
        shift += pos + lgkw;
        rc = 1;
    }
}


/****************** ANCHORS *****************************/

int A2M_IN_ANCHOR = 0;

/*NH*/
int A2MFILE::read_anchor(int save)
{
    int         aa_i = -1;  // index of the new anchor in A2M_ANCHORS (read_obj() may add other anchors)
    int         ch, nl = 0;
    U_ch        str[128];
    std::unique_ptr<A2MOBJ> ao;
    bool        eof;

    if(save) {
        A2M_ANCHORS.emplace_back();
        aa_i = (int)A2M_ANCHORS.size() - 1;
    }

    CppSkipSpaces(af_cpp.get());
    CppReadWord(af_cpp.get(), str, 19);
    if(save) A2M_ANCHORS[aa_i].aa_name = (char *)str;
    CppSkipToEol(af_cpp.get());
    A2M_IN_ANCHOR++;
    while(1) {
        ao = read_obj();
        eof = (ao == 0);
        if(save && ao) A2M_ANCHORS[aa_i].aa_aos.push_back(std::move(*ao));

        while(1) {
            ch = CppGetc(af_cpp.get());
            if(!SCR_is_space(ch)) break; /* JMP 29-03-00 */
        }
        if(ch == EOF) break;
        if(ch == A2M_CMDCH) {
            CppReadWord(af_cpp.get(), str, 120);
            if(strcmp((char *)str, "eminidoc") != 0) {
                CppRecord(af_cpp.get(), str);
                CppUngetc(af_cpp.get(), A2M_CMDCH);
            }
            else {
                CppSkipToEol(af_cpp.get());
                break;
            }
        }

        if(eof) break;
    }
    A2M_IN_ANCHOR--;
    return(0);
}

/*NH*/
int A2mFreeAnchors()
{
    A2M_ANCHORS.clear();
    return(0);
}

/*NH*/
int A2mFindAnchor(const std::string& ref)
{
    int     i;

    for(i = 0 ; i < (int)A2M_ANCHORS.size() ; i++)
        if(A2M_ANCHORS[i].aa_name == ref) return(i);

    return(-1);
}



/*NH*/
int A2mFreeFNotes()
{
    A2M_FNOTES.clear();
    return(0);
}

/*NH*/
int A2mAddFNote(const std::string& ref)
{
    A2M_FNOTES.push_back(ref);
    return(0);
}




