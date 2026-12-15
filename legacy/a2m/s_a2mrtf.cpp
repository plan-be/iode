/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"
#include "scr4/ini/s_ini.h"
#ifndef UNIX
#include <io.h>
#endif

FILE    *A2M_fdrtf, *A2M_fdcnt;
int     A2M_RTF_INTOPIC = 0, A2M_RTF_CURFIG = 1;

/********* A2M.INI DEFAULT VALUES PARMS *****************/

/* Public */

/* Private */
int     A2M_RTF_TOPIC = -1, A2M_RTF_HELP = 0, A2M_RTF_LEVEL = 0;
int     A2M_RTF_TOCLEVEL, A2M_RTF_TOCPLEVEL, A2M_RTF_TOCNB;
U_ch    *A2M_RTF_TOCTXT;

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
    std::unique_ptr<A2MFILE> af;
    std::unique_ptr<A2MOBJ> ao;   // read_obj() result, moved to the *PrintObj() function
    int     rc;

    A2mReadTopics(a2mfile);  /* JMP 17-05-99 */
    af = std::make_unique<A2MFILE>(a2mfile, 0);
    if(!af->is_open()) {
	A2mFreeTopics();  /* JMP 24-05-99 */
	return(-1);
	}

    if(A2mRtfInit(outfile, wh)) {
	af.reset();
	A2mFreeTopics();  /* JMP 24-05-99 */
	return(-2);
	}

    while(1) {
	ao = af->read_obj();
	if(ao == 0) break;
	A2mRtfPrintObj(std::move(ao));
	}

    A2mFreeTopics();  /* JMP 24-05-99 */
    rc = A2mRtfEnd(outfile, *af->af_pprs);
    af.reset(); /* JMP 12-04-07 : déplacé pour avoir le catalogue sinon free avant dump */
    return(rc);
}

/*NH*/
int A2mRtfInit(const std::string& outfile, int wh)
{
    char        buf[256];
    extern int  A2M_CUROBJ;

    A2M_RTF_HELP = wh;
    A2M_RTF_TOCPLEVEL = A2M_RTF_TOCLEVEL = A2M_RTF_TOCNB = -1;
    A2M_RTF_TOCTXT = 0;
    A2M_CUROBJ = 1;
    A2M_RTF_CURFIG = 1;
    A2M_RTF_INTOPIC = 0;

    SCR_change_ext(buf, (char *)outfile.c_str(), "tmp");
    A2M_fdrtf = fopen(buf, "w+");
    if(A2M_fdrtf == 0) return(-2);

    if(A2M_RTF_HELP == 0) return(0);
    SCR_change_ext(buf, (char *)outfile.c_str(), "cnt");
    A2M_fdcnt = fopen(buf, "w+");
    if(A2M_fdcnt == 0) {
	fclose(A2M_fdrtf);
	return(-2);
	}
    SCR_change_ext(buf, (char *)outfile.c_str(), "hlp");
    fprintf(A2M_fdcnt, ":Base %s\n", buf);
    if(!A2M_RTF_TITLE.empty()) fprintf(A2M_fdcnt, ":Title %s\n", A2M_RTF_TITLE.c_str());
    return(0);
}

/*NH*/
int A2mRtfEnd(const std::string& outfile, const A2MPPRCAT& pprs)
{
    char    buf[256];

    fclose(A2M_fdrtf);
    A2M_fdrtf = fopen(outfile.c_str(), "w+");
    if(A2M_fdrtf == 0) return(-2);

    A2mRtfHeader();
    A2mRtfStyles(pprs);
    A2mFrCatFile(A2M_fdrtf, outfile, "tmp");
    fprintf(A2M_fdrtf, "\n}\n");
    fclose(A2M_fdrtf);
    A2M_fdrtf = 0;
    SCR_change_ext(buf, (char *)outfile.c_str(), "tmp");
#ifdef __GNUC__
    unlink(buf);
#else
    _unlink(buf);
#endif

    if(A2M_RTF_HELP) {
	A2mRtfEndTopicCnt();
	fclose(A2M_fdcnt);
	A2M_fdcnt = 0;
	A2mRtfHpj(outfile);
	}
    return(0);
}

/*NH JMP 30-08-11 */
void A2mRtfPrintPgHeadFoot(const std::string& txt, int type)
{
    std::string buf = txt.substr(0, 512);

    const std::string page = "{\\field{\\fldinst page}}";
    for(size_t pos = buf.find("%d"); pos != std::string::npos; pos = buf.find("%d", pos + page.size()))
        buf.replace(pos, 2, page);
    if(type) fprintf(A2M_fdrtf, "{\\footer{\\pard\\plain \\s1\\sb60\\sa60\\f2\\fs18\\qc %s \\par}}\n", buf.c_str());
    else     fprintf(A2M_fdrtf, "{\\header{\\pard\\plain \\s2\\sb60\\sa60\\f2\\fs18\\qc %s \\par}}\n", buf.c_str());
}


/*NH*/
// prints the object ao and frees it
int A2mRtfPrintObj(std::unique_ptr<A2MOBJ> ao)
{
    char        msg[80];
    extern int  A2M_CUROBJ;

    sprintf(msg, "Printing Object %d", A2M_CUROBJ++);
    A2mMessage(msg);
    if(A2M_PGHEAD) A2mRtfPrintPgHeadFoot(*A2M_PGHEAD, 0);
    if(A2M_PGFOOT) A2mRtfPrintPgHeadFoot(*A2M_PGFOOT, 1);
    A2M_PGHEAD.reset();
    A2M_PGFOOT.reset();
    
    if(ao->ao_type == A2M_PAR) {
        A2mRtfPrintPar(*ao->get<A2MPAR>(), 0);
        return(0);
	}

    if(ao->ao_type == A2M_TOPIC) {
        A2mRtfPrintTopic(*ao->get<A2MTOP>());
        return(0);
	}

    if(ao->ao_type == A2M_TBL) {
        A2mRtfPrintTbl(*ao->get<A2MTBL>());
        return(0);
	}

    if(ao->ao_type == A2M_GRF) {
        A2mRtfPrintGrf(std::move(ao));
        return(0);
	}

    if(ao->ao_type == A2M_PAGE) {
        A2mRtfPrintPage(*ao->get<A2MPAGE>(), 0);
        return(0);
	}
    return(0);
}


/*NH*/
int A2mRtfHpj(const std::string& outfile)
{
    char    buf[256];

    SCR_change_ext(buf, (char *)outfile.c_str(), "hpj");
    A2M_fdrtf = fopen(buf, "w+");
    if(A2M_fdrtf == 0) return(0);

    fprintf(A2M_fdrtf, "[OPTIONS]\n");
    if(!A2M_RTF_TITLE.empty()) fprintf(A2M_fdrtf, "TITLE=%s\n", A2M_RTF_TITLE.c_str());
    fprintf(A2M_fdrtf, "COMPRESS=%s\n", A2M_RTF_COMPRESS ? "True" : "False");
    SCR_change_ext(buf, (char *)outfile.c_str(), "cnt");
    fprintf(A2M_fdrtf, "CNT=%s\n", buf);
    if(!A2M_RTF_COPYRIGHT.empty())
	fprintf(A2M_fdrtf, "COPYRIGHT=%s\n", A2M_RTF_COPYRIGHT.c_str());
    fprintf(A2M_fdrtf, "CONTENTS=T0000\n");
    fprintf(A2M_fdrtf, "CITATION=Created by SCR4/AL1 Help Tools\n");
    fprintf(A2M_fdrtf, "ERRORLOG=tmp.log\n");
    fprintf(A2M_fdrtf, ";FTS=0x1F\n");
    fprintf(A2M_fdrtf, "OLDKEYPHRASE=No\n");
    fprintf(A2M_fdrtf, "WARNING=1\n");
    fprintf(A2M_fdrtf, "\n[FILES]\n");
    fprintf(A2M_fdrtf, "%s\n", outfile.c_str());

    fprintf(A2M_fdrtf, "\n[BITMAPS]\n\n");

    fprintf(A2M_fdrtf, "\n[CONFIG]\n");
    fprintf(A2M_fdrtf, "BrowseButtons()\n");

    fclose(A2M_fdrtf);
    return(0);
}

/*NH*/
int A2mRtfPrintTopic(A2MTOP& atp)
{
    if(A2M_RTF_HELP == 0) return(0);

    if(A2M_RTF_INTOPIC) fprintf(A2M_fdrtf, "\\page\n");
    A2M_RTF_INTOPIC = 1;

    fprintf(A2M_fdrtf, "#{\\footnote T%04d}\n", atp.atp_nb);
    fprintf(A2M_fdrtf, "${\\footnote ");
    A2mRtfPrintTxt(A2M_fdrtf, atp.atp_keyws);
    fprintf(A2M_fdrtf, "}\n");
    fprintf(A2M_fdrtf, "K{\\footnote ");
    A2mRtfPrintTxt(A2M_fdrtf, atp.atp_keyws);
    fprintf(A2M_fdrtf, "}\n");
    fprintf(A2M_fdrtf, "+{\\footnote T%04d}\n", atp.atp_nb + 1);

    A2mRtfPrintTopicCnt(atp);
    return(0);
}

/*NH
int A2mRtfPrintTopicCnt(A2MTOP * atp)
{
    int     clevel = 0;

    if(atp) clevel = atp->atp_level;

    if(A2M_RTF_TOCLEVEL >= 0) {
	if(clevel <= A2M_RTF_TOCLEVEL &&
	   A2M_RTF_TOCLEVEL >= A2M_RTF_TOCPLEVEL)  {
	    fprintf(A2M_fdcnt, "%d %s=T%04d\n", A2M_RTF_TOCLEVEL + 1,
				A2M_RTF_TOCTXT, A2M_RTF_TOCNB);
	    }
	else {
	    fprintf(A2M_fdcnt, "%d %s\n", A2M_RTF_TOCLEVEL + 1,
					  A2M_RTF_TOCTXT);
	    fprintf(A2M_fdcnt, "%d %s=T%04d\n", A2M_RTF_TOCLEVEL + 2,
				A2M_RTF_TOCTXT, A2M_RTF_TOCNB);
	    clevel++;
	    }
	}

    SCR_free(A2M_RTF_TOCTXT);
    A2M_RTF_TOCTXT = 0;
    if(atp) {
	A2M_RTF_TOCTXT   = SCR_stracpy((U_ch *)atp->atp_keyws.c_str());
	SCR_OemToAnsi(A2M_RTF_TOCTXT, A2M_RTF_TOCTXT);
	A2M_RTF_TOCPLEVEL = A2M_RTF_TOCLEVEL;
	A2M_RTF_TOCLEVEL = clevel;
	A2M_RTF_TOCNB    = atp->atp_nb;
	}

    return(0);
}
*/

/*NH*/
int A2mRtfPrintCntTxt(const std::string& txt)
{
    int     i;

    for(i = 0 ; txt[i] ; i++) {
	if(txt[i] == '=') fprintf(A2M_fdcnt, "\\=");
	else              fprintf(A2M_fdcnt, "%c", txt[i]);
	}
    return(0);
}

/*NH*/
// prints the pending entry of the table of contents (clevel: level of the next topic)
static void A2mRtfPrintPendingTopicCnt(int clevel)
{
    if(A2M_RTF_TOCLEVEL >= 0) {
	if(clevel <= A2M_RTF_TOCLEVEL &&
	   A2M_RTF_TOCLEVEL >= A2M_RTF_TOCPLEVEL)  {
	    fprintf(A2M_fdcnt, "%d ", A2M_RTF_TOCLEVEL + 1);
	    A2mRtfPrintCntTxt(A2mStr(A2M_RTF_TOCTXT));
	    fprintf(A2M_fdcnt, "=T%04d\n", A2M_RTF_TOCNB);
	    }
	else {
	    fprintf(A2M_fdcnt, "%d ", A2M_RTF_TOCLEVEL + 1);
	    A2mRtfPrintCntTxt(A2mStr(A2M_RTF_TOCTXT));
	    fprintf(A2M_fdcnt, "\n");
	    fprintf(A2M_fdcnt, "%d", A2M_RTF_TOCLEVEL + 2);
	    A2mRtfPrintCntTxt(A2mStr(A2M_RTF_TOCTXT));
	    fprintf(A2M_fdcnt, "=T%04d\n", A2M_RTF_TOCNB);
	    A2M_RTF_TOCLEVEL++;
	    }
	}

    SCR_free(A2M_RTF_TOCTXT);
    A2M_RTF_TOCTXT = 0;
}

// prints the pending entry of the table of contents and keeps the topic atp as the next entry
int A2mRtfPrintTopicCnt(A2MTOP& atp)
{
    int     clevel = atp.atp_level;

    A2mRtfPrintPendingTopicCnt(clevel);
    A2M_RTF_TOCTXT   = SCR_stracpy((U_ch *)atp.atp_keyws.c_str());
    SCR_OemToAnsi(A2M_RTF_TOCTXT, A2M_RTF_TOCTXT);
    A2M_RTF_TOCPLEVEL = A2M_RTF_TOCLEVEL;
    A2M_RTF_TOCLEVEL = clevel;
    A2M_RTF_TOCNB    = atp.atp_nb;
    return(0);
}

// prints the last pending entry of the table of contents
int A2mRtfEndTopicCnt()
{
    A2mRtfPrintPendingTopicCnt(0);
    return(0);
}

/*NH*/
int A2mRtfPrintPar(A2MPAR& ap, int tbl)
{
    int     i, curimg;

    if(ap.ap_strs.empty()) return(0);
    A2mRtfSetParProps(ap, tbl);

    curimg = A2M_RTF_CURFIG;
    for(i = 0 ; i < ap.ap_strs.size() ; i++) A2mRtfPrintStr(ap, i);
    A2M_RTF_CURFIG = curimg;
    for(i = 0 ; i < ap.ap_strs.size() ; i++) A2mRtfPrintStrImage(ap, i);

    if(A2M_RTF_HELP && A2M_RTF_TOPIC >= 0) {
	fprintf(A2M_fdrtf, "}{\\v T%04d}", A2M_RTF_TOPIC);
	A2M_RTF_TOPIC = -1;
	}

    if(tbl == 0) fprintf(A2M_fdrtf, "\\par\n");
    return(0);
}

/*NH JMP 30-08-11 */
int A2mRtfPrintPage(A2MPAGE& ap, int tbl)
{
    if(!A2M_RTF_HELP) {
	fprintf(A2M_fdrtf, "{\\page}\n");
	}

    return(0);
}

/*NH*/
int A2mRtfSetParProps(A2MPAR& ap, int tbl)
{
    A2MPPR  *pp = &(ap.ap_ppr);
    int     parnb;

    ap.set_ppr();

    parnb = 1 + (ap.ap_pprs ? ap.ap_pprs->find(ap.ap_tag) : -1);
    if(parnb <= 0) parnb = 1;
    fprintf(A2M_fdrtf, "\\pard\\plain\\s%d ", parnb);
    if(tbl) {
	fprintf(A2M_fdrtf, "\\intbl ");
	if(A2M_RTF_HELP) {
	    if(A2M_RTF_HLINES &&A2M_RTF_VLINES)
		fprintf(A2M_fdrtf, "\\brdrl\\brdrr\\brdrt\\brdrb ");
	    }
	else {
	    if(A2M_RTF_HLINES) fprintf(A2M_fdrtf, "\\clbrdrl\\clbrdrr ");
	    }
	}
    if(A2M_RTF_HELP == 0 && pp->pp_keepwn) fprintf(A2M_fdrtf, "\\keepn ");
    if(A2M_RTF_HELP == 0 && pp->pp_newpage) fprintf(A2M_fdrtf, "\\pagebb ");
    if(A2M_RTF_INTOPIC == 1) {
	fprintf(A2M_fdrtf, "\\keepn ");
	A2M_RTF_INTOPIC = 2;
	}

    if(pp->pp_html)    fprintf(A2M_fdrtf, "\\level%d ", pp->pp_html);
    if(pp->pp_just)    fprintf(A2M_fdrtf, "\\q%c ", "lcrrj"[pp->pp_just]);
    if(pp->pp_spaceb)  fprintf(A2M_fdrtf, "\\sb%d ", 20 * pp->pp_spaceb);
    if(pp->pp_spacea)  fprintf(A2M_fdrtf, "\\sa%d ", 20 * pp->pp_spacea);
    if(pp->pp_lmarg)   fprintf(A2M_fdrtf, "\\li%d ", 20 * pp->pp_lmarg);
    if(pp->pp_fnt.af_family == 'C') fprintf(A2M_fdrtf, "\\keep ");
    if(pp->pp_bullet)  {
	if(A2M_RTF_HELP)     fprintf(A2M_fdrtf, "\\fi-160\\tx%d \\{bmc onestep.bmp\\}\\tab ", 20 * pp->pp_lmarg);
	else if(A2M_NUMBERS) fprintf(A2M_fdrtf, "\\fi-160\\tx%d -\\tab ", 20 * pp->pp_lmarg);
	}

    return(0);
}

/*NH*/
int A2mRtfPrintTxt(FILE * fd, const std::string& txt)
{
    for(U_ch c : txt) A2mRtfPrintChar(fd, c);
    return(0);
}

/*NH*/
int A2mRtfPrintStr(A2MPAR& ap, int n)
{
    A2MSTR  *as = &ap.ap_strs[n];
    char    buf[65];

    if(A2M_NUMBERS && n == 0 && ap.ap_ppr.pp_number >= 1) {
	std::string num;
	A2mCalcNumbering(ap.ap_ppr.pp_number - 1, num);
	fprintf(A2M_fdrtf, "{");
	A2mRtfPrintAttr(ap, n);
	A2mRtfPrintTxt(A2M_fdrtf, num);
	fprintf(A2M_fdrtf, "}");
	}

    switch(as->as_type) {
	case A2M_TEXT   :
		fprintf(A2M_fdrtf, "{");
		A2mRtfPrintAttr(ap, n);
		A2mRtfPrintTxt(A2M_fdrtf, as->as_txt);
		fprintf(A2M_fdrtf, "}");
		break;
	case A2M_IMAGEFR :
	case A2M_IMAGER :
		fprintf(A2M_fdrtf, "{");
		sprintf(buf, "Figure %d", A2M_RTF_CURFIG);
		A2mRtfPrintAttr(ap, n);
		A2mRtfPrintTxt(A2M_fdrtf, buf);
		fprintf(A2M_fdrtf, "}");
		break;
	case A2M_IMAGEF :
	case A2M_IMAGE  :
		A2M_RTF_CURFIG++;
		break;
	case A2M_NEWLINE: fprintf(A2M_fdrtf, "\\line "); break;
	case A2M_TAB    : fprintf(A2M_fdrtf, "\\tab "); break;
	case A2M_BHREF  : fprintf(A2M_fdrtf, "%s", as->as_txt.c_str()); return(0);
	case A2M_TOPIC  :
			if(A2M_RTF_HELP) {
			    fprintf(A2M_fdrtf, "{\\uldb ");
			    A2M_RTF_TOPIC = atoi(as->as_txt.c_str());
			    }
			else
			    fprintf(A2M_fdrtf, "\\ul ");
			break;
	case A2M_ETOPIC :
			if(A2M_RTF_HELP) {
			    fprintf(A2M_fdrtf, "}{\\v T%04d}", A2M_RTF_TOPIC);
			    A2M_RTF_TOPIC = -1;
			    }
			else
			    fprintf(A2M_fdrtf, "\\ul0 ");
			break;
	}
    return(0);
}

/*NH*/
int A2mRtfPrintStrImage(A2MPAR& ap, int n)
{
    A2MSTR  *as = &ap.ap_strs[n];

    switch(as->as_type) {
	case A2M_IMAGEFR :
	case A2M_IMAGER :
	case A2M_IMAGEF :
	case A2M_IMAGE  :
		if(as->as_type == A2M_IMAGER || as->as_type == A2M_IMAGEFR) /* JMP 17-04-00 */
		    fprintf(A2M_fdrtf, "{\\line {\\f1\\fs24\\b Figure %d}\\line} ", A2M_RTF_CURFIG);
		A2mRtfAFrame(as->as_txt, as->as_type);
		A2M_RTF_CURFIG++;
		break;
	}
    return(0);
}

/*NH*/
int A2mRtfPrintAttr(A2MPAR& ap, int n)
{
    A2MFNT  fnt;

    ap.set_font(ap.ap_strs[n], fnt);

    fprintf(A2M_fdrtf, "\\fs%d", fnt.af_size * 2);
    fprintf(A2M_fdrtf, "\\cf%d", fnt.af_color);
    if(fnt.af_underline) fprintf(A2M_fdrtf, "\\ul");
    if(fnt.af_bold)      fprintf(A2M_fdrtf, "\\b");
    if(fnt.af_italic)    fprintf(A2M_fdrtf, "\\i");
    if(fnt.af_strike)    fprintf(A2M_fdrtf, "\\strike");
    if(fnt.af_family == 'C') fprintf(A2M_fdrtf, "\\f0");
    else if(fnt.af_family == 'T') fprintf(A2M_fdrtf, "\\f1");
    else                          fprintf(A2M_fdrtf, "\\f2");
    fprintf(A2M_fdrtf, " ");
    return(0);
}

/*NH*/
int A2mRtfPrintChar(FILE * fd, int ch)
{

    if(A2M_RTF_OEMTOANSI) /* JMP 12-04-07 */
	ch = SCR_OemToAnsiChar(ch);

    if(ch == '\\' || ch == '{' || ch == '}' || ch >= 128 || ch < ' ')
	fprintf(fd, "\\'%02x", ch);
    else
	fprintf(fd, "%c", ch);

    return(0);
}

/*NH*/
int A2mRtfPrintTbl(A2MTBL& at)
{
    if(at.at_title) A2mRtfPrintPar(*at.at_title, 0);

    A2mRtfPrintTblLines(at, 0);
    A2mRtfPrintTblLines(at, 1);
    A2mRtfPrintTblLines(at, 2);

    if(at.at_footnote) A2mRtfPrintPar(*at.at_footnote, 0);

    return(0);
}

/*NH*/
int A2mRtfPrintTblLines(A2MTBL& at, int hbf)
{
    A2MTC   *tc;
    int     i, j, line = 0;

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_hbf != hbf) continue;
	if(at.at_tls[i].atl_type) {
	    line = 1;
	    continue;
	    }
	fprintf(A2M_fdrtf, "\\trowd\\trgaph0");
	if(A2M_RTF_HELP) fprintf(A2M_fdrtf, "\\trqc");
	A2mRtfCellxs(at, i, hbf, line);
	if(line) fprintf(A2M_fdrtf, "\\trbrdrb ");
	for(j = 0 ; j < at.at_nc ; j++) {
	    tc = &at.at_tls[i].atl_tcs[j];
	    if(tc->atc_par) A2mRtfPrintPar(*tc->atc_par, 1);
	    if(line && A2M_RTF_HELP) fprintf(A2M_fdrtf, "\\brdrt");
	    if(tc->atc_center == 5)                           /* JMP 28-01-99 */
		tc->atc_center = tc->atc_par->ap_ppr.pp_just; /* JMP 28-01-99 */
	    fprintf(A2M_fdrtf, "\\q%c\\cell\n", "lcrrl"[tc->atc_center % 6]);
	    j += tc->atc_ncells - 1;
	    }
	fprintf(A2M_fdrtf, "\\row\n");
	line = 0;
	}

    return(0);
}

/*NH*/
int A2mRtfCellxs(A2MTBL& at, int line, int hbf, int hline)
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

    if(A2M_RTF_HELP == 0) {
	fprintf(A2M_fdrtf, "\\brdrth\\clbrdrl");
	if(nc >= at.at_nc) fprintf(A2M_fdrtf, "\\clbrdrr");
	if(hline || fl == line)      fprintf(A2M_fdrtf, "\\clbrdrt");
	if(ll == line)      fprintf(A2M_fdrtf, "\\clbrdrb");
	}
    fprintf(A2M_fdrtf, "\\cellx%ld", pos);

    for(i = nc ; i < at.at_nc ; i++) {
	tc = &at.at_tls[line].atl_tcs[i];
	nc = tc->atc_ncells;
	if(!at.at_widths.empty())
	    for(k = 0 ; k < nc ; k++)
		pos += (long) (1440.0 * at.at_widths[k + i] / 2.54);
	else
	    pos += (nc * 14400L * (long)A2M_RTF_TCOLN) / 254L;

	if(A2M_RTF_HELP == 0) {
	    if(i + nc >= at.at_nc) fprintf(A2M_fdrtf, "\\brdrth\\clbrdrr\\clbrdrl");  /* JMP 05-01-02 */
	    if(hline || fl == line)          fprintf(A2M_fdrtf, "\\clbrdrt");
	    if(ll == line)          fprintf(A2M_fdrtf, "\\clbrdrb");
	    }
	fprintf(A2M_fdrtf, "\\cellx%d", pos);
	i += nc - 1;
	}

    fprintf(A2M_fdrtf, "\n");
    return(0);
}

/*NH*/
int A2mRtfCalcFirstLine(A2MTBL& at, int hbf)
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
int A2mRtfCalcLastLine(A2MTBL& at, int hbf)
{
    int     i, last = -1;

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_hbf != hbf) continue;
	if(at.at_tls[i].atl_type) continue;
	last = i;
	}
    return(last);
}

/*N
int A2mRtfPrintGrf(A2MOBJ * ao)
{
#if defined(SCRW32) || defined (DOSW32)
    A2MGRF  *ag = ao->get<A2MGRF>();
    int     w, h, wgoal, hgoal;

    w = ag->ag_size[0] * 10;
    h = ag->ag_size[1] * 10;
    if(A2mGdiWMFInit("_scr4.wmf", w, h)) return(-1);

    wgoal = (ag->ag_size[0] * 1440.0) / 2.54;
    hgoal = (ag->ag_size[1] * 1440.0) / 2.54;
    w = ag->ag_size[0] * 1000.0;
    h = ag->ag_size[1] * 1000.0;

    A2mGdiPrintObj(ao);
    A2mGdiPrintObj((A2MOBJ *)0);
    A2mGdiWMFEnd();
//    fprintf(A2M_fdrtf, "\n{{\\pict\\wmetafile8\\picw%d\\pich%d\n", w, h);
    fprintf(A2M_fdrtf, "\n{{\\pict\\emfblip\\picw%d\\pich%d\\picwgoal%d\\pichgoal%d\n", w, h, wgoal, hgoal);
    SCR_dumphexfd("test.emf", A2M_fdrtf, 1);
    fprintf(A2M_fdrtf, "}\n\\par}\n");
//    unlink("_scr4.wmf");
#endif
    return(0);
}

*/

/*NH*/
int A2mRtfAFrame(const std::string& filename, int type)
{
    char    buf[128];

    strcpy(buf, filename.c_str());
    if(A2M_RTF_GIFTOBMP && U_index((U_ch *)buf, (U_ch *)".gif") > 0)
	SCR_change_ext(buf, (char *)filename.c_str(), "bmp");
    if(A2M_RTF_GIFTOPNG && U_index((U_ch *)buf, (U_ch *)".gif") > 0) /* JMP 23-08-2015 */
	SCR_change_ext(buf, (char *)filename.c_str(), "png");        /* JMP 23-08-2015 */

    SCR_std_filename((U_ch *)buf);              /* JMP 25-05-99 */
    SCR_replace((U_ch *)buf, (U_ch *)"\\", (U_ch *)"\\\\");     /* JMP 25-05-99 */
    SCR_replace((U_ch *)buf, (U_ch *)"\\", (U_ch *)"\\\\");     /* JMP 25-05-99 */
    if(A2M_RTF_HELP == 0)
	fprintf(A2M_fdrtf, "{\\field{\\*\\fldinst {INCLUDEPICTURE \"%s\" \\\\* MERGEFORMAT \\\\d }}}\n", buf); /* JMP 23-10-97 */
    else
	fprintf(A2M_fdrtf, "{\\{bmc %s\\}}", buf); /* JMP 23-10-97 */

    return(0);
}

/*NH*/
int A2mRtfHeader()
{
    fprintf(A2M_fdrtf, "{\\rtf1\\ansi\n");
    fprintf(A2M_fdrtf, "{\\info{\\comment Generated by SCR4_A2R (SCR4/AL1)}}\n");
    fprintf(A2M_fdrtf, "\\deff1\n");
    fprintf(A2M_fdrtf, "{\\fonttbl\n");
    fprintf(A2M_fdrtf, "{\\f0\\fmodern Courier New;}\n");
    fprintf(A2M_fdrtf, "{\\f1\\froman Times New Roman;}\n");
    fprintf(A2M_fdrtf, "{\\f2\\fswiss Arial;}\n");
    fprintf(A2M_fdrtf, "{\\f3\\fdecor Symbol;}\n");
    fprintf(A2M_fdrtf, "}\n");
    fprintf(A2M_fdrtf, "{\\colortbl ;\n");
    fprintf(A2M_fdrtf, "\\red255\\green255\\blue255;\n");
    fprintf(A2M_fdrtf, "\\red255\\green0\\blue0;\n");
    fprintf(A2M_fdrtf, "\\red0\\green127\\blue0;\n");
    fprintf(A2M_fdrtf, "\\red0\\green0\\blue255;\n");
    fprintf(A2M_fdrtf, "\\red0\\green255\\blue255;\n");
    fprintf(A2M_fdrtf, "\\red255\\green0\\blue255;\n");
    fprintf(A2M_fdrtf, "\\red255\\green255\\blue0;\n");
    fprintf(A2M_fdrtf, "}\n");
    return(0);
}

/*NH*/
int A2mRtfStyles(const A2MPPRCAT& pprs)
{
    const A2MPPR  *pp;
    const A2MFNT  *fnt;
    int     i, f;

    fprintf(A2M_fdrtf, "{\\stylesheet\n");
    fprintf(A2M_fdrtf, "{\\s244 \\f2\\fs16\\up6\\lang1036 \\sbasedon0\\snext0 footnote reference;}\n");
    fprintf(A2M_fdrtf, "{\\s245 \\f2\\fs20\\lang1036 \\sbasedon0\\snext245 footnote text;}\n");
    fprintf(A2M_fdrtf, "{\\s254\\sb240 \\b\\f2\\ul\\lang1036 \\sbasedon0\\snext0 heading 1;}\n");
    fprintf(A2M_fdrtf, "{\\f2\\fs20\\lang1036 \\snext0 Normal;}\n");

    for(i = 0; i < pprs.size() ; i++) {
	pp = &pprs[i];
	fnt = &(pp->pp_fnt);
	fprintf(A2M_fdrtf, "{\\s%d", i + 1);
	switch(fnt->af_family) {
	    case 'A' : f = 2; break;
	    case 'H' : f = 2; break;
	    case 'T' : f = 1; break;
	    default  : f = 0; break;
	    }
	fprintf(A2M_fdrtf, "\\f%d\\fs%d", f, 2 * fnt->af_size);
	fprintf(A2M_fdrtf, "\\li%d\\sb%d\\sa%d\\sbasedon0",
		pp->pp_lmarg * 20, pp->pp_spaceb * 20, pp->pp_spacea * 20);
	if(pp->pp_bullet)  fprintf(A2M_fdrtf, "\\fi-160\\tx%d", 20 * pp->pp_lmarg);
	if(pp->pp_html)    fprintf(A2M_fdrtf, "\\level%d ", pp->pp_html);
	if(pp->pp_just)    fprintf(A2M_fdrtf, "\\q%c ", "lcrrj"[pp->pp_just]);
	if(pp->pp_keepwn)  fprintf(A2M_fdrtf, "\\keepn ");
	if(pp->pp_newpage) fprintf(A2M_fdrtf, "\\pagebb ");

	if(fnt->af_color) fprintf(A2M_fdrtf, "\\cf%d", fnt->af_color);
	if(fnt->af_bold)  fprintf(A2M_fdrtf, "\\b ");
	if(fnt->af_underline) fprintf(A2M_fdrtf, "\\ul ");
	if(fnt->af_italic) fprintf(A2M_fdrtf, "\\i ");

	fprintf(A2M_fdrtf, "\\snext%d %s;}\n", i, pp->pp_tag.c_str());
	}
    fprintf(A2M_fdrtf, "}\n");
    return(0);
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
