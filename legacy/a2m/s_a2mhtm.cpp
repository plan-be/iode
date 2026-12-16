/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"
#include "scr4/ini/s_ini.h"

extern "C" int SCR_dumpf_file(FILE *fd, char *filename);

/********************* Parameters *************************/

/* Public */
int     A2M_HTML_IS_GIF = 1;
/* = "TEXT=\"#000000\" BGCOLOR=\"#FFFFC0\" LINK=\"#0000FF\" ALINK=\"#FF00FF\" VLINK=\"#800080\"";
*/



/**
 *  @brief HTML output (ask: HTML Help files).
 */
struct A2MHTML : A2MOUTPUT
{
    FILE    *ah_fd = nullptr;       /* Output file (help mode: file of the current topic) */
    FILE    *ah_fdhhc = nullptr;    /* Help mode: contents, index and table of contents */
    FILE    *ah_fdhhk = nullptr;
    FILE    *ah_fdtoc = nullptr;
    int     ah_help = 0;            /* 1 = generates the HTML Help files */
    A2MFNT  ah_curfont = {};        /* Tags opened in the current paragraph */
    int     ah_greek = 0;           /* 1 = greek letters */
    int     ah_level = 0;           /* Number of <UL> opened */
    int     ah_ref = 0;             /* Number of the last title (<A NAME="REF...">) */
    int     ah_gif = 0;             /* Number of the next graph */
    // pending entry of the table of contents
    int     ah_toclevel = -1;
    int     ah_tocplevel = -1;      /* Level of the previous entry */
    int     ah_tocnb = -1;          /* Topic number */
    std::string ah_toctxt;

    ~A2MHTML()
    {
        for(FILE* fd : {ah_fd, ah_fdhhc, ah_fdhhk, ah_fdtoc})
            if(fd) fclose(fd);
    }

    int end() override;
    bool uses_topics() const override { return true; }

protected:
    int init(int ask) override;
    void print_content(A2MOBJ& ao) override;
    void print_par(A2MPAR& ap) override { write_par(ap, 0, 0); }
    void print_tbl(A2MTBL& at) override;
    void print_grf(A2MGRF& ag) override;
    void print_topic(A2MTOP& atp) override { write_topic(atp, 0); }
    void print_topic_alias(A2MTOP& atp) override { write_topic(atp, 1); }  /* JMP 09-09-99 */

private:
    int init_error();
    void write_head(FILE * fd, const std::string& base);
    void write_hhp();
    void write_topic_cnt(A2MTOP& atp);
    void write_pending_topic_cnt(int clevel);
    void write_topic_key(A2MTOP& atp);
    void write_topic(A2MTOP& atp, int alias);
    void write_par(A2MPAR& ap, int tbl, int tcol);
    void find_tag(A2MPPR& pp, std::string& tag);
    void write_str(A2MPAR& ap, int n, A2MFNT& fntt, int tbl);
    void reset_font();
    void write_attr(A2MPAR& ap, int n, A2MFNT& fntt);
    void write_char(FILE * fd, int ch);
    void write_txt(FILE * fd, const std::string& txt);
    void write_image(const std::string& filename);
    void write_fnote(const std::string& ref);
    void write_fnotes();
    void print_anchor(const std::string& ref);
};

/*NH*/
std::unique_ptr<A2MOUTPUT> A2mNewHtmlOutput()
{
    return std::make_unique<A2MHTML>();
}



/* ================================================================
Interpréte le contenu d'un fichier a2m et génére un fichier .htm.

&EN a2mfile = nom du fichier a2m à interpréter
&EN outfile = nom du fichier htm à générer
&EN wh = 0 pour un fichier HTML simple, 1 pour un fichier pour
    Html Help

&RT La fonction retourne 0 si le processus s'est bien déroulé, -1 sinon.

La syntaxe des fichiers a2m est décrite dans un chapitre spécifique.

&TI Fichier a2m.ini
---------------
Le fichier a2m.ini (ou un autre) contient des paramétres pour
l'impression et la lecture du fichier a2m. Pour que ces paramétres
soient pris en compte par le programme A2mToHtml(), il faut appeler la
fonction A2mHtmlReadIni(filename) avant de lancer la fonction
d'interprétation et d'impression.

&CO
    #include <s_a2m.h>

    A2mHtmlReadIni("myfile.ini");
    A2mToHtml("myfile", "test.htm", 0);
&TX

&TI Variables globales
------------------
Les variables globales décrites dans le fichier .ini peuvent également
étre modifiées dans le programme.

&IT Variables influenéant la lecture du fichier
------------------------------------------
Ces variables sont définies dans la secion [A2M] du fichier ini.

&EN int A2M_ESCCH = caractére d'escape (enrichissements et caractéres
    spéciaux) : '\'par défaut
&EN int A2M_CMDCH = caractére de commande ('.' par défaut)
    spéciaux)
&EN int A2M_DEFCH = caractére préfixant les macros ('&' par défaut)
&EN int A2M_SEPCH = caractére de séparation des cellules ('&' par défaut)
&EN int A2M_LFON = conserve les linefeed (1) ou non (0)
&EN int A2M_BLON = conserve les blancs (1) ou non (0)
&EN std::string A2M_CURTAG = paragraphe par défaut ("par_0")

&IT Variables influenéant le fichier généré
---------------------------------------
Ces variables sont définies dans la section [HTML] du fichier .ini.

&EN int A2M_FONTSIZE = taille par défaut des caractéres dans les
    paragraphes (10 pts par défaut)
&EN int A2M_FONTINCR = incrément de taille de caractéres (2 par défaut)
&EN int A2M_TFONTSIZE = taille par défaut des caractéres dans les
    tableaux (8 pts par défaut)
&EN int A2M_FONTFAMILY = police de caractére par défaut ('H', 'T' ou 'C')
&EN int A2M_TSHADING_COL[2] = couleurs de la brosse de hachurage des
    titres([0]) et corps([1]) des tableaux
&EN2 0 = noir
&EN2 1 = blanc
&EN2 2 = rouge
&EN2 3 = vert
&EN2 4 = bleu
&EN2 5 = cyan
&EN2 6 = magenta
&EN2 7 = jaune

&EN int A2M_TSHADING_BRUSH[2] = brosse de hachurage des titres([0]) et
    corps([1]) des tableaux
&EN2 7 = 50%
&EN2 6 = 25%
&EN2 5 = 12%
&EN2 4 = 6%
&EN2 3 = 3%
&EN2 0-2 = 0%

&EN int A2M_HTML_TCOLOR = 1 (dft) pour impression en couleur des
    tableaux, 0 en B/W
&EN int A2M_HTML_TBORDER = épaisseur des cadres des tableaux (1 par dft)
&EN std::string A2M_HTML_TITLE = titre du fichier html
&EN std::optional<std::string> A2M_HTML_BODY = contenu du tag <BODY> du fichier HTML
&EN int A2M_HTML_LTGT = 0 si les caractéres < et > doivent apparaétre
    comme tel en HTML (&lt;) et non interprétés comme tag (on mettra 0
    dans ce cas).
&EN int A2M_HTML_TTITLE = 1 pour inclure le titre des tableaux dans le tableau
&EN int A2M_HTML_AUTOLINK = 0 pour supprimer la création automatique de liens
    par l'analyse des sujets d'aide (accélére le traitement)

&RT
&EN 0 en cas de succés
&EN -1 si le fichier ne peut étre ouvert
&EN -2 si les fichiers output n'ont pu étre créés


&SA A2mHtmlReadIni(), A2mToRtf(), A2mToMif(), A2mToMif(), A2mPrintError()
==================================================================== */

int A2mToHtml(const std::string& a2mfile, const std::string& outfile, int wh)
{
    return(A2mToHtmlStrip(a2mfile, outfile, A2M_HTML_STRIP, wh));
}

/*
    Fonction identique à A2mToHtml() mais sans inclure de sections
    HEAD et BODY dans le fichier résultat.
*/

int A2mToHtmlStrip(const std::string& a2mfile, const std::string& outfile, int strp, int wh)
{
    A2MHTML out;
    int     rc, ostrp = A2M_HTML_STRIP;

    A2M_HTML_STRIP = strp;
    rc = A2mConvert(a2mfile, out, outfile, wh);
    A2M_HTML_STRIP = ostrp;
    return(rc);
}
/*NH*/
// base: target of the links (<base target=...>), none if empty
void A2MHTML::write_head(FILE * fd, const std::string& base)
{
    //int     i;
    extern  int A2M_SWF_NOGIF;
    extern U_ch    SWF_JSPATH[256],
           SWF_JSEXPORTPATH[256];
    extern int     SWF_EXPORTENABLED;


    fprintf(fd, "<HTML>\n<HEAD>\n");
    fprintf(fd, "<TITLE>");
    fprintf(fd, "%s", ah_toctxt.c_str());
//   else if(A2M_HTML_TITLE) fprintf(fd, "%s", A2M_HTML_TITLE);
//       for(i = 0 ; A2M_HTML_TITLE[i] ; i++)
//       write_char(fd, A2M_HTML_TITLE[i]);
    fprintf(fd, "\n</TITLE>\n");

    if(!A2M_HTML_STYLE.empty()) {
        // fprintf(fd, "<STYLE>\n<!--\n"); /* JMP 21-10-01 */
        fprintf(fd, "<!STARTSTYLE>\n");  /* JMP 14-03-11 */
        SCR_dumpf_file(fd, (char *)A2M_HTML_STYLE.c_str());
        fprintf(fd, "<!ENDSTYLE>\n");  /* JMP 14-03-11 */
        // fprintf(fd, "\n-->\n</STYLE>\n"); /* JMP 21-10-01 */
    }

    if(!A2M_HTML_RELSTYLE.empty()) { /* JMP 29-01-2004 */
        fprintf(fd, "<!STARTSTYLE>\n");  /* JMP 14-03-11 */
        fprintf(fd, "<link rel=\"stylesheet\" type=\"text/css\" href=\"%s\">\n", A2M_HTML_RELSTYLE.c_str()); /* JMP 29-01-2004 */
        fprintf(fd, "<!ENDSTYLE>\n");  /* JMP 14-03-11 */
    }
    if(!base.empty()) /* JMP 01-02-2004 */
        fprintf(fd, "<base target=\"%s\">\n", base.c_str());

    if(A2M_SWF_NOGIF) {
        A2mSWFIni();
        fprintf(fd, "<script language=\"JavaScript\" src=\"%s\"></script>", SWF_JSPATH);
        if(SWF_JSEXPORTPATH[0] != 0) {
            fprintf(fd, "<script language=\"JavaScript\" src=\"%s\"></script>", SWF_JSEXPORTPATH);
            SWF_EXPORTENABLED = 1;
        }
        else SWF_EXPORTENABLED = 0;
    }

    fprintf(fd, "\n<META NAME=\"GENERATOR\" CONTENT=\"SCR4_A2H\">\n");
    fprintf(fd, "</HEAD>\n");
    if(A2M_HTML_BODY)
        fprintf(fd, "<BODY %s>\n", A2M_HTML_BODY->c_str());
    else {
        if(A2M_HTML_STYLE.empty() && A2M_HTML_RELSTYLE.empty())
            fprintf(fd, "<BODY TEXT=\"#000000\" BGCOLOR=\"#FFFFC0\" LINK=\"#0000FF\" ALINK=\"#FF00FF\" VLINK=\"#800080\">\n"); /* JMP 27-04-99 */
        else
            fprintf(fd, "<BODY>\n");
    }

    fprintf(fd, "<!STARTHEADER>\n");
    fprintf(fd, "<!ENDHEADER>\n");
}

/*NH*/
static void A2mHtmlPost(FILE* fd)
{
//    write_fnotes();
//    A2mFreeFNotes();
    fprintf(fd, "<!STARTFOOTER>\n");
    fprintf(fd, "<!ENDFOOTER>\n");
    fprintf(fd, "</BODY>\n");
    fprintf(fd, "</HTML>\n");
}

/*NH*/
// closes the files opened by init() when one of them cannot be created, resets their
// pointers and restores the title converted by init(). Returns -2.
int A2MHTML::init_error()
{
    FILE**  fds[] = {&ah_fd, &ah_fdhhc, &ah_fdhhk, &ah_fdtoc};

    for(FILE** fd : fds) {
        if(*fd) fclose(*fd);
        *fd = nullptr;
    }
    A2mFreeFNotes();
    if(A2M_HTML_OEMTOANSI) SCR_AnsiToOem((U_ch *)A2M_HTML_TITLE.data(), (U_ch *)A2M_HTML_TITLE.data());
    return(-2);
}

int A2MHTML::init(int ask)
{
    ah_help = ask;

    ah_fd = fopen(ou_outfile.c_str(), "w+");
    if(ah_fd == nullptr) return(-2);
    if(A2M_HTML_OEMTOANSI) SCR_OemToAnsi((U_ch *)A2M_HTML_TITLE.data(), (U_ch *)A2M_HTML_TITLE.data()); /* JMP 16-08-10 */
    if(A2M_HTML_STRIP == 0) write_head(ah_fd, A2M_HTML_TARGET);
    A2mFreeFNotes(); /* JMP 05-09-99 */

    if(ah_help == 0) return(0);

    ah_fdhhc = fopen(A2mChangeExt(ou_outfile, "hhc").c_str(), "w+");
    if(ah_fdhhc == nullptr) return(init_error());
    write_head(ah_fdhhc, "");
    fprintf(ah_fdhhc, "<UL>\n");

    ah_fdhhk = fopen(A2mChangeExt(ou_outfile, "hhk").c_str(), "w+");
    if(ah_fdhhk == nullptr) return(init_error());
    write_head(ah_fdhhk, "");
    fprintf(ah_fdhhk, "<UL>\n");

    write_hhp();


    /* JMP 25-01-2004 : TOC */
    ah_fdtoc = fopen(A2mChangeExt(ou_outfile, "toc.htm").c_str(), "w+");
    if(ah_fdtoc == nullptr) return(init_error());
    write_head(ah_fdtoc, "contents");
    fprintf(ah_fdtoc, "<UL>\n");

    return(0);
}

/*NH*/
void A2MHTML::write_hhp()
{
    FILE    *fd;
    std::string cnt = A2mChangeExt(ou_outfile, "hhc");
    std::string key = A2mChangeExt(ou_outfile, "hhk");

    fd = fopen(A2mChangeExt(ou_outfile, "hhp").c_str(), "w+");
    if(fd == 0) return;

    fprintf(fd, "[OPTIONS]\n");
    fprintf(fd, "Compatibility=1.1 or later\n");

    fprintf(fd, "Compiled file=%s\n", A2mChangeExt(ou_outfile, "chm").c_str());
    fprintf(fd, "Contents file=%s\n", cnt.c_str());

    fprintf(fd, "Default Window=xxx\n");
    fprintf(fd, "Default topic=t0000.htm\n");
    fprintf(fd, "Display compile progress=No\n");
    fprintf(fd, "Full-text search=Yes\n");

    fprintf(fd, "Index file=%s\n", key.c_str());
    fprintf(fd, "Language=0x80c French (Belgian)\n");
    if(!A2M_HTML_TITLE.empty()) fprintf(fd, "Title=%s\n", A2M_HTML_TITLE.c_str());

    fprintf(fd, "[WINDOWS]\n");
    fprintf(fd, "xxx=,\"%s\",\"%s\",\"t0000.htm\",,,,,,0x63521,,0x380e,,0x80000,,,,,,0\n",
            cnt.c_str(), key.c_str());

    fprintf(fd, "[INFOTYPES]\n");
    fprintf(fd, "[FILES]\n");
    fprintf(fd, "listing.gif\n");
    fprintf(fd, "title.gif\n");
    fprintf(fd, "style.css\n");
    fclose(fd);
}

/*NH*/
int A2MHTML::end()
{
    int     i;

    if(ah_fd) {     // null in help mode if the file of the last topic could not be created
        for(i = 0 ; i < ah_level ; i++) fprintf(ah_fd, "</UL>\n");
        write_fnotes();
        if(A2M_HTML_STRIP == 0) A2mHtmlPost(ah_fd);
        fclose(ah_fd);
        ah_fd = nullptr;
    }
    ah_level = 0;
    A2mFreeFNotes();

    if(ah_help) {
        write_pending_topic_cnt(0);     // last entry
        A2mHtmlPost(ah_fdhhc);
        fclose(ah_fdhhc);
        ah_fdhhc = nullptr;

        fprintf(ah_fdhhk, "</UL>\n");
        A2mHtmlPost(ah_fdhhk);
        fclose(ah_fdhhk);
        ah_fdhhk = nullptr;

        fprintf(ah_fdtoc, "</UL>\n");
        A2mHtmlPost(ah_fdtoc);
        fclose(ah_fdtoc);
        ah_fdtoc = nullptr;
    }

    if(A2M_HTML_OEMTOANSI) SCR_AnsiToOem((U_ch *)A2M_HTML_TITLE.data(), (U_ch *)A2M_HTML_TITLE.data()); /* JMP 30-04-99 */
    return(0);
}

/*NH*/
void A2MHTML::print_content(A2MOBJ& ao)
{
    // no output file (help mode: the file of the current topic could not be created)
    if(ah_fd == nullptr && ao.ao_type != A2M_TOPIC && ao.ao_type != A2M_TOPICALIAS) return;
    A2MOUTPUT::print_content(ao);
}

/*NH*/
void A2MHTML::write_topic(A2MTOP& atp, int alias)
{
    char    buf[256];
    int     i;

    if(ah_help == 0) return;

    if(alias == 0) write_topic_cnt(atp);
    write_topic_key(atp);

    if(ah_fd != nullptr) {
        for(i = 0 ; i < ah_level ; i++) fprintf(ah_fd, "</UL>\n");
        ah_level = 0;
        write_fnotes();
        A2mFreeFNotes();
        A2mHtmlPost(ah_fd);
        fclose(ah_fd);
        ah_fd = nullptr;
    }

    sprintf(buf, "T%04d.htm", atp.atp_nb);
    ah_fd = fopen(buf, "w+");
    if(ah_fd == nullptr) {     // the objects of this topic are skipped (see A2MHTML::print_content())
        A2mMessage(std::string("Cannot create ") + buf);
        return;
    }
    write_head(ah_fd, "");
}

/*NH*/
static int A2mHtmlCalcBlc(A2MPAR& ap)
{
    if(ap.ap_strs.empty()) return(0);

    const std::string& txt = ap.ap_strs[0].as_txt;
    size_t  i = txt.find_first_not_of(' ');
    if(i == std::string::npos) return(0);
    return((int)i); /* SUPPR JMP 07-04-08 */
}

/*NH*/
static void A2mHtmlCalcTagFnt(const std::string& tag, A2MFNT& fnt)
{
    memset(&fnt, 0, sizeof(A2MFNT));

    fnt.af_size = 12;
    fnt.af_family = 'T';

    if(tag[0] == 'H') {
        fnt.af_size = 20 - 2 * atoi(tag.c_str() + 1);
        fnt.af_bold = 1;
    }

    if(tag == "PRE") {
        fnt.af_size = 10;
        fnt.af_family = 'C';
    }
}

/*NH*/
void A2MHTML::write_par(A2MPAR& ap, int tbl, int tcol)
{
    int     i, level, blc;
    std::string tag;
    char    *just;
    A2MFNT  fntd;

    if(ap.ap_strs.no_line()) {
        if(tbl) fprintf(ah_fd, "&nbsp;"); /* JMP 31-12-98 */
        return;
    }
    ap.set_ppr();
    find_tag(ap.ap_ppr, tag);

    level = ap.ap_ppr.pp_lmarg - 16;
    if(level < 0) level = 0;
    else level = level / 8;

    if(level > 6) level = 6; /* JMP 11-09-99 */

    if(level < ah_level)
        for(i = level ; i < ah_level ; i++) fprintf(ah_fd, "</UL>\n");
    else if(level > ah_level)
        for(i = ah_level ; i < level ; i++) fprintf(ah_fd, "<UL>\n");

    ah_level = level;

    switch(ap.ap_ppr.pp_just) {
    case 1 :
        just = "CENTER";
        break;
    case 2 :
    case 3 :
        just = "RIGHT";
        break;    /* JMP 12-02-99 */
    case 4 :
        just = "JUSTIFY";
        break;  /* JMP 12-02-99 */
    default :
        just = 0;
        break;
    }

    if(tbl == 0 || tag != "P" || !ap.ap_tag.empty()) {
        if(tag[0] == 'H') fprintf(ah_fd, "<A NAME=\"REF%d\"></A>", ++ah_ref); /* JMP 30-04-00 */
        fprintf(ah_fd, "<%s", tag.c_str());
        if(just && A2M_HTML_STYLE.empty() && A2M_HTML_RELSTYLE.empty()) /* JMP 29-01-2004 */
            fprintf(ah_fd, " ALIGN=%s", just);
        if(!ap.ap_tag.empty()) fprintf(ah_fd, " class=\"%s\"", ap.ap_tag.c_str());/* JMP 25-01-2004 */
        if(tcol == 0) {
            blc = A2mHtmlCalcBlc(ap);
            if(blc && A2M_HTML_NOINLINESTYLE == 0)
                fprintf(ah_fd, " STYLE=\"margin-left:%dpt\" ", blc*2); /* JMP 25-09-10 */
        }
        fprintf(ah_fd, ">"); /* JMP 17-05-99 */
        /* if(tag[0] == 'H') fprintf(ah_fd, "</A>"); /* JMP 30-04-00 */
    }

//    if(tbl == 0 && just) fprintf(ah_fd, "<%s>", just); /* JMP 12-02-99 */

    A2mHtmlCalcTagFnt(tag, fntd);
    memset(&ah_curfont, 0, sizeof(A2MFNT));

    for(i = 0 ; i < ap.ap_strs.size() ; i++) write_str(ap, i, fntd, tbl);

//    if(tbl && (i == 0 || (i == 1 && ap.ap_strs[0].as_txt.empty())))
//        fprintf(ah_fd, "&nbsp;"); /* JMP 31-12-98 */
    reset_font();

//    if(tbl == 0 && just) fprintf(ah_fd, "</%s>", just); /* JMP 12-02-99 */
    if(tbl == 0 || tag != "P") fprintf(ah_fd, "</%s>\n", tag.c_str());
}

/*NH*/
void A2MHTML::find_tag(A2MPPR& pp, std::string& tag)
{
    ah_greek = 0;
    if(pp.pp_html)                      tag = "H" + std::to_string(pp.pp_html);
    else if(pp.pp_bullet)               tag = "LI";
    else if(pp.pp_fnt.af_family == 'C') tag = "PRE";
    else {
        if(pp.pp_fnt.af_family == 'G') ah_greek = 1;
        tag = "P";      // also for the greek font (the tag was empty: "<>...</>")
    }
}


/*NH*/
void A2MHTML::write_str(A2MPAR& ap, int n, A2MFNT& fntt, int tbl)
{
    A2MSTR  *as = &ap.ap_strs[n];
    int     i;
    char    buf[65];

    write_attr(ap, n, fntt);
    if(A2M_NUMBERS && n == 0 && ap.ap_ppr.pp_number >= 1) {
        std::string num;
        A2mCalcNumbering(ap.ap_ppr.pp_number - 1, num);
        write_txt(ah_fd, num);
    }

    switch(as->as_type) {
    case A2M_TEXT :
        write_txt(ah_fd, as->as_txt);
        return;

    case A2M_IMAGEFR:
    case A2M_IMAGER:
    case A2M_IMAGEF:
    case A2M_IMAGE :
        write_image(as->as_txt);
        return;
    case A2M_ANCHOR :
        print_anchor(as->as_txt);
        return;
    case A2M_FNOTE :
        write_fnote(as->as_txt);
        return;
    case A2M_BHREF:
        fprintf(ah_fd, "<A HREF=\"%s\">", as->as_txt.c_str());
        return;
    case A2M_EHREF:
        fprintf(ah_fd, "</A>");
        return;
    case A2M_NEWLINE : //if(tbl == 0) fprintf(ah_fd, "<BR>");
        //else fprintf(ah_fd, "</P><P>");
        fprintf(ah_fd, "<BR>");
        return;

    case A2M_TAB :
        fprintf(ah_fd, " ");
        return;
    case A2M_TOPIC  :                              /* JMP 29-04-99 */
        if(ah_help) fprintf(ah_fd, "<A HREF=\"T%04d.htm\">", atoi(as->as_txt.c_str()));
        break;
    case A2M_ETOPIC :                              /* JMP 29-04-99 */
        if(ah_help) fprintf(ah_fd, "</A>");
        break;
    }
}

/*NH*/
void A2MHTML::reset_font()
{
    int     i;


    if(ah_curfont.af_pos == 1) fprintf(ah_fd, "</SUP>");
    if(ah_curfont.af_pos == -1) fprintf(ah_fd, "</SUB>");
    if(ah_curfont.af_italic)   fprintf(ah_fd, "</I>");
    if(ah_curfont.af_bold)     fprintf(ah_fd, "</B>");
    if(ah_curfont.af_underline)fprintf(ah_fd, "</U>");
    if(ah_curfont.af_strike)   fprintf(ah_fd, "</STRIKE>");
    if(ah_curfont.af_family)   fprintf(ah_fd, "</TT>");

    for(i = 0; i < ah_curfont.af_color + ah_curfont.af_size ; i++)
        fprintf(ah_fd, "</FONT>");
}

static const char *A2M_HTMLCOLORS[] = {
    "000000",
    "FFFFFF",
    "FF0000",
    "008000",
    "0000FF",
    "00FFFF",
    "FF00FF",
    "FFFF00"
};

/*NH*/
void A2MHTML::write_attr(A2MPAR& ap, int n, A2MFNT& fntt)
{
    A2MFNT  fnt, fntp;

    ap.set_font(ap.ap_strs[n], fnt);

    if(n) ap.set_font(ap.ap_strs[n - 1], fntp);
    else memcpy(&fntp, &fntt, sizeof(A2MFNT));

    /* RESET */
    if(fnt.af_family != 'C' && fntp.af_family == 'C')
    {
        fprintf(ah_fd, "</TT>");
        ah_curfont.af_family = 0;
    }

    if(fnt.af_family != 'G' && fntp.af_family == 'G')
    {
        ah_greek = 0;
    }

    if(!fnt.af_italic && fntp.af_italic)
    {
        fprintf(ah_fd, "</I>");
        ah_curfont.af_italic = 0;
    }

    if(fnt.af_pos == 0 && fntp.af_pos == -1)
    {
        fprintf(ah_fd, "</SUB>");
        ah_curfont.af_pos = 0;
    }

    if(fnt.af_pos == 0 && fntp.af_pos == 1)
    {
        fprintf(ah_fd, "</SUP>");
        ah_curfont.af_pos = 0;
    }

    if(!fnt.af_bold && fntp.af_bold)
    {
        fprintf(ah_fd, "</B>");
        ah_curfont.af_bold = 0;
    }

    if(!fnt.af_underline && fntp.af_underline)
    {
        fprintf(ah_fd, "</U>");
        ah_curfont.af_underline = 0;
    }

    if(!fnt.af_strike && fntp.af_strike)
    {
        fprintf(ah_fd, "</STRIKE>");
        ah_curfont.af_strike = 0;
    }

    if(A2M_HTML_STYLE.empty() && A2M_HTML_RELSTYLE.empty() && fnt.af_size != fntp.af_size) { /* JMP 29-01-2004 */
        if(fnt.af_size <= 7)       fprintf(ah_fd, "<FONT SIZE=-2>");
        else if(fnt.af_size <= 10) fprintf(ah_fd, "<FONT SIZE=-1>");
        else if(fnt.af_size <= 12) fprintf(ah_fd, "<FONT SIZE=+0>");
        else if(fnt.af_size <= 14) fprintf(ah_fd, "<FONT SIZE=+1>");
        else if(fnt.af_size <= 16) fprintf(ah_fd, "<FONT SIZE=+2>");
        else if(fnt.af_size <= 18) fprintf(ah_fd, "<FONT SIZE=+3>");
        else fprintf(ah_fd, "<FONT SIZE=+4>");
        ah_curfont.af_size++;
    }

    if(fnt.af_color != fntp.af_color) {
        fprintf(ah_fd, "<FONT COLOR=\"#%s\">",
                A2M_HTMLCOLORS[fnt.af_color]);
        ah_curfont.af_color++;
    }

    if(A2M_HTML_STYLE.empty() && A2M_HTML_RELSTYLE.empty() &&
            fnt.af_family == 'H' && fntp.af_family != 'H') /* JMP 29-01-2004 */
    {
        fprintf(ah_fd, "<FONT FACE=\"Arial\">");
        ah_curfont.af_color++;
    }
    if(A2M_HTML_STYLE.empty() && A2M_HTML_RELSTYLE.empty() &&
            fnt.af_family == 'V' && fntp.af_family != 'V') /* JMP 09-05-99 */
    {
        fprintf(ah_fd, "<FONT FACE=\"Verdana\">");
        ah_curfont.af_color++;
    }


    /* SET */
    if(fnt.af_strike && !fntp.af_strike)
    {
        fprintf(ah_fd, "<STRIKE>");
        ah_curfont.af_strike = 1;
    }

    if(fnt.af_underline && !fntp.af_underline)
    {
        fprintf(ah_fd, "<U>");
        ah_curfont.af_underline = 1;
    }

    if(fnt.af_bold && !fntp.af_bold)
    {
        fprintf(ah_fd, "<B>");
        ah_curfont.af_bold = 1;
    }

    if(fnt.af_italic && !fntp.af_italic)
    {
        fprintf(ah_fd, "<I>");
        ah_curfont.af_italic = 1;
    }

    if(fnt.af_pos == 1 && fntp.af_pos != 1)
    {
        fprintf(ah_fd, "<SUP>");
        ah_curfont.af_pos = 1;
    }

    if(fnt.af_pos == -1 && fntp.af_pos != -1)
    {
        fprintf(ah_fd, "<SUB>");
        ah_curfont.af_pos = -1;
    }

    if(fnt.af_family == 'C' && fntp.af_family != 'C')
    {
        fprintf(ah_fd, "<TT>");
        ah_curfont.af_family = 1;
    }

    if(fnt.af_family == 'G' && fntp.af_family != 'G')
    {
        ah_greek = 1;
    }
}

/*NH*/
void A2MHTML::write_char(FILE * fd, int ch)
{
    char    *txt;


    if(ah_greek) {
        switch(ch) {
        case 'a'    :
            txt = "&alpha;";
            break;
        case 'A'    :
            txt = "&Alpha;";
            break;
        case 'b'    :
            txt = "&beta;";
            break;
        case 'B'    :
            txt = "&Beta;";
            break;
        case 'g'    :
            txt = "&gamma;";
            break;
        case 'G'    :
            txt = "&Gamma;";
            break;
        case 'd'    :
            txt = "&delta;";
            break;
        case 'D'    :
            txt = "&Delta;";
            break;
        case 'e'    :
            txt = "&epsilon;";
            break;
        case 'E'    :
            txt = "&Epsilon;";
            break;
        case 'z'    :
            txt = "&zeta;";
            break;
        case 'Z'    :
            txt = "&Zeta;";
            break;
        case 'n'    :
            txt = "&eta;";
            break;
        case 'N'    :
            txt = "&Eta;";
            break;
        case 'h'    :
            txt = "&eta;";
            break;
        case 'H'    :
            txt = "&Eta;";
            break;
        case 'i'    :
            txt = "&iota;";
            break;
        case 'I'    :
            txt = "&Iota;";
            break;
        case 'k'    :
            txt = "&kappa;";
            break;
        case 'K'    :
            txt = "&Kappa;";
            break;
        case 'l'    :
            txt = "&lambda;";
            break;
        case 'L'    :
            txt = "&Lambda;";
            break;
        case 'm'    :
            txt = "&mu;";
            break;
        case 'M'    :
            txt = "&Mu;";
            break;
        case 'v'    :
            txt = "&nu;";
            break;
        case 'V'    :
            txt = "&Nu;";
            break;
        case 'o'    :
            txt = "&omicron;";
            break;
        case 'O'    :
            txt = "&Omicron;";
            break;
        case 'x'    :
            txt = "&xi;";
            break;
        case 'X'    :
            txt = "&Xi;";
            break;
        case 'p'    :
            txt = "&pi;";
            break;
        case 'P'    :
            txt = "&Pi;";
            break;
        case 'r'    :
            txt = "&rho;";
            break;
        case 'R'    :
            txt = "&Rho;";
            break;
        case 's'    :
            txt = "&sigma;";
            break;
        case 'S'    :
            txt = "&Sigma;";
            break;
        case 't'    :
            txt = "&tau;";
            break;
        case 'T'    :
            txt = "&Tau;";
            break;
        case 'u'    :
            txt = "&upsilon;";
            break;
        case 'U'    :
            txt = "&Upsilon;";
            break;
        case 'j'    :
        case 'f'    :
            txt = "&phi;";
            break;
        case 'J'    :
        case 'F'    :
            txt = "&Phi;";
            break;
        case 'c'    :
            txt = "&chi;";
            break;
        case 'C'    :
            txt = "&Chi;";
            break;
        case 'y'    :
            txt = "&psi;";
            break;
        case 'Y'    :
            txt = "&Psi;";
            break;
        case 'w'    :
            txt = "&omega;";
            break;
        case 'W'    :
            txt = "&Omega;";
            break;
        default     :
            fprintf(fd, "%c", ch);
            return;
        }
    }
    else {
        /* if(A2M_HTML_OEMTOANSI) ch = SCR_OemToAnsiChar(ch); // JMP 16-08-10
        switch(ch) {
          case 129    : txt = "&uuml;";   break; // u trema
          case 130    : txt = "&eacute;"; break; // e aigu
          case 131    : txt = "&acirc;";  break; // a circomflexe
          case 132    : txt = "&auml;";   break; // a trema
          case 133    : txt = "&agrave;"; break; // a grave
          case 135    : txt = "&#231;";   break; // c cedille
          case 136    : txt = "&ecirc;";  break; // e circomflexe
          case 137    : txt = "&euml;";   break; // e trema
          case 138    : txt = "&egrave;"; break; // e grave
          case 139    : txt = "&iuml;";   break; // i trema
          case 140    : txt = "&icirc;";  break; // i circomflexe
          case 147    : txt = "&ocirc;";  break; // o circomfl
          case 148    : txt = "&ouml;";   break; // o trema
          case 150    : txt = "&ucirc;";  break; // u circomflexe
          case 151    : txt = "&ugrave;"; break; // u grave
          case 225    : txt = "&szlig;";  break; // ss allemand
          case 167    : txt = "&#176;";   break; // degree
          case 238    : txt = "'";        break; // single quote
          case 239    :
          case 240    : txt = "\"";       break; // double quote
          case 248    : txt = "&#176;";   break; // degree
          case 'é'    : txt = "&#176;";   break; // degree
          default     :
        if(A2M_HTML_LTGT == 0 && ch == '<') txt = "&lt;";
        else if(A2M_HTML_LTGT == 0 && ch == '>') txt = "&gt;";
        else if(A2M_HTML_LTGT == 0 && ch == '&') txt = "&amp;";
        else {fprintf(fd, "%c", ch); return;}
        break;
          }
          */
        if(A2M_HTML_OEMTOANSI) ch = SCR_OemToAnsiChar(ch); // JMP 16-08-10
        switch(ch) {
        case 0xE1 :
            txt = "&aacute;";
            break; // a grave
        case 0xE0 :
            txt = "&agrave;";
            break; // a grave
        case 0xE2 :
            txt = "&acirc;";
            break; // a circomflexe
        case 0xE4 :
            txt = "&auml;";
            break; // a trema
        case 0xC7 :
            txt = "&Ccedil;";
            break; // c cedille
        case 0xE7 :
            txt = "&ccedil;";
            break; // c cedille
        case 0xE9 :
            txt = "&eacute;";
            break; // e aigu
        case 0xE8 :
            txt = "&egrave;";
            break; // e grave
        case 0xEA :
            txt = "&ecirc;";
            break; // e circomflexe
        case 0xEB :
            txt = "&euml;";
            break; // e trema
        case 0xED :
            txt = "&iacute;";
            break; // i aigu
        case 0xEC :
            txt = "&igrave;";
            break; // i grave
        case 0xEE :
            txt = "&icirc;";
            break; // i circomflexe
        case 0xEF :
            txt = "&iuml;";
            break; // i trema
        case 0xF3 :
            txt = "&oacute;";
            break; // o aigu
        case 0xF2 :
            txt = "&ograve;";
            break; // o grave
        case 0xF4 :
            txt = "&ocirc;";
            break; // o circomfl
        case 0xF6 :
            txt = "&ouml;";
            break; // o trema
        case 0xFA :
            txt = "&uacute;";
            break; // u grave
        case 0xF9 :
            txt = "&ugrave;";
            break; // u grave
        case 0xFB :
            txt = "&ucirc;";
            break; // u circomflexe
        case 0xFC :
            txt = "&uuml;";
            break; // u trema
        case 0xDF :
            txt = "&szlig;";
            break; // ss allemand
        case 0xB0 :
            txt = "&#176;";
            break; // degree
        case '\''   :
            txt = "'";
            break; // single quote
        case '"'    :
            txt = "\"";
            break; // double quote
        default     :
            if(A2M_HTML_LTGT == 0 && ch == '<') txt = "&lt;";
            else if(A2M_HTML_LTGT == 0 && ch == '>') txt = "&gt;";
            else if(A2M_HTML_LTGT == 0 && ch == '&') txt = "&amp;";
            else {
                fprintf(fd, "%c", ch);
                return;
            }
            break;
        }
    }
    fprintf(fd, "%s", txt);
}

/*NH*/
static int A2mHtmlGetCenter(A2MPAR& ap)
{
    return(ap.get_ppr().pp_just);
}

/*NH*/
static int A2mHtmlGetNowrap(A2MPAR *ap)
{
    if(ap == 0) return(0);
    return(ap->get_ppr().pp_nowrap);
}

/*NH*/
// cls not set: dftclass, cls empty: no class attribute
static const char *A2mHtmlClass(const std::optional<std::string>& cls, const char *dftclass)
{
    static char res[256];

    if(!cls)                   snprintf(res, sizeof(res), " class=\"%s\"", dftclass);
    else if(!cls->empty())     snprintf(res, sizeof(res), " class=\"%s\"", cls->c_str());
    else                       res[0] = 0;

    return(res);
}

/*NH*/
void A2MHTML::print_tbl(A2MTBL& at)
{
    A2MTC   *tc;
    int     i, j, col;
    int     b = at.at_border;
    char    *tdh, cellclass[256];
    std::string baseclass;

    if(b < 0) b = A2M_HTML_TBORDER;
    for(i = 0 ; i < ah_level ; i++) fprintf(ah_fd, "</UL>\n");
    ah_level = 0;
    if(A2M_HTML_TTITLE == 0 && at.at_title) write_par(*at.at_title, 0, 0);

    // <TABLE>
    if(!A2M_HTML_TABLECLASS)
        fprintf(ah_fd, "<TABLE %s BORDER=%d cellspacing=\"0\" cellpadding=\"0\">\n", A2mHtmlClass(A2M_HTML_TABLECLASS, "A2mTable"), b);
    else
        fprintf(ah_fd, "<TABLE%s>\n", A2mHtmlClass(A2M_HTML_TABLECLASS, "A2mTable")); // JMP 3/10/2013

    // TITLE
    if(A2M_HTML_TTITLE && at.at_title && !at.at_title->ap_strs.no_line()) {
        // <TR>
        fprintf(ah_fd, " <THEAD><TR%s>\n", A2mHtmlClass(A2M_HTML_TRCLASS, "A2mTR"));

        // TH
        fprintf(ah_fd, "  <TH%s", A2mHtmlClass(A2M_HTML_THCLASS, "A2mTH"));
        if(at.at_nc > 1) fprintf(ah_fd, " COLSPAN=%d", at.at_nc);
        fprintf(ah_fd, ">\n");
        if(at.at_title) write_par(*at.at_title, 1, 0);
        else             fprintf(ah_fd, "&nbsp;");
        fprintf(ah_fd, "&nbsp;</p></TH>\n </TR></THEAD>\n");
    }

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
        // <TD> or <TH> ? + Classe par défaut en fonction thead ou pas
        if(at.at_tls[i].atl_hbf == 1) {
            tdh = "TD";
            baseclass = A2M_HTML_TDCLASS.value_or("A2mTD");
        }
        else {
            tdh = "TH";
            baseclass = A2M_HTML_THCLASS.value_or("A2mTH");
        }

        // <TR>
        fprintf(ah_fd, " <TR%s", A2mHtmlClass(A2M_HTML_TRCLASS, "A2mTR"));
        /* SHADING */
        col = at.at_shadcol[at.at_tls[i].atl_hbf % 2];

        if(col && A2M_HTML_TCOLOR)
            fprintf(ah_fd, " BGCOLOR=\"%s\"", A2M_HTMLCOLORS[col]);
        fprintf(ah_fd, ">\n");

        // Ligne de sép dans le tableau
        if(at.at_tls[i].atl_type) {
            fprintf(ah_fd, "  <%s class=\"A2mTRLine\" COLSPAN=%d><HR></%s></TR>\n", tdh, at.at_nc, tdh);
            continue;
        }

        // Ligne normale dans le tableau
        // Boucle sur les cells
        for(j = 0 ; j < at.at_nc ; j++) {
            tc = &at.at_tls[i].atl_tcs[j];

            // <TD> or <TH>
            fprintf(ah_fd, "  <%s", tdh);

            // COLSPAN
            if(tc->atc_ncells > 1) {
                fprintf(ah_fd, " COLSPAN=%d", tc->atc_ncells);
                j += tc->atc_ncells - 1;
            }

            if(tc->atc_center == 5)
                tc->atc_center = A2mHtmlGetCenter(*tc->atc_par); /* JMP 24-01-2004 */

            // CLASS de cadrage de la cellule
            switch(tc->atc_center) {
            case 0:
                sprintf(cellclass, "A2m%sLeft", tdh);
                break;
            case 1:
                sprintf(cellclass, "A2m%sCenter", tdh);
                break;
            case 2:
            case 3:
                sprintf(cellclass,  "A2m%sRight", tdh);
                break;
            case 4:
                sprintf(cellclass,  "A2m%sJustify", tdh);
                break;
            default :
                cellclass[0] = 0;
                break;
            }
            if(!baseclass.empty() || cellclass[0])
                fprintf(ah_fd, " class=\"%s %s\"", baseclass.c_str(), cellclass);

            // NOWRAP
            if(tc->atc_center == 6 || A2mHtmlGetNowrap(tc->atc_par.get()))
                fprintf(ah_fd, " NOWRAP"); /* JMP 24-01-2004 */

            fprintf(ah_fd, ">");

            if(tc->atc_par) write_par(*tc->atc_par, 1, j);
            else             fprintf(ah_fd, "&nbsp;");      // empty cell
            /*            if(tc->atc_par == 0 || strncmp(tc->atc_par->ap_tag, "CellDecimal", 11))
            fprintf(ah_fd, "&nbsp;</%s>\n", tdh);
            else
            */
            fprintf(ah_fd, "</p>");
            fprintf(ah_fd, "</%s>\n", tdh);
        }

        fprintf(ah_fd, " </TR>\n");
    }

    fprintf(ah_fd, "</TABLE>\n");

    ah_level = 0;
    if(at.at_footnote) write_par(*at.at_footnote, 0, 0);
}

/*NH*/
/* IODE: GIF graphs are not generated (stub, formerly in api/b_a2mini.cpp) */
int A2mGIF_HTML(A2MGRF& go, const std::string& filename)
{
    return(0);
}

/*NH*/
void A2MHTML::print_grf(A2MGRF& ag)
{
    int         w, h;
    char        buf[256];
    A2MPAR      *prTitle = ag.ag_title.get();
    extern  int A2M_SWF_NOGIF;

    // Cas GIF
    if(A2M_HTML_IS_GIF && A2M_SWF_NOGIF == 0) 
    {
#if defined(DOSWIN) || defined(SCRW32) || defined(WINDOWS)
        fprintf(ah_fd, "<TABLE BORDER=0><TR><TD>");
        if(prTitle) write_par(*prTitle, 1, 0);
        else        fprintf(ah_fd, "<P>Figure %d</P>\n", ah_gif);
        fprintf(ah_fd, "</TD></TR><TR><TD>");
        sprintf(buf, "img%d.gif", ah_gif);
        A2mGIF_HTML(ag, buf);
        write_image(buf);
        fprintf(ah_fd, "</TD></TR></TABLE>");
        ah_gif++;
        return;
#else
        return;
#endif
    }


    // Cas FusionChart
    else {
        /*
          <script type="text/javascript">
           var chart1 = new FusionCharts("/FusionCharts/MSLine.swf", "sampleChart", "450", "400", "0", "1");
           chart1.setDataURL("line3.xml");
           chart1.setTransparent(true);
           chart1.render("chart1div");
        </script>

         */
        w = (int) (ag.ag_size[0] * 37.79527559);
        h = (int) (ag.ag_size[1] * 37.79527559);

        A2mSWF_HTML(ah_fd, w, h, ag, ah_gif);
        ah_gif++;
        return;
    }

}

/*NH*/
void A2MHTML::write_image(const std::string& filename)
{
    std::string buf = filename;

    if(A2M_HTML_GIFTOBMP && U_index((U_ch *)buf.c_str(), (U_ch *)".gif") > 0)
        buf = A2mChangeExt(filename, "bmp");
    if(A2M_HTML_GIFTOPNG && U_index((U_ch *)buf.c_str(), (U_ch *)".gif") > 0) /* JMP 23-08-2015 */
        buf = A2mChangeExt(filename, "png");         /* JMP 23-08-2015 */

    fprintf(ah_fd, "<IMG SRC=\"%s\" ALIGN=MIDDLE ", buf.c_str());
    if(A2M_HTML_IMGWIDTH) fprintf(ah_fd, " WIDTH=%d", A2M_HTML_IMGWIDTH);
    if(A2M_HTML_IMGBORDER >= 0) fprintf(ah_fd, " BORDER=%d", A2M_HTML_IMGBORDER);
    fprintf(ah_fd, ">");
}

/*NH*/
void A2MHTML::print_anchor(const std::string& ref)
{
    int     aa_nb;

    aa_nb = A2mFindAnchor(ref);
    if(aa_nb < 0) return;
    for(A2MOBJ& ao : A2M_ANCHORS[aa_nb].aa_aos)
        print_obj(ao);
}

/*NH*/
void A2MHTML::write_fnote(const std::string& ref)
{
    A2mAddFNote(ref);
    fprintf(ah_fd, "<A HREF=\"#FNote%d\"><SUP><U>[%d]</U></SUP></A>", (int)A2M_FNOTES.size(), (int)A2M_FNOTES.size());
}

/*NH*/
void A2MHTML::write_fnotes()
{
    int     i;

    if(A2M_FNOTES.empty()) return;
    fprintf(ah_fd, "<HR SIZE=1 color=blue width=200 ALIGN=left>\n");
    for(i = 0 ; i < (int)A2M_FNOTES.size() ; i++) {
        fprintf(ah_fd, "<TABLE BORDER=0>\n <TR>\n  <TD VALIGN=\"TOP\"><P><A NAME=\"FNOTE%d\"><SUP><U>[%d]</U></SUP></A></P></TD>\n\n  <TD>", i + 1, i + 1);
        print_anchor(A2M_FNOTES[i]);
        fprintf(ah_fd, "\n  </TD>\n </TR>\n</TABLE>\n");
    }
}

/* ================================================================
Fixe la valeur des variables globales avant l'interpétation d'un fichier
a2m et la génération d'un fichier html en se basant sur les définitions du
fichier .ini associé.

Les sections [A2M] et [HTML] du fichier .ini sont interprétées.

&EN filename = nom du fichier .ini

La syntaxe des fichiers a2m est décrite dans un chapitre spécifique.

&TI Fichier a2m.ini
---------------
Le fichier a2m.ini (ou un autre) contient des paramétres pour
la lecture du fichier a2m etla génration du fichier html. Pour que ces
paramétres soient pris en compte par le programme A2mToHtml(), il faut
appeler la fonction A2mHtmlReadIni(filename) avant de lancer la fonction
d'interprétation et d'impression.

&CO
    #include <s_a2m.h>

    A2mHtmlReadIni("myfile.ini");
    A2mToHtml("myfile.a2m", "myfile.htm");
&TX

&SA A2mToGdi(), A2mToRtf(), A2mToMif(), A2mToHtml(), A2mPrintError()
==================================================================== */
int A2mHtmlReadIni(const std::string& filename)
{
    U_ch    buf[256];

    A2mReadA2mIni(filename);
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"HTML", (U_ch *)"BODY", buf, 255) == 0)
        A2M_HTML_BODY = std::string((char *)buf);
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"HTML", (U_ch *)"TITLE", buf, 255) == 0)
        A2M_HTML_TITLE = (char *)buf;
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"HTML", (U_ch *)"FONTFAMILY", buf, 255) == 0)
        A2M_FONTFAMILY = buf[0];

    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"HTML", (U_ch *)"FONTSIZE",       &A2M_FONTSIZE);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"HTML", (U_ch *)"FONTINCR",       &A2M_FONTINCR);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"HTML", (U_ch *)"TABLEFONTSIZE",  &A2M_TFONTSIZE);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"HTML", (U_ch *)"NUMBERING",      &A2M_NUMBERS);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"HTML", (U_ch *)"TABLEBORDER",    &A2M_HTML_TBORDER);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"HTML", (U_ch *)"TABLECOLOR",     &A2M_HTML_TCOLOR);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"HTML", (U_ch *)"TOC",            &A2M_HTML_TOC);
    return(0);
}

/*NH*/
void A2MHTML::write_txt(FILE * fd, const std::string& txt)
{
    for(U_ch c : txt) write_char(fd, c);
}

/*NH*/
// prints the pending entry of the table of contents (clevel: level of the next topic)
void A2MHTML::write_pending_topic_cnt(int clevel)
{
    int     i;

    if(ah_toclevel >= 0) {
        if(clevel <= ah_toclevel &&
                ah_toclevel >= ah_tocplevel)  {
            fprintf(ah_fdhhc, "<LI><OBJECT type=\"text/sitemap\">\n");
            fprintf(ah_fdhhc, "    <param name=\"Name\" value=\"");
            fprintf(ah_fdtoc, "<LI><DIV NOWRAP><A HREF=\"T%04d.htm\">", ah_tocnb); /* JMP 25-01-2004 */
            if(A2M_HTML_OEMTOANSI) SCR_AnsiToOem((U_ch *)ah_toctxt.data(), (U_ch *)ah_toctxt.data());
            write_txt(ah_fdhhc, ah_toctxt);
            write_txt(ah_fdtoc, ah_toctxt);                              /* JMP 25-01-2004 */
            if(A2M_HTML_OEMTOANSI) SCR_OemToAnsi((U_ch *)ah_toctxt.data(), (U_ch *)ah_toctxt.data());
            fprintf(ah_fdhhc, "\">\n    <param name=\"Local\" value=\"");
            fprintf(ah_fdhhc, "T%04d.htm", ah_tocnb);
            fprintf(ah_fdhhc, "\">\n    <param name=\"ImageNumber\" value=\"5");
            fprintf(ah_fdhhc, "\"></OBJECT>\n");
            fprintf(ah_fdtoc, "</A></DIV>\n");       /* JMP 25-01-2004 */
        }
        else {
            if(ah_toclevel < ah_tocplevel)
                for(i = 0; i < ah_tocplevel - ah_toclevel; i++) {
                    fprintf(ah_fdhhc, "</UL>\n");
                    fprintf(ah_fdtoc, "</UL>\n");
                }

            fprintf(ah_fdhhc, "<LI><OBJECT type=\"text/sitemap\">\n");
            fprintf(ah_fdhhc, "    <param name=\"Name\" value=\"");
            fprintf(ah_fdtoc, "<LI><DIV NOWRAP><A HREF=\"T%04d.htm\">", ah_tocnb); /* JMP 25-01-2004 */
            if(A2M_HTML_OEMTOANSI) SCR_AnsiToOem((U_ch *)ah_toctxt.data(), (U_ch *)ah_toctxt.data());
            write_txt(ah_fdhhc, ah_toctxt);
            write_txt(ah_fdtoc, ah_toctxt);
            if(A2M_HTML_OEMTOANSI) SCR_OemToAnsi((U_ch *)ah_toctxt.data(), (U_ch *)ah_toctxt.data());
            fprintf(ah_fdhhc, "\">\n    <param name=\"Local\" value=\"");
            fprintf(ah_fdhhc, "T%04d.htm", ah_tocnb);
            fprintf(ah_fdhhc, "\">\n    <param name=\"ImageNumber\" value=\"5");
            fprintf(ah_fdhhc, "\"></OBJECT>\n");
            fprintf(ah_fdhhc, "  <UL>\n");
            fprintf(ah_fdtoc, "</A></DIV>\n<UL>\n");

            ah_toclevel++;
        }
    }

    ah_toctxt.clear();
}

// prints the pending entry of the table of contents and keeps the topic atp as the next entry
void A2MHTML::write_topic_cnt(A2MTOP& atp)
{
    int     clevel = atp.atp_level;

    write_pending_topic_cnt(clevel);
    ah_toctxt   = atp.atp_keyws;
    if(A2M_HTML_OEMTOANSI) SCR_OemToAnsi((U_ch *)ah_toctxt.data(), (U_ch *)ah_toctxt.data());
    std::replace(ah_toctxt.begin(), ah_toctxt.end(), '"', '\'');
    ah_tocplevel = ah_toclevel;
    ah_toclevel = clevel;
    ah_tocnb    = atp.atp_nb;
}

/*NH*/
void A2MHTML::write_topic_key(A2MTOP& atp)
{
    fprintf(ah_fdhhk, "<LI><OBJECT type=\"text/sitemap\">\n");
    fprintf(ah_fdhhk, "    <param name=\"Name\" value=\"");
    std::replace(atp.atp_keyws.begin(), atp.atp_keyws.end(), '"', '\'');
    write_txt(ah_fdhhk, atp.atp_keyws);
    fprintf(ah_fdhhk, "\">\n    <param name=\"Local\" value=\"");
    fprintf(ah_fdhhk, "T%04d.htm", ah_tocnb);
    fprintf(ah_fdhhk, "\"></OBJECT>\n");
}




int A2mOemToAnsi(FILE * fd, unsigned char * title)
{
    int j;

    if(title == 0) return(0);

    for(j = 0; title[j]; j++) {
        switch(title[j])  {
//          case '\'': fprintf(fd, "%s", "%26apos;"); break; /* GB 07/02/2011 */
        case '\'':
            fprintf(fd, "%s", "&apos;");
            break;
//          case '"': fprintf(fd, "\""); break;
        case '"':
            fprintf(fd, "&quot;");
            break;
        default:
            fprintf(fd, "%c", SCR_OemToAnsiChar(title[j]));
            break;
        }
    }
    return(0);
}


int A2mGetModulePath(char *buf)
{
    //HANDLE hInst;                                     // JMP 22/11/2011
    int         i;

    //hInst = GetModuleHandle(NULL); // JMP 22/11/2011
    //GetModuleFileName(hInst, buf, 256); // JMP 22/11/2011
#ifdef LINUX
    //extern char *getexecname();
    //if(getexecname()) strcpy(buf, getexecname());  // JMP 31/10/2012
    strcpy(buf, "./");
#else
    GetModuleFileName(NULL, buf, 256);
#endif
    for(i = (int)strlen(buf); i > 0 && buf[i] != '\\' && buf[i] != '/'; i--);  // JMP 22/11/2011
    buf[i] = 0;
    return(0);
}






