/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"
#include "scr4/ini/s_ini.h"

extern "C" int SCR_dumpf_file(FILE *fd, char *filename);
int A2mHtmlPrintFdTxt(FILE *fd, U_ch *txt);

/********************* Parameters *************************/

/* Public */
int     A2M_HTML_IS_GIF = 1;
/* = "TEXT=\"#000000\" BGCOLOR=\"#FFFFC0\" LINK=\"#0000FF\" ALINK=\"#FF00FF\" VLINK=\"#800080\"";
*/



/* Private */
FILE    *A2M_fdhtm, *A2M_fdhhc, *A2M_fdhhk, *A2M_fdtoc;
A2MFNT  A2M_CURFONT;
int     A2M_LEVEL = 0, A2M_HTMLREF = 0;
int     A2M_GIF_CNT = 0;
int     A2M_TABS[10], A2M_NB_TABS;

/* Private */
int     A2M_HTML_TOPIC = -1, A2M_HTML_HELP = 0, A2M_HTML_LEVEL = 0;
int     A2M_HTML_TOCLEVEL, A2M_HTML_TOCPLEVEL, A2M_HTML_TOCNB;
std::string A2M_HTML_TOCTXT;     // text of the pending entry of the table of contents
int     A2M_HTML_INTOPIC = 0, A2M_HTML_GREEK = 0;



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
    std::unique_ptr<A2MFILE> af;
    std::unique_ptr<A2MOBJ> ao;   // read_obj() result, moved to the *PrintObj() function
    int     ostrp = A2M_HTML_STRIP;

    A2mReadTopics(a2mfile);  /* JMP 17-05-99 */
    af = std::make_unique<A2MFILE>(a2mfile, 0);
    if(!af->is_open()) {
        A2mFreeTopics();  /* JMP 24-05-99 */
        return(-1);
    }

    A2M_HTML_STRIP = strp;
    if(A2mHtmlInit(outfile, wh)) {
        af.reset();
        A2M_HTML_STRIP = ostrp;
        A2mFreeTopics();  /* JMP 24-05-99 */
        return(-2);
    }

    while(1) {
        ao = af->read_obj();
        if(ao == 0) break;
        A2mHtmlPrintObj(std::move(ao));
    }

    A2mHtmlEnd();
    af.reset();
    A2mFreeTopics();  /* JMP 24-05-99 */
    A2M_HTML_STRIP = ostrp;
    return(0);
}
/*NH*/
// base: target of the links (<base target=...>), none if empty
int A2mHtmlPre(FILE * fd, const std::string& base)
{
    //int     i;
    extern  int A2M_SWF_NOGIF;
    extern U_ch    SWF_JSPATH[256],
           SWF_JSEXPORTPATH[256];
    extern int     SWF_EXPORTENABLED;


    fprintf(fd, "<HTML>\n<HEAD>\n");
    fprintf(fd, "<TITLE>");
    fprintf(fd, "%s", A2M_HTML_TOCTXT.c_str());
//   else if(A2M_HTML_TITLE) fprintf(fd, "%s", A2M_HTML_TITLE);
//       for(i = 0 ; A2M_HTML_TITLE[i] ; i++)
//       A2mHtmlPrintChar(fd, A2M_HTML_TITLE[i]);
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
    return(0);
}

/*NH*/
int A2mHtmlPost(FILE* fd)
{
//    A2mHtmlPrintFNotes();
//    A2mFreeFNotes();
    fprintf(fd, "<!STARTFOOTER>\n");
    fprintf(fd, "<!ENDFOOTER>\n");
    fprintf(fd, "</BODY>\n");
    fprintf(fd, "</HTML>\n");
    return(0);
}

/*NH*/
/*NH*/
// closes the files opened by A2mHtmlInit() when one of them cannot be created, resets their
// pointers and restores the title converted by A2mHtmlInit(). Returns -2.
static int A2mHtmlInitError()
{
    FILE**  fds[] = {&A2M_fdhtm, &A2M_fdhhc, &A2M_fdhhk, &A2M_fdtoc};

    for(FILE** fd : fds) {
        if(*fd) fclose(*fd);
        *fd = 0;
    }
    A2mFreeFNotes();
    if(A2M_HTML_OEMTOANSI) SCR_AnsiToOem((U_ch *)A2M_HTML_TITLE.data(), (U_ch *)A2M_HTML_TITLE.data());
    return(-2);
}

int A2mHtmlInit(const std::string& outfile, int wh)
{
    extern int  A2M_CUROBJ;

    A2M_HTML_HELP = wh;
    A2M_CUROBJ = 1;
    A2M_GIF_CNT = 0;
    A2M_LEVEL = A2M_HTMLREF = 0;

    A2M_HTML_TOCPLEVEL = A2M_HTML_TOCLEVEL = A2M_HTML_TOCNB = -1;
    A2M_HTML_TOCTXT.clear();
//    A2M_HTML_CURFIG = 1;
    A2M_HTML_INTOPIC = 0;

    A2M_fdhtm = fopen(outfile.c_str(), "w+");
    if(A2M_fdhtm == 0) return(-2);
    if(A2M_HTML_OEMTOANSI) SCR_OemToAnsi((U_ch *)A2M_HTML_TITLE.data(), (U_ch *)A2M_HTML_TITLE.data()); /* JMP 16-08-10 */
    if(A2M_HTML_STRIP == 0) A2mHtmlPre(A2M_fdhtm, A2M_HTML_TARGET);
    A2mFreeFNotes(); /* JMP 05-09-99 */

    if(A2M_HTML_HELP == 0) return(0);

    A2M_fdhhc = fopen(A2mChangeExt(outfile, "hhc").c_str(), "w+");
    if(A2M_fdhhc == 0) return(A2mHtmlInitError());
    A2mHtmlPre(A2M_fdhhc, "");
    fprintf(A2M_fdhhc, "<UL>\n");

    A2M_fdhhk = fopen(A2mChangeExt(outfile, "hhk").c_str(), "w+");
    if(A2M_fdhhk == 0) return(A2mHtmlInitError());
    A2mHtmlPre(A2M_fdhhk, "");
    fprintf(A2M_fdhhk, "<UL>\n");

    A2mHtmlHhp(outfile);


    /* JMP 25-01-2004 : TOC */
    A2M_fdtoc = fopen(A2mChangeExt(outfile, "toc.htm").c_str(), "w+");
    if(A2M_fdtoc == 0) return(A2mHtmlInitError());
    A2mHtmlPre(A2M_fdtoc, "contents");
    fprintf(A2M_fdtoc, "<UL>\n");

    return(0);
}

/*NH*/
int A2mHtmlHhp(const std::string& outfile)
{
    FILE    *fd;
    std::string cnt = A2mChangeExt(outfile, "hhc");
    std::string key = A2mChangeExt(outfile, "hhk");

    fd = fopen(A2mChangeExt(outfile, "hhp").c_str(), "w+");
    if(fd == 0) return(0);

    fprintf(fd, "[OPTIONS]\n");
    fprintf(fd, "Compatibility=1.1 or later\n");

    fprintf(fd, "Compiled file=%s\n", A2mChangeExt(outfile, "chm").c_str());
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
    return(0);
}

/*NH*/
int A2mHtmlEnd()
{
    int     i;

    if(A2M_fdhtm) {     // null in help mode if the file of the last topic could not be created
        for(i = 0 ; i < A2M_LEVEL ; i++) fprintf(A2M_fdhtm, "</UL>\n");
        A2mHtmlPrintFNotes();
        if(A2M_HTML_STRIP == 0) A2mHtmlPost(A2M_fdhtm);
        fclose(A2M_fdhtm);
        A2M_fdhtm = 0;
    }
    A2M_LEVEL = 0;
    A2mFreeFNotes();

    if(A2M_HTML_HELP) {
        A2mHtmlEndTopicCnt();
        A2mHtmlPost(A2M_fdhhc);
        fclose(A2M_fdhhc);
        A2M_fdhhc = 0;

        fprintf(A2M_fdhhk, "</UL>\n");
        A2mHtmlPost(A2M_fdhhk);
        fclose(A2M_fdhhk);
        A2M_fdhhk = 0;

        fprintf(A2M_fdtoc, "</UL>\n");
        A2mHtmlPost(A2M_fdtoc);
        fclose(A2M_fdtoc);
        A2M_fdtoc = 0;
    }

    if(A2M_HTML_OEMTOANSI) SCR_AnsiToOem((U_ch *)A2M_HTML_TITLE.data(), (U_ch *)A2M_HTML_TITLE.data()); /* JMP 30-04-99 */
    return(0);
}

/*NH*/
// prints the object ao (not freed)
int A2mHtmlPrintObj(A2MOBJ& ao)
{
    char        msg[80];
    extern int  A2M_CUROBJ;

    sprintf(msg, "Printing Object %d", A2M_CUROBJ++);
    A2mMessage(msg);
    // no output file (help mode: the file of the current topic could not be created)
    if(A2M_fdhtm == NULL && ao.ao_type != A2M_TOPIC && ao.ao_type != A2M_TOPICALIAS) return(-1);
    if(ao.ao_type == A2M_PAR)
        A2mHtmlPrintPar(*ao.get<A2MPAR>(), 0, 0);

    if(ao.ao_type == A2M_TOPIC)
        A2mHtmlPrintTopic(*ao.get<A2MTOP>(), 0);

    if(ao.ao_type == A2M_TOPICALIAS) /* JMP 09-09-99 */
        A2mHtmlPrintTopic(*ao.get<A2MTOP>(), 1);

    if(ao.ao_type == A2M_TBL)
        A2mHtmlPrintTbl(*ao.get<A2MTBL>());

    if(ao.ao_type == A2M_GRF)
        A2mHtmlPrintGrf(*ao.get<A2MGRF>());

    return(0);
}

// prints the object ao and frees it
int A2mHtmlPrintObj(std::unique_ptr<A2MOBJ> ao)
{
    return A2mHtmlPrintObj(*ao);
}

/*NH*/
int A2mHtmlPrintTopic(A2MTOP& atp, int alias)
{
    char    buf[256];
    int     i;

    if(A2M_HTML_HELP == 0) return(0);

    if(alias == 0) A2mHtmlPrintTopicCnt(atp);
    A2mHtmlPrintTopicKey(atp);

    if(A2M_fdhtm != NULL) {
        for(i = 0 ; i < A2M_LEVEL ; i++) fprintf(A2M_fdhtm, "</UL>\n");
        A2M_LEVEL = 0;
        A2mHtmlPrintFNotes();
        A2mFreeFNotes();
        A2mHtmlPost(A2M_fdhtm);
        fclose(A2M_fdhtm);
        A2M_fdhtm = NULL;
    }

    sprintf(buf, "T%04d.htm", atp.atp_nb);
    A2M_fdhtm = fopen(buf, "w+");
    if(A2M_fdhtm == NULL) {     // the objects of this topic are skipped (see A2mHtmlPrintObj())
        A2mMessage(std::string("Cannot create ") + buf);
        return(-1);
    }
    A2mHtmlPre(A2M_fdhtm, "");


    return(0);
}

/*NH*/
int A2mHtmlCalcBlc(A2MPAR& ap)
{
    if(ap.ap_strs.empty()) return(0);

    const std::string& txt = ap.ap_strs[0].as_txt;
    size_t  i = txt.find_first_not_of(' ');
    if(i == std::string::npos) return(0);
    return((int)i); /* SUPPR JMP 07-04-08 */
}

/*NH*/
int A2mHtmlOpenTab(int blc)
{
    int     i;

    if(blc <= 0) return(0);
    for(i = 0 ; i < A2M_NB_TABS ; i++) {
        if(blc <= A2M_TABS[i]) break;
    }

    if(i == A2M_NB_TABS && A2M_NB_TABS < (int)(sizeof(A2M_TABS) / sizeof(A2M_TABS[0]))) {
        A2M_TABS[i] = blc;
        A2M_NB_TABS++;
    }

    /*    for( ; i >= 0 ; i--) fprintf(A2M_fdhtm, "<UL>"); /* JMP 14-12-98 */
    for( ; i >= 0 ; i--) fprintf(A2M_fdhtm, "&nbsp;"); /* JMP 14-12-98 */

    return(0);
}

/*NH
int A2mHtmlCloseTab(int blc)
{
    int     i;

    if(blc <= 0) return;
    for(i = 0 ; i < A2M_NB_TABS ; i++)
	if(A2M_TABS[i] == blc) break;

    if(i >= A2M_NB_TABS) return;

    for( ; i >= 0 ; i--) fprintf(A2M_fdhtm, "</UL>");
}
*/

/*NH*/
int A2mHtmlPrintPar(A2MPAR& ap, int tbl, int tcol)
{
    int     i, level, blc;
    std::string tag;
    char    *just;
    A2MFNT  fntd;

    if(ap.ap_strs.no_line()) {
        if(tbl) fprintf(A2M_fdhtm, "&nbsp;"); /* JMP 31-12-98 */
        return(0);
    }
    ap.set_ppr();
    A2mHtmlFindTag(ap.ap_ppr, tag);

    level = ap.ap_ppr.pp_lmarg - 16;
    if(level < 0) level = 0;
    else level = level / 8;

    if(level > 6) level = 6; /* JMP 11-09-99 */

    if(level < A2M_LEVEL)
        for(i = level ; i < A2M_LEVEL ; i++) fprintf(A2M_fdhtm, "</UL>\n");
    else if(level > A2M_LEVEL)
        for(i = A2M_LEVEL ; i < level ; i++) fprintf(A2M_fdhtm, "<UL>\n");

    A2M_LEVEL = level;

    /* if(tbl && tcol == 0) {
    blc = A2mHtmlCalcBlc(ap);
    if(blc) A2mHtmlOpenTab(blc);
    }
    GB 29/04/2004 */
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
        if(tag[0] == 'H') fprintf(A2M_fdhtm, "<A NAME=\"REF%d\"></A>", ++A2M_HTMLREF); /* JMP 30-04-00 */
        fprintf(A2M_fdhtm, "<%s", tag.c_str());
        if(just && A2M_HTML_STYLE.empty() && A2M_HTML_RELSTYLE.empty()) /* JMP 29-01-2004 */
            fprintf(A2M_fdhtm, " ALIGN=%s", just);
        if(!ap.ap_tag.empty()) fprintf(A2M_fdhtm, " class=\"%s\"", ap.ap_tag.c_str());/* JMP 25-01-2004 */
        if(tcol == 0) {
            blc = A2mHtmlCalcBlc(ap);
            if(blc && A2M_HTML_NOINLINESTYLE == 0)
                fprintf(A2M_fdhtm, " STYLE=\"margin-left:%dpt\" ", blc*2); /* JMP 25-09-10 */
        }
        fprintf(A2M_fdhtm, ">"); /* JMP 17-05-99 */
        /* if(tag[0] == 'H') fprintf(A2M_fdhtm, "</A>"); /* JMP 30-04-00 */
    }

//    if(tbl == 0 && just) fprintf(A2M_fdhtm, "<%s>", just); /* JMP 12-02-99 */

    A2mHtmlCalcTagFnt(tag, fntd);
    memset(&A2M_CURFONT, 0, sizeof(A2MFNT));

    for(i = 0 ; i < ap.ap_strs.size() ; i++) A2mHtmlPrintStr(ap, i, fntd, tbl);

//    if(tbl && (i == 0 || (i == 1 && ap.ap_strs[0].as_txt.empty())))
//        fprintf(A2M_fdhtm, "&nbsp;"); /* JMP 31-12-98 */
    A2mHtmlResetFont();

//    if(tbl == 0 && just) fprintf(A2M_fdhtm, "</%s>", just); /* JMP 12-02-99 */
    if(tbl == 0 || tag != "P") fprintf(A2M_fdhtm, "</%s>\n", tag.c_str());
    /*    if(tbl && tcol == 0 && blc) A2mHtmlCloseTab(blc); */

    return(0);
}

/*NH*/
int A2mHtmlFindTag(A2MPPR& pp, std::string& tag)
{
    A2M_HTML_GREEK = 0;
    if(pp.pp_html)                      tag = "H" + std::to_string(pp.pp_html);
    else if(pp.pp_bullet)               tag = "LI";
    else if(pp.pp_fnt.af_family == 'C') tag = "PRE";
    else {
        if(pp.pp_fnt.af_family == 'G') A2M_HTML_GREEK = 1;
        tag = "P";      // also for the greek font (the tag was empty: "<>...</>")
    }

    return(0);
}


/*NH*/
int A2mHtmlCalcTagFnt(const std::string& tag, A2MFNT& fnt)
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

    return(0);
}

/*NH*/
int A2mHtmlPrintStr(A2MPAR& ap, int n, A2MFNT& fntt, int tbl)
{
    A2MSTR  *as = &ap.ap_strs[n];
    int     i;
    char    buf[65];

    A2mHtmlPrintAttr(ap, n, fntt);
    if(A2M_NUMBERS && n == 0 && ap.ap_ppr.pp_number >= 1) {
        std::string num;
        A2mCalcNumbering(ap.ap_ppr.pp_number - 1, num);
        for(char c : num) A2mHtmlPrintChar(A2M_fdhtm, c);
    }

    switch(as->as_type) {
    case A2M_TEXT :
        for(U_ch c : as->as_txt)
            A2mHtmlPrintChar(A2M_fdhtm, c);
        return(0);

    case A2M_IMAGEFR:
    case A2M_IMAGER:
    case A2M_IMAGEF:
    case A2M_IMAGE :
        A2mHtmlAFrame(as->as_txt);
        return(0);
    case A2M_ANCHOR :
        A2mHtmlAnchor(as->as_txt);
        return(0);
    case A2M_FNOTE :
        A2mHtmlFNote(as->as_txt);
        return(0);
    case A2M_BHREF:
        fprintf(A2M_fdhtm, "<A HREF=\"%s\">", as->as_txt.c_str());
        return(0);
    case A2M_EHREF:
        fprintf(A2M_fdhtm, "</A>");
        return(0);
    case A2M_NEWLINE : //if(tbl == 0) fprintf(A2M_fdhtm, "<BR>");
        //else fprintf(A2M_fdhtm, "</P><P>");
        fprintf(A2M_fdhtm, "<BR>");
        return(0);

    case A2M_TAB :
        fprintf(A2M_fdhtm, " ");
        return(0);
    case A2M_TOPIC  :                              /* JMP 29-04-99 */
        if(A2M_HTML_HELP) {
            A2M_HTML_TOPIC = atoi(as->as_txt.c_str());
            fprintf(A2M_fdhtm, "<A HREF=\"T%04d.htm\">", A2M_HTML_TOPIC);
        }
        else
            fprintf(A2M_fdhtm, "");
        break;
    case A2M_ETOPIC :                              /* JMP 29-04-99 */
        if(A2M_HTML_HELP) {
            fprintf(A2M_fdhtm, "</A>");
            A2M_HTML_TOPIC = -1;
        }
        else
            fprintf(A2M_fdhtm, "");
        break;
    }

    return(0);
}

/*NH*/
int A2mHtmlResetFont(void)
{
    int     i;


    if(A2M_CURFONT.af_pos == 1) fprintf(A2M_fdhtm, "</SUP>");
    if(A2M_CURFONT.af_pos == -1) fprintf(A2M_fdhtm, "</SUB>");
    if(A2M_CURFONT.af_italic)   fprintf(A2M_fdhtm, "</I>");
    if(A2M_CURFONT.af_bold)     fprintf(A2M_fdhtm, "</B>");
    if(A2M_CURFONT.af_underline)fprintf(A2M_fdhtm, "</U>");
    if(A2M_CURFONT.af_strike)   fprintf(A2M_fdhtm, "</STRIKE>");
    if(A2M_CURFONT.af_family)   fprintf(A2M_fdhtm, "</TT>");

    for(i = 0; i < A2M_CURFONT.af_color + A2M_CURFONT.af_size ; i++)
        fprintf(A2M_fdhtm, "</FONT>");

    return(0);
}
char    *A2M_HTMLCOLORS[] = {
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
int A2mHtmlPrintAttr(A2MPAR& ap, int n, A2MFNT& fntt)
{
    A2MFNT  fnt, fntp;

    ap.set_font(ap.ap_strs[n], fnt);

    if(n) ap.set_font(ap.ap_strs[n - 1], fntp);
    else memcpy(&fntp, &fntt, sizeof(A2MFNT));

    /* RESET */
    if(fnt.af_family != 'C' && fntp.af_family == 'C')
    {
        fprintf(A2M_fdhtm, "</TT>");
        A2M_CURFONT.af_family = 0;
    }

    if(fnt.af_family != 'G' && fntp.af_family == 'G')
    {
        A2M_HTML_GREEK = 0;
    }

    if(!fnt.af_italic && fntp.af_italic)
    {
        fprintf(A2M_fdhtm, "</I>");
        A2M_CURFONT.af_italic = 0;
    }

    if(fnt.af_pos == 0 && fntp.af_pos == -1)
    {
        fprintf(A2M_fdhtm, "</SUB>");
        A2M_CURFONT.af_pos = 0;
    }

    if(fnt.af_pos == 0 && fntp.af_pos == 1)
    {
        fprintf(A2M_fdhtm, "</SUP>");
        A2M_CURFONT.af_pos = 0;
    }

    if(!fnt.af_bold && fntp.af_bold)
    {
        fprintf(A2M_fdhtm, "</B>");
        A2M_CURFONT.af_bold = 0;
    }

    if(!fnt.af_underline && fntp.af_underline)
    {
        fprintf(A2M_fdhtm, "</U>");
        A2M_CURFONT.af_underline = 0;
    }

    if(!fnt.af_strike && fntp.af_strike)
    {
        fprintf(A2M_fdhtm, "</STRIKE>");
        A2M_CURFONT.af_strike = 0;
    }

    if(A2M_HTML_STYLE.empty() && A2M_HTML_RELSTYLE.empty() && fnt.af_size != fntp.af_size) { /* JMP 29-01-2004 */
        if(fnt.af_size <= 7)       fprintf(A2M_fdhtm, "<FONT SIZE=-2>");
        else if(fnt.af_size <= 10) fprintf(A2M_fdhtm, "<FONT SIZE=-1>");
        else if(fnt.af_size <= 12) fprintf(A2M_fdhtm, "<FONT SIZE=+0>");
        else if(fnt.af_size <= 14) fprintf(A2M_fdhtm, "<FONT SIZE=+1>");
        else if(fnt.af_size <= 16) fprintf(A2M_fdhtm, "<FONT SIZE=+2>");
        else if(fnt.af_size <= 18) fprintf(A2M_fdhtm, "<FONT SIZE=+3>");
        else fprintf(A2M_fdhtm, "<FONT SIZE=+4>");
        A2M_CURFONT.af_size++;
    }

    if(fnt.af_color != fntp.af_color) {
        fprintf(A2M_fdhtm, "<FONT COLOR=\"#%s\">",
                A2M_HTMLCOLORS[fnt.af_color]);
        A2M_CURFONT.af_color++;
    }

    if(A2M_HTML_STYLE.empty() && A2M_HTML_RELSTYLE.empty() &&
            fnt.af_family == 'H' && fntp.af_family != 'H') /* JMP 29-01-2004 */
    {
        fprintf(A2M_fdhtm, "<FONT FACE=\"Arial\">");
        A2M_CURFONT.af_color++;
    }
    if(A2M_HTML_STYLE.empty() && A2M_HTML_RELSTYLE.empty() &&
            fnt.af_family == 'V' && fntp.af_family != 'V') /* JMP 09-05-99 */
    {
        fprintf(A2M_fdhtm, "<FONT FACE=\"Verdana\">");
        A2M_CURFONT.af_color++;
    }


    /* SET */
    if(fnt.af_strike && !fntp.af_strike)
    {
        fprintf(A2M_fdhtm, "<STRIKE>");
        A2M_CURFONT.af_strike = 1;
    }

    if(fnt.af_underline && !fntp.af_underline)
    {
        fprintf(A2M_fdhtm, "<U>");
        A2M_CURFONT.af_underline = 1;
    }

    if(fnt.af_bold && !fntp.af_bold)
    {
        fprintf(A2M_fdhtm, "<B>");
        A2M_CURFONT.af_bold = 1;
    }

    if(fnt.af_italic && !fntp.af_italic)
    {
        fprintf(A2M_fdhtm, "<I>");
        A2M_CURFONT.af_italic = 1;
    }

    if(fnt.af_pos == 1 && fntp.af_pos != 1)
    {
        fprintf(A2M_fdhtm, "<SUP>");
        A2M_CURFONT.af_pos = 1;
    }

    if(fnt.af_pos == -1 && fntp.af_pos != -1)
    {
        fprintf(A2M_fdhtm, "<SUB>");
        A2M_CURFONT.af_pos = -1;
    }

    if(fnt.af_family == 'C' && fntp.af_family != 'C')
    {
        fprintf(A2M_fdhtm, "<TT>");
        A2M_CURFONT.af_family = 1;
    }

    if(fnt.af_family == 'G' && fntp.af_family != 'G')
    {
        A2M_HTML_GREEK = 1;
    }

    return(0);
}

/*NH*/
int A2mHtmlPrintChar(FILE * fd, int ch)
{
    char    *txt;


    if(A2M_HTML_GREEK) {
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
            return(0);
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
        else {fprintf(fd, "%c", ch); return(0);}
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
                return(0);
            }
            break;
        }
    }
    fprintf(fd, "%s", txt);
    return(0);
}

/*NH*/
int A2mHtmlGetCenter(A2MPAR& ap)
{
    return(ap.get_ppr().pp_just);
}

/*NH*/
int A2mHtmlGetNowrap(A2MPAR *ap)
{
    if(ap == 0) return(0);
    return(ap->get_ppr().pp_nowrap);
}

/*NH*/
// cls not set: dftclass, cls empty: no class attribute
const char *A2mHtmlClass(const std::optional<std::string>& cls, const char *dftclass)
{
    static char res[256];

    if(!cls)                   snprintf(res, sizeof(res), " class=\"%s\"", dftclass);
    else if(!cls->empty())     snprintf(res, sizeof(res), " class=\"%s\"", cls->c_str());
    else                       res[0] = 0;

    return(res);
}

/*NH*/
int A2mHtmlPrintTbl(A2MTBL& at)
{
    A2MTC   *tc;
    int     i, j, col;
    int     b = at.at_border;
    char    *tdh, cellclass[256];
    std::string baseclass;

    A2M_NB_TABS = 0;
    if(b < 0) b = A2M_HTML_TBORDER;
    for(i = 0 ; i < A2M_LEVEL ; i++) fprintf(A2M_fdhtm, "</UL>\n");
    A2M_LEVEL = 0;
    if(A2M_HTML_TTITLE == 0 && at.at_title) A2mHtmlPrintPar(*at.at_title, 0, 0);

    // <TABLE>
    if(!A2M_HTML_TABLECLASS)
        fprintf(A2M_fdhtm, "<TABLE %s BORDER=%d cellspacing=\"0\" cellpadding=\"0\">\n", A2mHtmlClass(A2M_HTML_TABLECLASS, "A2mTable"), b);
    else
        fprintf(A2M_fdhtm, "<TABLE%s>\n", A2mHtmlClass(A2M_HTML_TABLECLASS, "A2mTable")); // JMP 3/10/2013

    // TITLE
    if(A2M_HTML_TTITLE && at.at_title && !at.at_title->ap_strs.no_line()) {
        // <TR>
        fprintf(A2M_fdhtm, " <THEAD><TR%s>\n", A2mHtmlClass(A2M_HTML_TRCLASS, "A2mTR"));

        // TH
        fprintf(A2M_fdhtm, "  <TH%s", A2mHtmlClass(A2M_HTML_THCLASS, "A2mTH"));
        if(at.at_nc > 1) fprintf(A2M_fdhtm, " COLSPAN=%d", at.at_nc);
        fprintf(A2M_fdhtm, ">\n");
        if(at.at_title) A2mHtmlPrintPar(*at.at_title, 1, 0);
        else             fprintf(A2M_fdhtm, "&nbsp;");
        fprintf(A2M_fdhtm, "&nbsp;</p></TH>\n </TR></THEAD>\n");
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
        fprintf(A2M_fdhtm, " <TR%s", A2mHtmlClass(A2M_HTML_TRCLASS, "A2mTR"));
        /* SHADING */
        col = at.at_shadcol[at.at_tls[i].atl_hbf % 2];

        if(col && A2M_HTML_TCOLOR)
            fprintf(A2M_fdhtm, " BGCOLOR=\"%s\"", A2M_HTMLCOLORS[col]);
        fprintf(A2M_fdhtm, ">\n");

        // Ligne de sép dans le tableau
        if(at.at_tls[i].atl_type) {
            fprintf(A2M_fdhtm, "  <%s class=\"A2mTRLine\" COLSPAN=%d><HR></%s></TR>\n", tdh, at.at_nc, tdh);
            continue;
        }

        // Ligne normale dans le tableau
        // Boucle sur les cells
        for(j = 0 ; j < at.at_nc ; j++) {
            tc = &at.at_tls[i].atl_tcs[j];

            // <TD> or <TH>
            fprintf(A2M_fdhtm, "  <%s", tdh);

            // COLSPAN
            if(tc->atc_ncells > 1) {
                fprintf(A2M_fdhtm, " COLSPAN=%d", tc->atc_ncells);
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
                fprintf(A2M_fdhtm, " class=\"%s %s\"", baseclass.c_str(), cellclass);

            // NOWRAP
            if(tc->atc_center == 6 || A2mHtmlGetNowrap(tc->atc_par.get()))
                fprintf(A2M_fdhtm, " NOWRAP"); /* JMP 24-01-2004 */

            fprintf(A2M_fdhtm, ">");

            if(tc->atc_par) A2mHtmlPrintPar(*tc->atc_par, 1, j);
            else             fprintf(A2M_fdhtm, "&nbsp;");      // empty cell
            /*            if(tc->atc_par == 0 || strncmp(tc->atc_par->ap_tag, "CellDecimal", 11))
            fprintf(A2M_fdhtm, "&nbsp;</%s>\n", tdh);
            else
            */
            fprintf(A2M_fdhtm, "</p>");
            fprintf(A2M_fdhtm, "</%s>\n", tdh);
        }

        fprintf(A2M_fdhtm, " </TR>\n");
    }

    fprintf(A2M_fdhtm, "</TABLE>\n");

    A2M_LEVEL = 0;
    if(at.at_footnote) A2mHtmlPrintPar(*at.at_footnote, 0, 0);
    return(0);
}

/*NH*/
/* IODE: GIF graphs are not generated (stub, formerly in api/b_a2mini.cpp) */
int A2mGIF_HTML(A2MGRF& go, const std::string& filename)
{
    return(0);
}

/*NH*/
int A2mHtmlPrintGrf(A2MGRF& ag)
{
    int         w, h;
    char        buf[256];
    A2MPAR      *prTitle = ag.ag_title.get();
    extern  int A2M_SWF_NOGIF;

    // Cas GIF
    if(A2M_HTML_IS_GIF && A2M_SWF_NOGIF == 0) 
    {
#if defined(DOSWIN) || defined(SCRW32) || defined(WINDOWS)
        fprintf(A2M_fdhtm, "<TABLE BORDER=0><TR><TD>");
        if(prTitle) A2mHtmlPrintPar(*prTitle, 1, 0);
        else        fprintf(A2M_fdhtm, "<P>Figure %d</P>\n", A2M_GIF_CNT);
        fprintf(A2M_fdhtm, "</TD></TR><TR><TD>");
        sprintf(buf, "img%d.gif", A2M_GIF_CNT);
        A2mGIF_HTML(ag, buf);
        A2mHtmlAFrame(buf);
        fprintf(A2M_fdhtm, "</TD></TR></TABLE>");
        A2M_GIF_CNT++;
        return(0);
#else
        return(-1);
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

        A2mSWF_HTML(A2M_fdhtm, w, h, ag, A2M_GIF_CNT);
        A2M_GIF_CNT++;
        return(0);
    }

}

/*NH*/
int A2mHtmlAFrame(const std::string& filename)
{
    std::string buf = filename;

    if(A2M_HTML_GIFTOBMP && U_index((U_ch *)buf.c_str(), (U_ch *)".gif") > 0)
        buf = A2mChangeExt(filename, "bmp");
    if(A2M_HTML_GIFTOPNG && U_index((U_ch *)buf.c_str(), (U_ch *)".gif") > 0) /* JMP 23-08-2015 */
        buf = A2mChangeExt(filename, "png");         /* JMP 23-08-2015 */

    fprintf(A2M_fdhtm, "<IMG SRC=\"%s\" ALIGN=MIDDLE ", buf.c_str());
    if(A2M_HTML_IMGWIDTH) fprintf(A2M_fdhtm, " WIDTH=%d", A2M_HTML_IMGWIDTH);
    if(A2M_HTML_IMGBORDER >= 0) fprintf(A2M_fdhtm, " BORDER=%d", A2M_HTML_IMGBORDER);
    fprintf(A2M_fdhtm, ">");
    return(0);
}

/*NH*/
int A2mHtmlAnchor(const std::string& ref)
{
    int     aa_nb;

    aa_nb = A2mFindAnchor(ref);
    if(aa_nb < 0) return(-1);
    for(A2MOBJ& ao : A2M_ANCHORS[aa_nb].aa_aos)
        A2mHtmlPrintObj(ao);

    return(0);
}

/*NH*/
int A2mHtmlFNote(const std::string& ref)
{
    A2mAddFNote(ref);
    fprintf(A2M_fdhtm, "<A HREF=\"#FNote%d\"><SUP><U>[%d]</U></SUP></A>", (int)A2M_FNOTES.size(), (int)A2M_FNOTES.size());

    return(0);
}

/*NH*/
int A2mHtmlPrintFNotes()
{
    int     i;

    if(A2M_FNOTES.empty()) return(0);
    fprintf(A2M_fdhtm, "<HR SIZE=1 color=blue width=200 ALIGN=left>\n");
    for(i = 0 ; i < (int)A2M_FNOTES.size() ; i++) {
        fprintf(A2M_fdhtm, "<TABLE BORDER=0>\n <TR>\n  <TD VALIGN=\"TOP\"><P><A NAME=\"FNOTE%d\"><SUP><U>[%d]</U></SUP></A></P></TD>\n\n  <TD>", i + 1, i + 1);
        A2mHtmlAnchor(A2M_FNOTES[i]);
        fprintf(A2M_fdhtm, "\n  </TD>\n </TR>\n</TABLE>\n");
    }

    return(0);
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
int A2mHtmlPrintTxt(U_ch* txt)
{
    return(A2mHtmlPrintFdTxt(A2M_fdhtm, txt));
}

/*NH*/
int A2mHtmlPrintCntTxt(U_ch* txt)
{
    return(A2mHtmlPrintFdTxt(A2M_fdhhc, txt));
}

/*NH*/
int A2mHtmlPrintTocTxt(U_ch* txt)
{
    return(A2mHtmlPrintFdTxt(A2M_fdtoc, txt));
}

/*NH*/
int A2mHtmlPrintKeyTxt(U_ch* txt)
{
    return(A2mHtmlPrintFdTxt(A2M_fdhhk, txt));
}

/*NH*/
int A2mHtmlPrintFdTxt(FILE * fd, U_ch * txt)
{
    int     i;

    if(txt == 0) return(0);
    for(i = 0 ; txt[i] ; i++) A2mHtmlPrintChar(fd, txt[i]);
    return(0);
}

/*NH*/
// prints the pending entry of the table of contents (clevel: level of the next topic)
static void A2mHtmlPrintPendingTopicCnt(int clevel)
{
    int     i;

    if(A2M_HTML_TOCLEVEL >= 0) {
        if(clevel <= A2M_HTML_TOCLEVEL &&
                A2M_HTML_TOCLEVEL >= A2M_HTML_TOCPLEVEL)  {
            fprintf(A2M_fdhhc, "<LI><OBJECT type=\"text/sitemap\">\n");
            fprintf(A2M_fdhhc, "    <param name=\"Name\" value=\"");
            fprintf(A2M_fdtoc, "<LI><DIV NOWRAP><A HREF=\"T%04d.htm\">", A2M_HTML_TOCNB); /* JMP 25-01-2004 */
            if(A2M_HTML_OEMTOANSI) SCR_AnsiToOem((U_ch *)A2M_HTML_TOCTXT.data(), (U_ch *)A2M_HTML_TOCTXT.data());
            A2mHtmlPrintCntTxt((U_ch *)A2M_HTML_TOCTXT.c_str());
            A2mHtmlPrintTocTxt((U_ch *)A2M_HTML_TOCTXT.c_str());                              /* JMP 25-01-2004 */
            if(A2M_HTML_OEMTOANSI) SCR_OemToAnsi((U_ch *)A2M_HTML_TOCTXT.data(), (U_ch *)A2M_HTML_TOCTXT.data());
            fprintf(A2M_fdhhc, "\">\n    <param name=\"Local\" value=\"");
            fprintf(A2M_fdhhc, "T%04d.htm", A2M_HTML_TOCNB);
            fprintf(A2M_fdhhc, "\">\n    <param name=\"ImageNumber\" value=\"5");
            fprintf(A2M_fdhhc, "\"></OBJECT>\n");
            fprintf(A2M_fdtoc, "</A></DIV>\n");       /* JMP 25-01-2004 */
        }
        else {
            if(A2M_HTML_TOCLEVEL < A2M_HTML_TOCPLEVEL)
                for(i = 0; i < A2M_HTML_TOCPLEVEL - A2M_HTML_TOCLEVEL; i++) {
                    fprintf(A2M_fdhhc, "</UL>\n");
                    fprintf(A2M_fdtoc, "</UL>\n");
                }

            fprintf(A2M_fdhhc, "<LI><OBJECT type=\"text/sitemap\">\n");
            fprintf(A2M_fdhhc, "    <param name=\"Name\" value=\"");
            fprintf(A2M_fdtoc, "<LI><DIV NOWRAP><A HREF=\"T%04d.htm\">", A2M_HTML_TOCNB); /* JMP 25-01-2004 */
            if(A2M_HTML_OEMTOANSI) SCR_AnsiToOem((U_ch *)A2M_HTML_TOCTXT.data(), (U_ch *)A2M_HTML_TOCTXT.data());
            A2mHtmlPrintCntTxt((U_ch *)A2M_HTML_TOCTXT.c_str());
            A2mHtmlPrintTocTxt((U_ch *)A2M_HTML_TOCTXT.c_str());
            if(A2M_HTML_OEMTOANSI) SCR_OemToAnsi((U_ch *)A2M_HTML_TOCTXT.data(), (U_ch *)A2M_HTML_TOCTXT.data());
            fprintf(A2M_fdhhc, "\">\n    <param name=\"Local\" value=\"");
            fprintf(A2M_fdhhc, "T%04d.htm", A2M_HTML_TOCNB);
            fprintf(A2M_fdhhc, "\">\n    <param name=\"ImageNumber\" value=\"5");
            fprintf(A2M_fdhhc, "\"></OBJECT>\n");
            fprintf(A2M_fdhhc, "  <UL>\n");
            fprintf(A2M_fdtoc, "</A></DIV>\n<UL>\n");

            A2M_HTML_TOCLEVEL++;
        }
    }

    A2M_HTML_TOCTXT.clear();
}

// prints the pending entry of the table of contents and keeps the topic atp as the next entry
int A2mHtmlPrintTopicCnt(A2MTOP& atp)
{
    int     clevel = atp.atp_level;

    A2mHtmlPrintPendingTopicCnt(clevel);
    A2M_HTML_TOCTXT   = atp.atp_keyws;
    if(A2M_HTML_OEMTOANSI) SCR_OemToAnsi((U_ch *)A2M_HTML_TOCTXT.data(), (U_ch *)A2M_HTML_TOCTXT.data());
    std::replace(A2M_HTML_TOCTXT.begin(), A2M_HTML_TOCTXT.end(), '"', '\'');
    A2M_HTML_TOCPLEVEL = A2M_HTML_TOCLEVEL;
    A2M_HTML_TOCLEVEL = clevel;
    A2M_HTML_TOCNB    = atp.atp_nb;
    return(0);
}

// prints the last pending entry of the table of contents
int A2mHtmlEndTopicCnt()
{
    A2mHtmlPrintPendingTopicCnt(0);
    return(0);
}

/*NH*/
int A2mHtmlPrintTopicKey(A2MTOP& atp)
{
    fprintf(A2M_fdhhk, "<LI><OBJECT type=\"text/sitemap\">\n");
    fprintf(A2M_fdhhk, "    <param name=\"Name\" value=\"");
    std::replace(atp.atp_keyws.begin(), atp.atp_keyws.end(), '"', '\'');
    A2mHtmlPrintKeyTxt((U_ch *)atp.atp_keyws.c_str());
    fprintf(A2M_fdhhk, "\">\n    <param name=\"Local\" value=\"");
    fprintf(A2M_fdhhk, "T%04d.htm", A2M_HTML_TOCNB);
    fprintf(A2M_fdhhk, "\"></OBJECT>\n");
    return(0);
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






