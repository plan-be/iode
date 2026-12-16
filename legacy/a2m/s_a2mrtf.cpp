/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"
#include "scr4/ini/s_ini.h"
#ifndef UNIX
#include <io.h>
#endif

/**
 *  @brief RTF output (ask: Windows Help files).
 */
struct A2MRTF : A2MOUTPUT
{
    FILE    *ar_fd = nullptr;       /* Output file */
    FILE    *ar_fdcnt = nullptr;    /* Table of contents (.cnt) of the help file */
    int     ar_help = 0;            /* 1 = generates a help file */
    int     ar_curfig = 1;          /* Number of the current figure */
    int     ar_topic = -1;          /* Topic of the current link, -1 if none */
    int     ar_intopic = 0;         /* 1 = start of a topic, 2 = in a topic */
    // pending entry of the table of contents
    int     ar_toclevel = -1;
    int     ar_tocplevel = -1;      /* Level of the previous entry */
    int     ar_tocnb = -1;          /* Topic number */
    std::string ar_toctxt;

    ~A2MRTF()
    {
        if(ar_fd) fclose(ar_fd);
        if(ar_fdcnt) fclose(ar_fdcnt);
    }

    int end() override;
    bool uses_topics() const override { return true; }

protected:
    int init(int ask) override;
    void print_content(A2MOBJ& ao) override;
    void print_par(A2MPAR& ap) override { write_par(ap, 0); }
    void print_tbl(A2MTBL& at) override;
    void print_topic(A2MTOP& atp) override;
    void print_page(A2MPAGE& apg) override;

private:
    void write_hpj();
    void write_pg_head_foot(const std::string& txt, int type);
    void write_topic_cnt(A2MTOP& atp);
    void write_cnt_txt(const std::string& txt);
    void write_pending_topic_cnt(int clevel);
    void write_par(A2MPAR& ap, int tbl);
    void write_par_props(A2MPAR& ap, int tbl);
    void write_txt(const std::string& txt);
    void write_str_image(A2MPAR& ap, int n);
    void write_str(A2MPAR& ap, int n);
    void write_attr(A2MPAR& ap, int n);
    void write_char(int ch);
    void write_tbl_lines(A2MTBL& at, int hbf);
    void write_cellxs(A2MTBL& at, int line, int hbf, int hline);
    void write_image(const std::string& filename, int type);
    void write_header();
    void write_styles(const A2MPPRCAT& pprs);
    void write_graph(std::unique_ptr<A2MOBJ> ao);
};

/*NH*/
std::unique_ptr<A2MOUTPUT> A2mNewRtfOutput()
{
    return std::make_unique<A2MRTF>();
}

/* ================================================================
Interpréte le contenu d'un fichier a2m et génére un fichier .rtf et
éventuellement d'autres pour obtenir un input pour la création d'un
fichier d'aide Win32.

&EN a2mfile = nom du fichier a2m à interpréter
&EN outfile = nom du fichier rtf à générer
&EN wh      = 1 pour générer un fichier d'aide, 0 pour un fichier
	      rtf normal

&RT La fonction retourne 0 si le processus s'est bien déroulé, -1 sinon.

La syntaxe des fichiers a2m est décrite dans un chapitre spécifique.

&TI Fichier a2m.ini
---------------
Le fichier a2m.ini (ou un autre) contient des paramétres pour
l'impression et la lecture du fichier a2m. Pour que ces paramétres
soient pris en compte par le programme A2mToRtf(), il faut appeler la
fonction A2mRtfReadIni(filename) avant de lancer la fonction
d'interprétation et d'impression.

&CO
    #include <s_a2m.h>

    A2mRtfReadIni("myfile.ini");
    A2mToRtf("myfile", "test.rtf", 1);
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
Ces variables sont définies dans la section [RTF] du fichier .ini.

&EN int A2M_FONTSIZE = taille par défaut des caractéres dans les
    paragraphes (10 pts par défaut)
&EN int A2M_FONTFAMILY = police de caractére par défaut ('H', 'T' ou 'C')
&EN int A2M_FONTINCR = incrément de taille de caractéres (2 par défaut)
&EN int A2M_TFONTSIZE = taille par défaut des caractéres dans les
    tableaux (8 pts par défaut)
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

&EN int A2M_RTF_TCOLOR = 1 (dft) pour impression en couleur des
    tableaux, 0 en B/W
&EN int A2M_RTF_TBORDER = épaisseur des cadres des tableaux (1 par dft)
&EN std::string A2M_RTF_TITLE = titre du fichier d'aide (si wh == 1)
&EN std::string A2M_RTF_COPYRIGHT = texte du Copyright de l'aide (si wh == 1)
&EN int A2M_RTF_TCOL1 = largeur de la colonne 1 des tableaux en mm
	(dft 60)
&EN int A2M_RTF_TCOLN = largeur des autres colonnes des tableaux en mm
	(dft 15)
&EN int A2M_RTF_HLINES = 1 pour des lignes horizontales dans les
    tableaux (dft 0)

&EN int A2M_RTF_VLINES = 1 pour des lignes verticales dans les tableaux
    (dft 0) ;

&NO Certains paramétres ne sont pas gérés par le compilateur d'aide
    de Windows 95, notamment dans les attributs des tableaux.

&TI Générer une aide Windows 95
---------------------------
Si on souhaite générer une aide sous Windows 95, les fichiers suivants
sont générés par le programme A2mToRtf() :

&EN .rtf = fichier contenant le texte de l'aide
&EN .cnt = fichier contenant la structure de l'aide (table des matiéres)
&EN .hpj = fichier contenant les paramétres de génération

Pour construire le fichier d'aide, il faut disposer du compilateur
d'aide de Microsot : hcw.exe. Le processus se déroule comme suit :

&EN créer le ou les fichiers a2m
&EN contruire l'aide :
&CO
    A2mToRtf("myfile.a2m", "myhelp.rtf", 1)
&TX
&EN compiler :
&CO
    hcw /A/C myhelp
&TX
&EN tester :
&CO
    winhelp myhelp
&TX

&RT
&EN 0 en cas de succés
&EN -1 si le fichier ne peut étre ouvert
&EN -2 si les fichiers output n'ont pé étre créés

&SA A2mRtfReadIni(), A2mToRtf(), A2mToMif(), A2mToHtml(), A2mPrintError()
==================================================================== */

int A2mToRtf(const std::string& a2mfile, const std::string& outfile, int wh)
{
    A2MRTF  out;

    return A2mConvert(a2mfile, out, outfile, wh);
}

/*NH*/
int A2MRTF::init(int ask)
{
    ar_help = ask;

    ar_fd = fopen(A2mChangeExt(ou_outfile, "tmp").c_str(), "w+");
    if(ar_fd == 0) return(-2);

    if(ar_help == 0) return(0);
    ar_fdcnt = fopen(A2mChangeExt(ou_outfile, "cnt").c_str(), "w+");
    if(ar_fdcnt == 0) {
	fclose(ar_fd);
	ar_fd = nullptr;
	std::remove(A2mChangeExt(ou_outfile, "tmp").c_str());
	return(-2);
	}
    fprintf(ar_fdcnt, ":Base %s\n", A2mChangeExt(ou_outfile, "hlp").c_str());
    if(!A2M_RTF_TITLE.empty()) fprintf(ar_fdcnt, ":Title %s\n", A2M_RTF_TITLE.c_str());
    return(0);
}

/*NH*/
int A2MRTF::end()
{
    int     rc = 0;

    fclose(ar_fd);
    ar_fd = fopen(ou_outfile.c_str(), "w+");
    if(ar_fd == 0) {
	// the help files (.cnt) are still closed below
	rc = -2;
	goto help;
	}

    write_header();
    write_styles(*ou_pprs);
    A2mFrCatFile(ar_fd, ou_outfile, "tmp");
    fprintf(ar_fd, "\n}\n");
    fclose(ar_fd);
    ar_fd = nullptr;

help:
    std::remove(A2mChangeExt(ou_outfile, "tmp").c_str());
    if(ar_help) {
	write_pending_topic_cnt(0);     // last entry
	fclose(ar_fdcnt);
	ar_fdcnt = nullptr;
	if(rc == 0) write_hpj();
	}
    ar_toctxt.clear();
    return(rc);
}

/*NH JMP 30-08-11 */
void A2MRTF::write_pg_head_foot(const std::string& txt, int type)
{
    std::string buf = txt.substr(0, 512);

    const std::string page = "{\\field{\\fldinst page}}";
    for(size_t pos = buf.find("%d"); pos != std::string::npos; pos = buf.find("%d", pos + page.size()))
        buf.replace(pos, 2, page);
    if(type) fprintf(ar_fd, "{\\footer{\\pard\\plain \\s1\\sb60\\sa60\\f2\\fs18\\qc %s \\par}}\n", buf.c_str());
    else     fprintf(ar_fd, "{\\header{\\pard\\plain \\s2\\sb60\\sa60\\f2\\fs18\\qc %s \\par}}\n", buf.c_str());
}


/*NH*/
void A2MRTF::print_content(A2MOBJ& ao)
{
    if(A2M_PGHEAD) write_pg_head_foot(*A2M_PGHEAD, 0);
    if(A2M_PGFOOT) write_pg_head_foot(*A2M_PGFOOT, 1);
    A2M_PGHEAD.reset();
    A2M_PGFOOT.reset();

    // graph: printed by the GDI output, which takes the object
    if(ao.ao_type == A2M_GRF) write_graph(std::make_unique<A2MOBJ>(std::move(ao)));
    else A2MOUTPUT::print_content(ao);
}


/*NH*/
void A2MRTF::write_hpj()
{
    ar_fd = fopen(A2mChangeExt(ou_outfile, "hpj").c_str(), "w+");
    if(ar_fd == 0) return;

    fprintf(ar_fd, "[OPTIONS]\n");
    if(!A2M_RTF_TITLE.empty()) fprintf(ar_fd, "TITLE=%s\n", A2M_RTF_TITLE.c_str());
    fprintf(ar_fd, "COMPRESS=%s\n", A2M_RTF_COMPRESS ? "True" : "False");
    fprintf(ar_fd, "CNT=%s\n", A2mChangeExt(ou_outfile, "cnt").c_str());
    if(!A2M_RTF_COPYRIGHT.empty())
	fprintf(ar_fd, "COPYRIGHT=%s\n", A2M_RTF_COPYRIGHT.c_str());
    fprintf(ar_fd, "CONTENTS=T0000\n");
    fprintf(ar_fd, "CITATION=Created by SCR4/AL1 Help Tools\n");
    fprintf(ar_fd, "ERRORLOG=tmp.log\n");
    fprintf(ar_fd, ";FTS=0x1F\n");
    fprintf(ar_fd, "OLDKEYPHRASE=No\n");
    fprintf(ar_fd, "WARNING=1\n");
    fprintf(ar_fd, "\n[FILES]\n");
    fprintf(ar_fd, "%s\n", ou_outfile.c_str());

    fprintf(ar_fd, "\n[BITMAPS]\n\n");

    fprintf(ar_fd, "\n[CONFIG]\n");
    fprintf(ar_fd, "BrowseButtons()\n");

    fclose(ar_fd);
    ar_fd = nullptr;
}

/*NH*/
void A2MRTF::print_topic(A2MTOP& atp)
{
    if(ar_help == 0) return;

    if(ar_intopic) fprintf(ar_fd, "\\page\n");
    ar_intopic = 1;

    fprintf(ar_fd, "#{\\footnote T%04d}\n", atp.atp_nb);
    fprintf(ar_fd, "${\\footnote ");
    write_txt(atp.atp_keyws);
    fprintf(ar_fd, "}\n");
    fprintf(ar_fd, "K{\\footnote ");
    write_txt(atp.atp_keyws);
    fprintf(ar_fd, "}\n");
    fprintf(ar_fd, "+{\\footnote T%04d}\n", atp.atp_nb + 1);

    write_topic_cnt(atp);
}

/*NH*/
void A2MRTF::write_cnt_txt(const std::string& txt)
{
    int     i;

    for(i = 0 ; txt[i] ; i++) {
	if(txt[i] == '=') fprintf(ar_fdcnt, "\\=");
	else              fprintf(ar_fdcnt, "%c", txt[i]);
	}
}

/*NH*/
// prints the pending entry of the table of contents (clevel: level of the next topic)
void A2MRTF::write_pending_topic_cnt(int clevel)
{
    if(ar_toclevel >= 0) {
	if(clevel <= ar_toclevel &&
	   ar_toclevel >= ar_tocplevel)  {
	    fprintf(ar_fdcnt, "%d ", ar_toclevel + 1);
	    write_cnt_txt(ar_toctxt);
	    fprintf(ar_fdcnt, "=T%04d\n", ar_tocnb);
	    }
	else {
	    fprintf(ar_fdcnt, "%d ", ar_toclevel + 1);
	    write_cnt_txt(ar_toctxt);
	    fprintf(ar_fdcnt, "\n");
	    fprintf(ar_fdcnt, "%d ", ar_toclevel + 2);
	    write_cnt_txt(ar_toctxt);
	    fprintf(ar_fdcnt, "=T%04d\n", ar_tocnb);
	    ar_toclevel++;
	    }
	}

    ar_toctxt.clear();
}

// prints the pending entry of the table of contents and keeps the topic atp as the next entry
void A2MRTF::write_topic_cnt(A2MTOP& atp)
{
    int     clevel = atp.atp_level;

    write_pending_topic_cnt(clevel);
    ar_toctxt   = atp.atp_keyws;
    SCR_OemToAnsi((U_ch *)ar_toctxt.data(), (U_ch *)ar_toctxt.data());
    ar_tocplevel = ar_toclevel;
    ar_toclevel = clevel;
    ar_tocnb    = atp.atp_nb;
}

/*NH*/
void A2MRTF::write_par(A2MPAR& ap, int tbl)
{
    int     i, curimg;

    if(ap.ap_strs.no_line()) return;
    write_par_props(ap, tbl);

    curimg = ar_curfig;
    for(i = 0 ; i < ap.ap_strs.size() ; i++) write_str(ap, i);
    ar_curfig = curimg;
    for(i = 0 ; i < ap.ap_strs.size() ; i++) write_str_image(ap, i);

    if(ar_help && ar_topic >= 0) {
	fprintf(ar_fd, "}{\\v T%04d}", ar_topic);
	ar_topic = -1;
	}

    if(tbl == 0) fprintf(ar_fd, "\\par\n");
}

/*NH JMP 30-08-11 */
void A2MRTF::print_page(A2MPAGE& apg)
{
    if(!ar_help) {
	fprintf(ar_fd, "{\\page}\n");
	}
}

/*NH*/
void A2MRTF::write_par_props(A2MPAR& ap, int tbl)
{
    A2MPPR  *pp = &(ap.ap_ppr);
    int     parnb;

    ap.set_ppr();

    parnb = 1 + (ap.ap_pprs ? ap.ap_pprs->find(ap.ap_tag) : -1);
    if(parnb <= 0) parnb = 1;
    fprintf(ar_fd, "\\pard\\plain\\s%d ", parnb);
    if(tbl) {
	fprintf(ar_fd, "\\intbl ");
	if(ar_help) {
	    if(A2M_RTF_HLINES &&A2M_RTF_VLINES)
		fprintf(ar_fd, "\\brdrl\\brdrr\\brdrt\\brdrb ");
	    }
	else {
	    if(A2M_RTF_HLINES) fprintf(ar_fd, "\\clbrdrl\\clbrdrr ");
	    }
	}
    if(ar_help == 0 && pp->pp_keepwn) fprintf(ar_fd, "\\keepn ");
    if(ar_help == 0 && pp->pp_newpage) fprintf(ar_fd, "\\pagebb ");
    if(ar_intopic == 1) {
	fprintf(ar_fd, "\\keepn ");
	ar_intopic = 2;
	}

    if(pp->pp_html)    fprintf(ar_fd, "\\level%d ", pp->pp_html);
    if(pp->pp_just)    fprintf(ar_fd, "\\q%c ", "lcrrj"[pp->pp_just]);
    if(pp->pp_spaceb)  fprintf(ar_fd, "\\sb%d ", 20 * pp->pp_spaceb);
    if(pp->pp_spacea)  fprintf(ar_fd, "\\sa%d ", 20 * pp->pp_spacea);
    if(pp->pp_lmarg)   fprintf(ar_fd, "\\li%d ", 20 * pp->pp_lmarg);
    if(pp->pp_fnt.af_family == 'C') fprintf(ar_fd, "\\keep ");
    if(pp->pp_bullet)  {
	if(ar_help)     fprintf(ar_fd, "\\fi-160\\tx%d \\{bmc onestep.bmp\\}\\tab ", 20 * pp->pp_lmarg);
	else if(A2M_NUMBERS) fprintf(ar_fd, "\\fi-160\\tx%d -\\tab ", 20 * pp->pp_lmarg);
	}
}

/*NH*/
void A2MRTF::write_txt(const std::string& txt)
{
    for(U_ch c : txt) write_char(c);
}

/*NH*/
void A2MRTF::write_str(A2MPAR& ap, int n)
{
    A2MSTR  *as = &ap.ap_strs[n];
    char    buf[65];

    if(A2M_NUMBERS && n == 0 && ap.ap_ppr.pp_number >= 1) {
	std::string num;
	A2mCalcNumbering(ap.ap_ppr.pp_number - 1, num);
	fprintf(ar_fd, "{");
	write_attr(ap, n);
	write_txt(num);
	fprintf(ar_fd, "}");
	}

    switch(as->as_type) {
	case A2M_TEXT   :
		fprintf(ar_fd, "{");
		write_attr(ap, n);
		write_txt(as->as_txt);
		fprintf(ar_fd, "}");
		break;
	case A2M_IMAGEFR :
	case A2M_IMAGER :
		fprintf(ar_fd, "{");
		sprintf(buf, "Figure %d", ar_curfig);
		write_attr(ap, n);
		write_txt(buf);
		fprintf(ar_fd, "}");
		break;
	case A2M_IMAGEF :
	case A2M_IMAGE  :
		ar_curfig++;
		break;
	case A2M_NEWLINE: fprintf(ar_fd, "\\line "); break;
	case A2M_TAB    : fprintf(ar_fd, "\\tab "); break;
	case A2M_BHREF  : fprintf(ar_fd, "%s", as->as_txt.c_str()); return;
	case A2M_TOPIC  :
			if(ar_help) {
			    fprintf(ar_fd, "{\\uldb ");
			    ar_topic = atoi(as->as_txt.c_str());
			    }
			else
			    fprintf(ar_fd, "\\ul ");
			break;
	case A2M_ETOPIC :
			if(ar_help) {
			    fprintf(ar_fd, "}{\\v T%04d}", ar_topic);
			    ar_topic = -1;
			    }
			else
			    fprintf(ar_fd, "\\ul0 ");
			break;
	}
}

/*NH*/
void A2MRTF::write_str_image(A2MPAR& ap, int n)
{
    A2MSTR  *as = &ap.ap_strs[n];

    switch(as->as_type) {
	case A2M_IMAGEFR :
	case A2M_IMAGER :
	case A2M_IMAGEF :
	case A2M_IMAGE  :
		if(as->as_type == A2M_IMAGER || as->as_type == A2M_IMAGEFR) /* JMP 17-04-00 */
		    fprintf(ar_fd, "{\\line {\\f1\\fs24\\b Figure %d}\\line} ", ar_curfig);
		write_image(as->as_txt, as->as_type);
		ar_curfig++;
		break;
	}
}

/*NH*/
void A2MRTF::write_attr(A2MPAR& ap, int n)
{
    A2MFNT  fnt;

    ap.set_font(ap.ap_strs[n], fnt);

    fprintf(ar_fd, "\\fs%d", fnt.af_size * 2);
    fprintf(ar_fd, "\\cf%d", fnt.af_color);
    if(fnt.af_underline) fprintf(ar_fd, "\\ul");
    if(fnt.af_bold)      fprintf(ar_fd, "\\b");
    if(fnt.af_italic)    fprintf(ar_fd, "\\i");
    if(fnt.af_strike)    fprintf(ar_fd, "\\strike");
    if(fnt.af_family == 'C') fprintf(ar_fd, "\\f0");
    else if(fnt.af_family == 'T') fprintf(ar_fd, "\\f1");
    else                          fprintf(ar_fd, "\\f2");
    fprintf(ar_fd, " ");
}

/*NH*/
void A2MRTF::write_char(int ch)
{

    if(A2M_RTF_OEMTOANSI) /* JMP 12-04-07 */
	ch = SCR_OemToAnsiChar(ch);

    if(ch == '\\' || ch == '{' || ch == '}' || ch >= 128 || ch < ' ')
	fprintf(ar_fd, "\\'%02x", ch);
    else
	fprintf(ar_fd, "%c", ch);
}

/*NH*/
void A2MRTF::print_tbl(A2MTBL& at)
{
    if(at.at_title) write_par(*at.at_title, 0);

    write_tbl_lines(at, 0);
    write_tbl_lines(at, 1);
    write_tbl_lines(at, 2);

    if(at.at_footnote) write_par(*at.at_footnote, 0);
}

/*NH*/
void A2MRTF::write_tbl_lines(A2MTBL& at, int hbf)
{
    A2MTC   *tc;
    int     i, j, line = 0;

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_hbf != hbf) continue;
	if(at.at_tls[i].atl_type) {
	    line = 1;
	    continue;
	    }
	fprintf(ar_fd, "\\trowd\\trgaph0");
	if(ar_help) fprintf(ar_fd, "\\trqc");
	write_cellxs(at, i, hbf, line);
	if(line) fprintf(ar_fd, "\\trbrdrb ");
	for(j = 0 ; j < at.at_nc ; j++) {
	    tc = &at.at_tls[i].atl_tcs[j];
	    if(tc->atc_par) write_par(*tc->atc_par, 1);
	    if(line && ar_help) fprintf(ar_fd, "\\brdrt");
	    if(tc->atc_center == 5)                           /* JMP 28-01-99 */
		tc->atc_center = tc->atc_par->ap_ppr.pp_just; /* JMP 28-01-99 */
	    fprintf(ar_fd, "\\q%c\\cell\n", "lcrrl"[tc->atc_center % 6]);
	    j += tc->atc_ncells - 1;
	    }
	fprintf(ar_fd, "\\row\n");
	line = 0;
	}
}

/*NH*/
static int A2mRtfCalcFirstLine(A2MTBL& at, int hbf)
{
    int     i;

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_hbf != hbf) continue;
	if(at.at_tls[i].atl_type) continue;
	return(i);
	}
    return(-1);
}

/*NH*/
static int A2mRtfCalcLastLine(A2MTBL& at, int hbf)
{
    int     i, last = -1;

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_hbf != hbf) continue;
	if(at.at_tls[i].atl_type) continue;
	last = i;
	}
    return(last);
}

/*NH*/
void A2MRTF::write_cellxs(A2MTBL& at, int line, int hbf, int hline)
{
    A2MTC   *tc;
    int     i, k, fl, ll;
    long    pos, nc;

    tc = at.at_tls[line].atl_tcs.data();
    nc = tc->atc_ncells;
    if(!at.at_widths.empty()) {
	pos = 1440.0 * at.at_widths[0] / 2.54;
	for(k = 1 ; k < nc ; k++)
	    pos += (long) (1440.0 * at.at_widths[k] / 2.54);
	}
    else {
	pos = (14400L * (long)A2M_RTF_TCOL1) / 254L;
	pos += (long) (((nc - 1) * 14400L * (long)A2M_RTF_TCOLN) / 254L);
	}
    fl = A2mRtfCalcFirstLine(at, hbf);
    ll = A2mRtfCalcLastLine(at, hbf);

    if(ar_help == 0) {
	fprintf(ar_fd, "\\brdrth\\clbrdrl");
	if(nc >= at.at_nc) fprintf(ar_fd, "\\clbrdrr");
	if(hline || fl == line)      fprintf(ar_fd, "\\clbrdrt");
	if(ll == line)      fprintf(ar_fd, "\\clbrdrb");
	}
    fprintf(ar_fd, "\\cellx%ld", pos);

    for(i = nc ; i < at.at_nc ; i++) {
	tc = &at.at_tls[line].atl_tcs[i];
	nc = tc->atc_ncells;
	if(!at.at_widths.empty())
	    for(k = 0 ; k < nc ; k++)
		pos += (long) (1440.0 * at.at_widths[k + i] / 2.54);
	else
	    pos += (nc * 14400L * (long)A2M_RTF_TCOLN) / 254L;

	if(ar_help == 0) {
	    if(i + nc >= at.at_nc) fprintf(ar_fd, "\\brdrth\\clbrdrr\\clbrdrl");  /* JMP 05-01-02 */
	    if(hline || fl == line)          fprintf(ar_fd, "\\clbrdrt");
	    if(ll == line)          fprintf(ar_fd, "\\clbrdrb");
	    }
	fprintf(ar_fd, "\\cellx%ld", pos);
	i += nc - 1;
	}

    fprintf(ar_fd, "\n");
}

/*NH*/
// prints the graph ao as a WMF picture (Windows only) and frees it
void A2MRTF::write_graph(std::unique_ptr<A2MOBJ> ao)
{
#if defined(SCRW32) || defined (DOSW32)
#ifndef NOEMF // Suppression des EMF/WMF pour iodew
    A2MGRF  *ag = ao->get<A2MGRF>();
    int     w = ag->ag_size[0] * 1000.0,
            h = ag->ag_size[1] * 1000.0;
    std::unique_ptr<A2MOUTPUT> wmf = A2mNewGdiWMFOutput(ag->ag_size[0] * 10, ag->ag_size[1] * 10);

    if(wmf->begin("_scr4.wmf", 0, ou_pprs)) return;
    wmf->add_obj(std::move(ao));
    wmf->end();

    fprintf(ar_fd, "\n{{\\pict\\wmetafile8\\picw%d\\pich%d\n", w, h);
    SCR_dumphexfd("_scr4.wmf", ar_fd, 1);
    fprintf(ar_fd, "}\n\\par}\n");
    std::remove("_scr4.wmf");
#endif
#endif
}

/*NH*/
void A2MRTF::write_image(const std::string& filename, int type)
{
    std::string buf = filename;

    if(A2M_RTF_GIFTOBMP && U_index((U_ch *)buf.c_str(), (U_ch *)".gif") > 0)
	buf = A2mChangeExt(filename, "bmp");
    if(A2M_RTF_GIFTOPNG && U_index((U_ch *)buf.c_str(), (U_ch *)".gif") > 0) /* JMP 23-08-2015 */
	buf = A2mChangeExt(filename, "png");        /* JMP 23-08-2015 */

    SCR_std_filename((U_ch *)buf.data());              /* JMP 25-05-99 */
    // each backslash is doubled twice (2 x SCR_replace("\\", "\\\\"), JMP 25-05-99)
    std::string esc;
    for(char c : buf) {
        if(c == '\\') esc += "\\\\\\\\";
        else          esc += c;
    }
    if(ar_help == 0)
	fprintf(ar_fd, "{\\field{\\*\\fldinst {INCLUDEPICTURE \"%s\" \\\\* MERGEFORMAT \\\\d }}}\n", esc.c_str()); /* JMP 23-10-97 */
    else
	fprintf(ar_fd, "{\\{bmc %s\\}}", esc.c_str()); /* JMP 23-10-97 */
}

/*NH*/
void A2MRTF::write_header()
{
    fprintf(ar_fd, "{\\rtf1\\ansi\n");
    fprintf(ar_fd, "{\\info{\\comment Generated by SCR4_A2R (SCR4/AL1)}}\n");
    fprintf(ar_fd, "\\deff1\n");
    fprintf(ar_fd, "{\\fonttbl\n");
    fprintf(ar_fd, "{\\f0\\fmodern Courier New;}\n");
    fprintf(ar_fd, "{\\f1\\froman Times New Roman;}\n");
    fprintf(ar_fd, "{\\f2\\fswiss Arial;}\n");
    fprintf(ar_fd, "{\\f3\\fdecor Symbol;}\n");
    fprintf(ar_fd, "}\n");
    fprintf(ar_fd, "{\\colortbl ;\n");
    fprintf(ar_fd, "\\red255\\green255\\blue255;\n");
    fprintf(ar_fd, "\\red255\\green0\\blue0;\n");
    fprintf(ar_fd, "\\red0\\green127\\blue0;\n");
    fprintf(ar_fd, "\\red0\\green0\\blue255;\n");
    fprintf(ar_fd, "\\red0\\green255\\blue255;\n");
    fprintf(ar_fd, "\\red255\\green0\\blue255;\n");
    fprintf(ar_fd, "\\red255\\green255\\blue0;\n");
    fprintf(ar_fd, "}\n");
}

/*NH*/
void A2MRTF::write_styles(const A2MPPRCAT& pprs)
{
    const A2MPPR  *pp;
    const A2MFNT  *fnt;
    int     i, f;

    fprintf(ar_fd, "{\\stylesheet\n");
    fprintf(ar_fd, "{\\s244 \\f2\\fs16\\up6\\lang1036 \\sbasedon0\\snext0 footnote reference;}\n");
    fprintf(ar_fd, "{\\s245 \\f2\\fs20\\lang1036 \\sbasedon0\\snext245 footnote text;}\n");
    fprintf(ar_fd, "{\\s254\\sb240 \\b\\f2\\ul\\lang1036 \\sbasedon0\\snext0 heading 1;}\n");
    fprintf(ar_fd, "{\\f2\\fs20\\lang1036 \\snext0 Normal;}\n");

    for(i = 0; i < pprs.size() ; i++) {
	pp = &pprs[i];
	fnt = &(pp->pp_fnt);
	fprintf(ar_fd, "{\\s%d", i + 1);
	switch(fnt->af_family) {
	    case 'A' : f = 2; break;
	    case 'H' : f = 2; break;
	    case 'T' : f = 1; break;
	    default  : f = 0; break;
	    }
	fprintf(ar_fd, "\\f%d\\fs%d", f, 2 * fnt->af_size);
	fprintf(ar_fd, "\\li%d\\sb%d\\sa%d\\sbasedon0",
		pp->pp_lmarg * 20, pp->pp_spaceb * 20, pp->pp_spacea * 20);
	if(pp->pp_bullet)  fprintf(ar_fd, "\\fi-160\\tx%d", 20 * pp->pp_lmarg);
	if(pp->pp_html)    fprintf(ar_fd, "\\level%d ", pp->pp_html);
	if(pp->pp_just)    fprintf(ar_fd, "\\q%c ", "lcrrj"[pp->pp_just]);
	if(pp->pp_keepwn)  fprintf(ar_fd, "\\keepn ");
	if(pp->pp_newpage) fprintf(ar_fd, "\\pagebb ");

	if(fnt->af_color) fprintf(ar_fd, "\\cf%d", fnt->af_color);
	if(fnt->af_bold)  fprintf(ar_fd, "\\b ");
	if(fnt->af_underline) fprintf(ar_fd, "\\ul ");
	if(fnt->af_italic) fprintf(ar_fd, "\\i ");

	fprintf(ar_fd, "\\snext%d %s;}\n", i, pp->pp_tag.c_str());
	}
    fprintf(ar_fd, "}\n");
}

/* ================================================================
Fixe la valeur des variables globales avant l'interpétation d'un fichier
a2m et la génération d'un fichier rtf en se basant sur les définitions du
fichier .ini associé.

Les sections [A2M] et [RTF] du fichier .ini sont interprétées.

&EN filename = nom du fichier .ini

La syntaxe des fichiers a2m est décrite dans un chapitre spécifique.

&TI Fichier a2m.ini
---------------
Le fichier a2m.ini (ou un autre) contient des paramétres pour
la lecture du fichier a2m etla génration du fichier rtf. Pour que ces
paramétres soient pris en compte par le programme A2mToRtf(), il faut
appeler la fonction A2mRtfReadIni(filename) avant de lancer la fonction
d'interprétation et d'impression.

&CO
    #include <s_a2m.h>

    A2mRtfReadIni("myfile.ini");
    A2mToRtf("myfile.a2m", "myfile.rtf", 0);
&TX

&SA A2mToGdi(), A2mToRtf(), A2mToMif(), A2mToHtml(), A2mPrintError()
==================================================================== */

int A2mRtfReadIni(const std::string& filename)
{
    U_ch    buf[256];

    A2mReadA2mIni(filename);
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TITLE", buf, 255) == 0) {
	SCR_OemToAnsi(buf, buf);
	A2M_RTF_TITLE = (char *)buf;
	}
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"COPYRIGHT", buf, 255) == 0) {
	SCR_OemToAnsi(buf, buf);
	A2M_RTF_COPYRIGHT = (char *)buf;
	}

    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"FONTFAMILY", buf, 255) == 0)
	A2M_FONTFAMILY = buf[0];

    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"FONTSIZE",       &A2M_FONTSIZE);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"FONTINCR",       &A2M_FONTINCR);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TABLEFONTSIZE",  &A2M_TFONTSIZE);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"NUMBERING",      &A2M_NUMBERS);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TABLECOLOR",     &A2M_RTF_TCOLOR);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TABLECOL1",      &A2M_RTF_TCOL1);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TABLECOLN",      &A2M_RTF_TCOLN);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TABLESPLIT",     &A2M_RTF_TSPLIT);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TABLEWIDTH",     &A2M_RTF_TWIDTH);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TABLEBORDER",    &A2M_RTF_TBORDER);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TABLEHLINES",    &A2M_RTF_HLINES);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TABLEVLINES",    &A2M_RTF_VLINES);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"TOC",            &A2M_RTF_TOC);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"RTF", (U_ch *)"COMPRESS",       &A2M_RTF_COMPRESS);
    return(0);
}
