/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "scr4.h"
#ifndef PRWINDOWS

/*NH*/
int A2mToGdiPrinter(void)
{
    return(-1);
}

#else

#include <scr4w.h>
#include "s_a2m.h"

extern int A2M_CUROBJ;

static void A2mGdiPrepPar1(A2MPAR& ap);
static void A2mGdiPrepPar2(A2MPAR& ap, int w);
static int A2mPtsToPix(int pts);
static int A2mGdiCalcLineWH(A2MSTRLIST& as, int from, int& w, int& h);
static void A2mGdiCalcRect(A2MPAR& ap, int marg);
static void A2mGdiCalcSubRect(A2MSTRLIST& as, int from, int to, long& w, long& h);
static void A2mGdiSetFont(A2MFNT& fnt);
static void A2mGdiCalcSizes(A2MPAR& ap);
static void A2mGdiPrepTbl1(A2MTBL& at);
static void A2mGdiPrepTblWs(A2MTBL& at, int w);
static void A2mGdiPrepTbl2(A2MTBL& at);
static void A2mGdiCalcTblH(A2MTBL& at);
static int A2mGdiTblTitleH(A2MTBL& at);
static int A2mGdiTblFootnoteH(A2MTBL& at);
static int A2mGdiSubTblH(A2MTBL& at, int from, int nc, int hbf);
static int A2mGdiCalcTblW(A2MTBL& at, int from, int nc);
static void A2mGdiPrepGrf(A2MGRF& ag);
static void A2mGdiSetBrush(int props);
static void A2mGdiSetPen(int props);

/**
 *  @brief Printer output (ou_outfile: title of the job, ask: displays the dialog box of the printer).
 */
struct A2MGDIPRT : A2MGDI
{
    HWND    gp_owner;       /* Owner window of the dialog box */

    A2MGDIPRT(HWND hWndOwner) : gp_owner(hWndOwner) {}

protected:
    int init(int ask) override
    {
        std::string title = ou_outfile.empty() ? "A2M" : ou_outfile;
        if(WprPrinterInit(gp_owner, ask, (char *)title.c_str())) return(-1);

        gd_margx = WprLOGX / 2;             /* 0.5" marges gauche et droite */
        gd_margy = WprLOGY / 4;             /* 0.25" marges haut et bas */
        gd_w = WprHORZRES - WprLOGX;        /* 0.5" marges gauche et droite */
        gd_h = WprVERTRES - 3 * gd_margy;   /* 0.25" marges haut, 0.5" bas */
        return(0);
    }

    void close() override { WprPrinterEnd(); }
};

/*NH*/
std::unique_ptr<A2MOUTPUT> A2mNewGdiPrinterOutput(HWND hWndOwner)
{
    return std::make_unique<A2MGDIPRT>(hWndOwner);
}

/* ================================================================
Interprète le contenu d'un fichier a2m et l'imprime sur une imprimante
définie dans le système Win32.

&EN hWndOwner = fenêtre propriétaire de la tâche
&EN Dlg = 0 pour ne pas afficher la boîte de dialogue de configuration
    de l'imprimante, 1 pour l'afficher. Dans ce dernier cas, l'impression
    peut se faire sur une imprimante spécifique.
&EN JobTitle = nom du job
&EN a2mfile = nom du fichier a2m à imprimer

&RT La fonction retourne 0 si le processus s'est bien déroulé, -1 sinon.
    Si le job est annulé par l'utilisateur (Dlg == 1 et Cancel), la
    fonction retourne aussi -1.

La syntaxe des fichiers a2m est décrite dans un chapitre spécifique.

&TI Fichier a2m.ini
-------------------
Le fichier a2m.ini (ou un autre) contient des paramètres pour
l'impression et la lecture du fichier a2m. Pour que ces paramètres
soient pris en compte par le programme A2mToGdiPrinter(), il faut
appeler la fonction A2mGdiReadIni(filename) avant de lancer la fonction
d'interprétation et d'impression.

&CO
    #include <s_a2m.h>

    A2mGdiReadIni("myfile.ini");
    A2mToGdiPrinter(0L, 1, "Job Title", "myfile.a2m");
&TX

&TI Variables globales
----------------------
Les variables globales décrites dans le fichier .ini peuvent également
être modifiées dans le programme.

&IT Variables influençant la lecture du fichier
-----------------------------------------------
Ces variables sont définies dans la section [A2M] du fichier ini.

&EN int A2M_ESCCH = caractère d'escape (enrichissements et caractères
    spéciaux) : '\'par défaut
&EN int A2M_CMDCH = caractère de commande ('.' par défaut)
    spéciaux)
&EN int A2M_DEFCH = caractère préfixant les macros ('&' par défaut)
&EN int A2M_SEPCH = caractère de séparation des cellules ('&' par défaut)
&EN int A2M_LFON = conserve les linefeed (1) ou non (0)
&EN int A2M_BLON = conserve les blancs (1) ou non (0)
&EN std::string A2M_CURTAG = paragraphe par défaut ("par_0")

&IT Variables influençant l'impression
--------------------------------------
Ces variables sont définies dans la section [GDI] du fichier .ini.

&EN int A2M_FONTSIZE = taille par défaut des caractères dans les
    paragraphes (10 pts par défaut)
&EN int A2M_FONTFAMILY = police de caractère par défaut ('H', 'T' ou 'C')
&EN int A2M_FONTINCR = incrément de taille de caractères (2 par défaut)
&EN int A2M_TFONTSIZE = taille par défaut des caractères dans les
    tableaux (8 pts par défaut)
&EN std::optional<std::string> A2M_PGHEAD = titre de page ("" par défaut)
&EN std::optional<std::string> A2M_PGFOOT = pied de page ("" par défaut)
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

&EN int A2M_GDI_COLOR = 1 (dft) pour impression en couleur, 0 en B/W
&EN int A2M_GDI_TBORDER = épaisseur des cadres des tableaux (2 par dft)
&EN int A2M_GDI_LMARG = marge de gauche de la page (12 pts par dft)
&EN int A2M_GDI_RMARG = marge de droite de la page (12 pts par dft)
&EN int A2M_GDI_TMARG = marge de haut de la page (12 pts par dft)
&EN int A2M_GDI_BMARG = marge de bas de la page (12 pts par dft)

&RT
&EN 0 en cas de succès
&EN -1 si le fichier ne peut être ouvert
&EN -2 si l'imprimante n'a pû être initialisée ou si l'utilisateur
    a pressé sur Cancel dans le panneau d'impression

&SA A2mGdiReadIni(), A2mToGdiEMF, A2mToRtf(), A2mToMif(),
    A2mToHtml(), A2mPrintError()
==================================================================== */

// JobTitle: title of the print job (a2mfile if empty)
int A2mToGdiPrinter(HWND hWndOwner, int Dlg, const std::string& JobTitle, const std::string& a2mfile)
{
    A2MGDIPRT   out(hWndOwner);

    return A2mConvert(a2mfile, out, JobTitle.empty() ? a2mfile : JobTitle, Dlg);
}

/*NH*/
// prints the objects waiting on the current page and frees them
void A2MGDI::print_waiting_objs()
{
    char    msg[80];

    for(const auto& obj : gd_objs) {
	sprintf(msg, "Printing Page %d - Object %d", gd_curpage, A2M_CUROBJ++);
	A2mMessage(msg);
	write_obj(*obj);
	}
    gd_objs.clear();
}

/*NH*/
// prints the object ao and frees it, or keeps it until the next one (keep with next)
void A2MGDI::add_obj(std::unique_ptr<A2MOBJ> ao)
{
    int     h = 0, toth;

    for(const auto& obj : gd_objs)
	h += obj->ao_h + obj->ao_spacea + obj->ao_spaceb;

    calc_obj_size(*ao);
    toth = h + ao->ao_h + ao->ao_spaceb;
    if(ao->ao_kwn && (!ao->ao_newpage) && toth + ao->ao_spacea < gd_h) {
	gd_objs.push_back(std::move(ao));
	return;
	}
    if(toth + gd_cury > gd_h) form_feed();

    print_waiting_objs();
    if(ao->ao_newpage) form_feed(); /* JMP 08-09-97 */
    write_obj(*ao);
}

/*NH*/
// prints the objects waiting, ends the page and closes the output
int A2MGDI::end()
{
    print_waiting_objs();
    page_head();
    page_foot();
    close();
    return(0);
}

/*NH*/
void A2MGDI::calc_obj_size(A2MOBJ& ao)
{
    A2MPAR  *ap;
    A2MTBL  *at;
    A2MGRF  *ag;

    switch(ao.ao_type) {
	case A2M_PAGE :
	    ao.ao_newpage = 1; /* JMP 08-09-97 */
	    break;

	case A2M_PAR :
	    ap = ao.get<A2MPAR>();
	    A2mGdiPrepPar1(*ap);
	    A2mGdiPrepPar2(*ap, gd_w);
	    ao.ao_spaceb = ap->ap_spaceb;
	    ao.ao_spacea = ap->ap_spacea;
	    ao.ao_w = ap->ap_w;
	    ao.ao_h = ap->ap_h;
	    ao.ao_h1 = ap->ap_h1;
	    ao.ao_kwn = ap->ap_ppr.pp_keepwn;
	    ao.ao_newpage = ap->ap_ppr.pp_newpage;  /* JMP 08-09-97 */
	    break;

	case A2M_TBL :
	    at = ao.get<A2MTBL>();
	    A2mGdiPrepTbl1(*at);
	    A2mGdiPrepTblWs(*at, gd_w);
	    A2mGdiPrepTbl2(*at);
	    A2mGdiCalcTblH(*at);

	    if(at->at_break)
		ao.ao_h = A2mGdiSubTblH(*at, 1, at->at_nc - 1, 0) +
			   A2mGdiSubTblH(*at, 1, at->at_nc - 1, 1);
	    else
		ao.ao_h = at->at_h;

	    ao.ao_h1 = 0;
	    ao.ao_spaceb = at->at_spaceb;
	    ao.ao_spacea = at->at_spacea;
	    ao.ao_newpage = at->at_newpage;  /* JMP 08-09-97 */
	    break;

	case A2M_GRF :
	    ag = ao.get<A2MGRF>();
	    A2mGdiPrepGrf(*ag);
	    ao.ao_w = ag->ag_w;
	    ao.ao_h = ag->ag_h;
	    ao.ao_spaceb = ag->ag_spaceb;
	    ao.ao_spacea = ag->ag_spacea;
	    if(ag->ag_title) {
		ao.ao_h += ag->ag_title->ap_h + ag->ag_title->ap_spacea;
		ao.ao_spaceb = ag->ag_title->ap_spaceb;
		}
	    if(ag->ag_footnote) {
		ao.ao_h += ag->ag_footnote->ap_h + ag->ag_footnote->ap_spaceb;
		ao.ao_spacea = ag->ag_footnote->ap_spacea;
		}

	    ao.ao_newpage = ag->ag_newpage;  /* JMP 08-09-97 */
	    break;
	default : break;
	}
}

/*NH*/
void A2MGDI::write_obj(A2MOBJ& ao)
{
    A2MPAR  *ap;
    A2MTBL  *at;
    A2MGRF  *ag;
    A2MGOTO *ago;
    A2MMARGINS am;

    if(ao.ao_h + ao.ao_spaceb + gd_cury > gd_h)
	form_feed();
    if(gd_cury) gd_cury += ao.ao_spaceb;

    switch(ao.ao_type) {
	case A2M_PAR :
	    ap = ao.get<A2MPAR>();
	    write_par(*ap, 0, gd_cury, gd_w, ap->ap_ppr.pp_just);
	    gd_cury += ao.ao_h + ao.ao_spacea;
	    break;
	case A2M_TBL :
	    at = ao.get<A2MTBL>();
	    write_tbl(*at);
	    gd_cury += ao.ao_spacea;
	    break;
	case A2M_GRF :
	    ag = ao.get<A2MGRF>();
	    write_grf(*ag);
	    gd_cury += ao.ao_h + ao.ao_spacea;
	    break;
	case A2M_LINE :
	    write_line(*ao.get<A2MLINE>());
	    gd_cury += ao.ao_h + ao.ao_spacea;
	    break;
	case A2M_GOTO :
	    ago = ao.get<A2MGOTO>();
	    am.am_left = ago->ag_x;
	    am.am_right = -1;
	    am.am_top = -1;
	    am.am_bottom = -1;
	    set_margins(am);
	    if(ago->ag_y >= 0) gd_cury  = (ago->ag_y / 2.54) * WprLOGY - WprOFFSETY - gd_margy;
	    break;
	case A2M_MARGINS :
	    set_margins(*ao.get<A2MMARGINS>());
	    break;
	default : break;
	}
}

/*NH*/
void A2MGDI::set_margins(A2MMARGINS& am)
{
    if(am.am_left >= 0) {
	gd_margx = (am.am_left / 2.54) * WprLOGX - WprOFFSETX;
	if(gd_margx < 0) gd_margx = 0;
	gd_w = WprHORZRES - gd_margx - gd_margx2;
	if(gd_w <= 50) {
	    gd_margx = WprHORZRES - gd_margx2 - WprLOGX / 2;
	    gd_w = WprHORZRES - gd_margx - gd_margx2;
	    }
	}

    if(am.am_right >= 0) {
	gd_margx2 = (am.am_right / 2.54) * WprLOGX - WprOFFSETX;
	if(gd_margx2 < 0) gd_margx2 = 0;
	gd_w = WprHORZRES - gd_margx - gd_margx2;
	if(gd_w <= 50) {
	    gd_margx2 = WprHORZRES - gd_margx - WprLOGX / 2;
	    gd_w = WprHORZRES - gd_margx - gd_margx2;
	    }
	}
}

/*NH*/
static void A2mGdiPrepPar1(A2MPAR& ap)
{
    A2MPPR  *pp;

    if(ap.ap_strs.no_line()) return;
    ap.split_strs();
    A2mGdiCalcSizes(ap);
    pp = &(ap.ap_ppr);
    ap.ap_spacea = (pp->pp_spacea * WprLOGY) / 72;
    ap.ap_spaceb = (pp->pp_spaceb * WprLOGY) / 72;
    ap.ap_lmarg = (pp->pp_lmarg * WprLOGX) / 72;
}

/*NH*/
static void A2mGdiPrepPar2(A2MPAR& ap, int w)
{
    if(ap.ap_as2.empty()) return;

    A2mGdiCalcRect(ap, w - ap.ap_lmarg);
}

/*NH*/
static int A2mPtsToPix(int pts)
{
    return((WprLOGX * pts) / 72);
}

/*NH*/
void A2MGDI::write_par(A2MPAR& ap, int x, int y, int w, int just)
{
    int     i, bulw, bulh, bulm, lw, lh, pos;

    if(ap.ap_as2.empty()) return;

    if(ap.ap_ppr.pp_bullet) {
	bulm = (8 * WprLOGX) / 72;
	bulw = (2 * WprLOGX) / 72;
	bulh = (2 * WprLOGY) / 72;
	WprSetPen(1, A2mPtsToPix(2), 0);
	WprSetBrush(2);
	WprRectangle(gd_margx + x + ap.ap_lmarg - bulm,
		     gd_margy + y + 3 * bulh, bulw, bulh);
	}

    i = 0;
    while(1) {
	if(A2mGdiCalcLineWH(ap.ap_as2, i, lw, lh)) return;
	switch(just) {
	    case 1 : pos = x + ap.ap_lmarg + (w - ap.ap_lmarg - lw) / 2; break;
	    case 2 :
	    case 3 : pos = x + w - lw; break;
	    default: pos = x + ap.ap_lmarg; break;
	    }

	i = write_str_line(ap.ap_as2, i, pos, y + lh);
	y += lh;
	i++;
	}
}

/*NH*/
void A2MGDI::write_line(A2MLINE& al)
{
    int     type = 1;

    if(al.al_type) type = al.al_type;

    WprSetPen(type, A2mPtsToPix(1), 0);
//    WprLine(gd_margx, gd_cury, gd_margx + gd_w, gd_cury);
    WprLine(0, gd_cury, WprHORZRES, gd_cury);
}

/*NH*/
static int A2mGdiCalcLineWH(A2MSTRLIST& as, int from, int& w, int& h)
{
    int     i;

    w = h = 0;
    if(from >= as.size()) return(-1);
    for(i = from ; i < as.size() ; i++) {
	if(as[i].as_type == A2M_NEWLINE) {
	    h = as[i].as_h;
	    return(0);
	    }
	w += as[i].as_w;
	}
    return(-1);
}

/*NH*/
/* Returns next NEWLINE index */
int A2MGDI::write_str_line(A2MSTRLIST& as, int from, int x, int y)
{
    int     i, cy;

    for(i = from ; i < as.size() ; i++) {
	if(as[i].as_type == A2M_NEWLINE) return(i);
	if(as[i].as_type == A2M_TEXT) {
	    if(as[i].as_txt.empty()) continue;
	    A2mGdiSetFont(as[i].as_fnt);
	    cy = y;
	    if(as[i].as_fnt.af_pos) cy += as[i].as_fnt.af_pos * as[i].as_h / 2;
	    WprPrintString(gd_margx + x,
			   gd_margy + cy, (U_ch *)as[i].as_txt.c_str());
	    x += as[i].as_w;
	    }
	}
    return(i - 1);
}

/*NH*/
static void A2mGdiCalcRect(A2MPAR& ap, int marg)
{
    A2MSTRLIST& as = ap.ap_as2;
    int     i, prevsep = -1, type;
    long    lw = 0, lh = 0, cw = 0, ch = 0;

    ap.ap_h = ap.ap_h1 = ap.ap_w = 0;

    for(i = 0 ; i < as.size() ; i++) {
	type = as[i].as_type;
	if(type != A2M_NEWLINE && type != A2M_SEP) continue;
	A2mGdiCalcSubRect(as, prevsep + 1, i, cw, ch);
	if(type == A2M_NEWLINE) {
	    lw += cw;
	    if(lh < ch) lh = ch;
	    as[i].as_h = lh;
	    if(ap.ap_w < lw) ap.ap_w = lw;
	    if(ap.ap_h == 0) ap.ap_h1 = lh;
	    ap.ap_h += lh;
	    lw = 0;
	    lh = 0;
	    }
	else if(cw + lw > marg) {
	    if(prevsep < 0) {
		lw = cw;
		lh = ch;
		prevsep = i;
		}
	    as[prevsep].as_type = A2M_NEWLINE;
	    as[prevsep].as_h = lh;
	    if(ap.ap_w < lw) ap.ap_w = lw;
	    ap.ap_h += lh;
	    lw = cw;
	    lh = ch;
	    }
	else {
	    lw += cw;
	    if(lh < ch) lh = ch;
	    }
	prevsep = i;
	}

    as[i - 1].as_type = A2M_NEWLINE;
    as[i - 1].as_h = lh;
    if(ap.ap_w < lw) ap.ap_w = lw;
    ap.ap_h += lh;
}

/*NH*/
static void A2mGdiCalcSubRect(A2MSTRLIST& as, int from, int to, long& w, long& h)
{
    int     i;

    w = h = 0;

    for(i = from ; i < to ; i++) {
	if(as[i].as_type != A2M_TEXT) continue;
	w += as[i].as_w;
	if(as[i].as_h > h) h = as[i].as_h;
	}
}


/*NH*/
static void A2mGdiSetFont(A2MFNT& fnt)
{
    int     size = fnt.af_size;

/*    if(fnt->af_sub || fnt->af_sup) size = (3 * size) / 5; */
    if(A2M_GDI_COLOR) WprSetColor(fnt.af_color);
    else              WprSetColor(0);                 /* JMP 24-02-98 */
    WprSetFont(fnt.af_family, size,
	       fnt.af_bold, fnt.af_italic, fnt.af_underline + 2 * fnt.af_strike); /* JMP 11-04-00 */
}

/*NH*/
static void A2mGdiCalcSizes(A2MPAR& ap)
{
    int     i;
    long    wmin = ap.ap_lmarg, wmax = ap.ap_lmarg;
    A2MSTRLIST& as = ap.ap_as2;

    ap.ap_w = ap.ap_h = 0;
    ap.ap_wmin = ap.ap_wmax = 0;
    for(i = 0 ; i < as.size() ; i++) {
	as[i].as_w = as[i].as_h = 0;
	switch(as[i].as_type) {
	    case A2M_TEXT :
		if(as[i].as_txt.empty()) continue;
		A2mGdiSetFont(as[i].as_fnt);
		WprGetStringWidth((U_ch *)as[i].as_txt.c_str(), &(as[i].as_w), &(as[i].as_h));
		ap.ap_w += as[i].as_w;
		if(ap.ap_h < as[i].as_h) ap.ap_h = as[i].as_h;
		wmin += as[i].as_w;
		wmax += as[i].as_w;
		break;
	    case A2M_NEWLINE :
		if(ap.ap_wmax < wmax) ap.ap_wmax = wmax;
		wmax = ap.ap_lmarg;
		/* NO BREAK */
	    case A2M_SEP :
		if(ap.ap_wmin < wmin) ap.ap_wmin = wmin;
		wmin = ap.ap_lmarg;
		break;
	    default : break;
	    }
	}
    if(ap.ap_wmax < wmax) ap.ap_wmax = wmax;
    if(ap.ap_wmin < wmin) ap.ap_wmin = wmin;
    if(ap.ap_h == 0) {
	long lineH = 0;
	A2mGdiSetFont(ap.ap_ppr.pp_fnt);
	U_ch    txt[] = "I";     // WprGetStringWidth() modifies the text: not a string literal
	WprGetStringWidth(txt, &wmin, &lineH);
	ap.ap_h = (short)lineH;
	}
}

/****************** TABLES ************************/

/*NH*/
static void A2mGdiPrepTbl1(A2MTBL& at)
{
    A2MTC   *tc;
    int     i, j;

    if(at.at_title) A2mGdiPrepPar1(*at.at_title);
    if(at.at_footnote) A2mGdiPrepPar1(*at.at_footnote);

    if(at.at_tspacea > -10000)
	at.at_spacea = (at.at_tspacea * WprLOGY) / 72;
    else
	at.at_spacea = (4 * WprLOGY) / 72;

    if(at.at_tspaceb > -10000)
	at.at_spaceb = (at.at_tspaceb * WprLOGY) / 72;
    else
	at.at_spaceb = (2 * WprLOGY) / 72;

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_type) continue;
	for(j = 0 ; j < at.at_nc ; j++) {
	    tc = &at.at_tls[i].atl_tcs[j];
	    if(tc->atc_par) {
		A2mGdiPrepPar1(*tc->atc_par);
		tc->atc_par->ap_spacea = 0;
		tc->atc_par->ap_spaceb = 0;
		tc->atc_w = tc->atc_par->ap_w;
		}
	    }
	}
}


/*NH*/
static void A2mGdiPrepTblWs(A2MTBL& at, int w)
{
    A2MTC   *tc;
    A2MPAR  *ap;
    int     i, j, maxw;
    int     totw = 0, marg = WprLOGX / 20;

    if(at.at_title) A2mGdiPrepPar2(*at.at_title, w);
    if(at.at_footnote) A2mGdiPrepPar2(*at.at_footnote, w);

    /* Calcul des largeurs en pix de chaque colonne */
    at.at_ws.assign(at.at_nc, 0);
    if(!at.at_widths.empty()) {
	for(i = 0 ; i < at.at_nc ; i++)
	    at.at_ws[i] = (at.at_widths[i] / 2.54) * WprLOGX;
	}
    else {
	for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	    if(at.at_tls[i].atl_type) continue;
	    for(j = 0 ; j < at.at_nc ; j++) {
		tc = &at.at_tls[i].atl_tcs[j];
		ap = tc->atc_par.get();
		if(ap && tc->atc_ncells == 1) {
		    at.at_ws[j] = _max_(at.at_ws[j], (ap->ap_wmax + ap->ap_lmarg + 2 * marg));
		    totw += ap->ap_wmax + 2 * marg;
		    }
		}
	    }

	if(at.at_nc > 1) maxw = (w * 45) / 100;
	else              maxw = (w * 95) / 100;
	for(j = 0 ; j < at.at_nc ; j++) {
	    if(at.at_ws[j] > maxw) at.at_ws[j] = maxw;
	    }
	}

    /* Ajuster les colonnes au min et max des cells */
    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_type) continue;
	for(j = 0 ; j < at.at_nc ; j++) {
	    tc = &at.at_tls[i].atl_tcs[j];
	    ap = tc->atc_par.get();
	    if(ap && tc->atc_ncells == 1) {
		if(A2M_GDI_TWIDTH_FIXED == 0)
		    at.at_ws[j] = _max_(at.at_ws[j], (ap->ap_wmin + ap->ap_lmarg + 2 * marg));
		// at.at_ws[j] = _min_(at.at_ws[j], ap->ap_wmax);
		}
	    }
	}
}

/*NH*/
static void A2mGdiPrepTbl2(A2MTBL& at)
{
    A2MTC   *tc;
    int     i, j, k, w;


    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_type) continue;
	for(j = 0 ; j < at.at_nc ; j++) {
	    tc = &at.at_tls[i].atl_tcs[j];
	    for(k = w = 0 ; k < tc->atc_ncells ; k++)
		w += at.at_ws[j + k];
	    if(tc->atc_par) A2mGdiPrepPar2(*tc->atc_par, w);
	    }
	}
}

/*NH*/
static void A2mGdiCalcTblH(A2MTBL& at)
{
    A2MTC   *tc;
    A2MPAR  *ap;
    int     i, j, h = 0, lh;

    h += A2mGdiTblTitleH(at);

    at.at_hhead = at.at_hfoot = at.at_hbody = at.at_hbody1 = 0;
    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_type) {
	    lh = WprLOGY / 10;
	    }
	else {
	    lh = 0;
	    for(j = 0 ; j < at.at_nc ; j++) {
		ap = at.at_tls[i].atl_tcs[j].atc_par.get();
		if(ap) lh = _max_(lh, ap->ap_h);
		}
	    }
	h += lh;
	switch(at.at_tls[i].atl_hbf) {
	    case 0 : at.at_hhead += lh; break;
	    case 2 : at.at_hfoot += lh; break;
	    default: at.at_hbody += lh;
		     at.at_hbody1 = _max_(at.at_hbody1, lh);
		     break;
	    }
	}

    h += A2mGdiTblFootnoteH(at);
    at.at_h = at.at_h1 = h;
}

/*NH*/
static int A2mGdiTblTitleH(A2MTBL& at)
{
    A2MPAR  *ap = at.at_title.get();

    if(ap == 0) return(0);
    return(ap->ap_h + ap->ap_spaceb + ap->ap_spacea);
}

/*NH*/
static int A2mGdiTblFootnoteH(A2MTBL& at)
{
    A2MPAR  *ap = at.at_footnote.get();

    if(ap == 0) return(0);
    return(ap->ap_h + ap->ap_spaceb);
}

/*NH*/
static int A2mGdiSubTblH(A2MTBL& at, int from, int nc, int hbf)
{
    A2MPAR  *ap;
    int     i, j, h = 0, ch;

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_hbf != hbf) continue;
	if(at.at_tls[i].atl_type) {
	    h += WprLOGY / 10;
	    continue;
	    }
	ch = 0;
	ap = at.at_tls[i].atl_tcs[0].atc_par.get();
	if(ap) ch = ap->ap_h;
	for(j = 0 ; j < nc ; j++) {
	    ap = at.at_tls[i].atl_tcs[from + j].atc_par.get();
	    if(ap) ch = _max_(ch, ap->ap_h);
	    }
	h += ch;
	if(hbf == 1 && at.at_break) break; /* Body1 */
	}

    return(h + WprLOGY / 20);
}

/*NH*/
static int A2mGdiCalcTblW(A2MTBL& at, int from, int nc)
{
    int     i, w = 0;

    w = at.at_ws[0];
    for(i = 0 ; i < nc ; i++) w += at.at_ws[from + i];
    return(w);
}

/*NH*/
int A2MGDI::write_tbl_hbf_lines(A2MTBL& at, int from, int nc, int hbf, int i, int wr)
{
    int     j, cx, ch, w, hmin = 0, cy = gd_cury;
    int     b = at.at_border;

    if(b < 0) b = A2M_GDI_TBORDER;

    w = A2mGdiCalcTblW(at, from, nc);

    if(from + nc >= at.at_nc) hmin += A2mGdiTblFootnoteH(at);
    hmin += A2mGdiSubTblH(at, from, nc, 2);

    for( ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_hbf != hbf) continue;
	cx = 0;
	ch = 0;
	if(at.at_tls[i].atl_type) {
	    if(wr) {
		WprSetPen(1, A2mPtsToPix(1), 0);
		WprSetBrush(2);
		WprRectangle(gd_margx,
			     gd_margy + cy + WprLOGY / 20, w, 1);
		}
	    cy += WprLOGY / 10;
	    continue;
	    }
	write_tbl_cell(at, i, from, -from, nc, cx, cy, ch, wr);
	for(j = 0 ; j < nc ; j++)
	    write_tbl_cell(at, i, from, j, nc, cx, cy, ch, wr);

	cy += ch;
	if(hbf == 1 && hmin + cy > gd_h) {
	    i++;
	    break;
	    }
	}

    if(cy == gd_cury) return(i);
    if(!wr) {
	WprSetPen(1, A2mPtsToPix(b), 0);
	if(A2M_GDI_COLOR) WprSetColor(at.at_shadcol[hbf % 2]);
	else              WprSetColor(0); /* JMP 24-02-98 */
	WprSetBrush(at.at_shadbrush[hbf % 2]);
	WprRectangle(gd_margx, gd_margy + gd_cury,
				w, cy - gd_cury + WprLOGY / 20);
	WprSetColor(0);
	}
    else gd_cury = cy + WprLOGY / 20;
    return(i);
}

/*NH*/
void A2MGDI::write_tbl_hbf(A2MTBL& at, int from, int nc, int hbf)
{
    int     line1 = 0;

    while(1) {
	write_tbl_hbf_lines(at, from, nc, hbf, line1, 0);
	line1 = write_tbl_hbf_lines(at, from, nc, hbf, line1, 1);
	if(line1 >= (int)at.at_tls.size()) break;
	form_feed();
	write_tbl_hbf_lines(at, from, nc, 0, 0, 0);
	write_tbl_hbf_lines(at, from, nc, 0, 0, 1);
	}
}

/*NH*/
void A2MGDI::write_tbl_cell(A2MTBL& at, int line, int from, int j, int nc, int& cx, int cy, int& ch, int wr)
{
    A2MTC   *tc = &at.at_tls[line].atl_tcs[from + j];
    A2MPAR  *ap = tc->atc_par.get();
    int     cw = 0, k, ncells, marg = WprLOGX / 20, just;

    if(ap == 0) return;
    ncells = tc->atc_ncells;
    if(from == -j && from > 1) {
	ncells -= from;
	cw = at.at_ws[0];
	j = 0;
	}
    for(k = 0 ; k < ncells && k + j < nc; k++)
	    cw += at.at_ws[from + j + k];

    just = tc->atc_center;                             /* JMP 28-01-99 */
    if(tc->atc_center == 5) just = ap->ap_ppr.pp_just; /* JMP 28-01-99 */
    if(tc->atc_center >= 6) just -= 6; /* JMP 17-03-00 */
    if(wr) write_par(*ap, cx + marg, cy, cw - 2 * marg, just);

    if(ch < ap->ap_h) ch = ap->ap_h;
    cx += cw;
}

/*NH*/
void A2MGDI::write_sub_tbl(A2MTBL& at, int from, int nc, int w)
{
    A2MPAR  *ap;
    int     hmin = 0;

    if(from == 1 || gd_cury == 0) hmin += A2mGdiTblTitleH(at);
    hmin += A2mGdiSubTblH(at, from, nc, 0);
    hmin += A2mGdiSubTblH(at, from, nc, 1);
    if(at.at_break == 0) hmin += A2mGdiSubTblH(at, from, nc, 2);
    if(hmin + gd_cury > gd_h) form_feed();

    /* Print Title */
    if(from == 1 || gd_cury == 0) {
	ap = at.at_title.get();
	if(ap) {
	    if(gd_cury) gd_cury += ap->ap_spaceb;
	    write_par(*ap, 0, gd_cury, w, ap->ap_ppr.pp_just);
	    gd_cury += ap->ap_h + ap->ap_spacea;
	    }
	}

    write_tbl_hbf(at, from, nc, 0);
    write_tbl_hbf(at, from, nc, 1);
    write_tbl_hbf(at, from, nc, 2);

    /* Print Footnote */
    if(from + nc >= at.at_nc) {
	ap = at.at_footnote.get();
	if(ap) {
	    if(gd_cury) gd_cury += ap->ap_spaceb;
	    write_par(*ap, 0, gd_cury, w, ap->ap_ppr.pp_just);
	    gd_cury += ap->ap_h + ap->ap_spacea;
	    }
	}
}

/*NH*/
void A2MGDI::write_tbl(A2MTBL& at)
{
    int     from = 1, nc, w;

    if(at.at_nc == 1) {
	write_sub_tbl(at, 1, 0, gd_w);
	gd_cury += WprLOGY / 5;
	return;
	}

    while(from < at.at_nc) {
	w = at.at_ws[0];
	for(nc = 0 ; nc + from < at.at_nc ; nc++) {
	    w += at.at_ws[from + nc];
	    if(w > gd_w) break;
	    }
	if(nc == 0) nc = 1;
	write_sub_tbl(at, from, nc, gd_w);
	gd_cury += WprLOGY / 5;
	from += nc;
	}
}

/*NH*/
void A2MGDI::form_feed()
{
    if(gd_cury == 0) return;
    page_head();
    page_foot();
    WprFormFeed();
    gd_cury = 0;
    gd_curpage++;
}

/*NH*/
void A2MGDI::page_title(const std::string& txt, int yt, int yr, int just)
{
    char    buf[64];
    std::string line;

    if(txt.empty()) return;

    // the text comes from the input (.pghead, .pgfoot): only "%d" (with flags/width, e.g. "%3d")
    // is replaced by the page number and "%%" by "%" (it was used as the printf format)
    for(size_t i = 0 ; i < txt.size() ; i++) {
        if(txt[i] != '%') {
            line += txt[i];
            continue;
        }
        size_t j = txt.find_first_not_of("-+ #0123456789", i + 1);
        if(j != std::string::npos && txt[j] == 'd' && j - i < 10) {
            snprintf(buf, sizeof(buf), txt.substr(i, j - i + 1).c_str(), gd_curpage);
            line += buf;
            i = j;
        }
        else if(j == i + 1 && txt[j] == '%') {
            line += '%';
            i = j;
        }
        else
            line += '%';
    }
    A2MPAR  par(ou_pprs, "PageNum");
    A2MPAR  *ap = &par;
    A2mSupdbl(line, 1);
    ap->add_line(line);
    A2mGdiPrepPar1(*ap);
    A2mGdiPrepPar2(*ap, gd_w);

    WprSetPen(1, 1, 0);
    WprSetBrush(2);
    WprRectangle(gd_margx, yr + gd_margy, gd_w, 1);

    write_par(*ap, 0, yt - ap->ap_h, gd_w, just);
}

/*NH*/
void A2MGDI::page_head()
{
    page_title(A2M_PGHEAD.value_or(""), -2 * gd_margy/3, -gd_margy/3, 1);
}

/*NH*/
void A2MGDI::page_foot()
{
    page_title(A2M_PGFOOT.value_or(""), gd_h + (5 * gd_margy) / 3,
			     gd_h + (7 * gd_margy) / 6,   2);
}


/* ================================================================
Fixe la valeur des variables globales avant l'impression d'un fichier
a2m en se basant sur les définitions du fichier .ini associé.

Les sections [A2M] et [GDI] du fichier .ini sont interprétées.

&EN filename = nom du fichier .ini

La syntaxe des fichiers a2m est décrite dans un chapitre spécifique.

&TI Fichier a2m.ini
───────────────
Le fichier a2m.ini (ou un autre) contient des paramètres pour
l'impression et la lecture du fichier a2m. Pour que ces paramètres
soient pris en compte par le programme A2mToGdi(), il faut appeler la
fonction A2mGdiReadIni(filename) avant de lancer la fonction
d'interprétation et d'impression.

&CO
    #include <s_a2m.h>

    A2mGdiReadIni("myfile.ini");
    A2mToGdi(0L, 1, "Job Title", "myfile.a2m");
&TX

&SA A2mToGdi(), A2mToRtf(), A2mToMif(), A2mToHtml(), A2mPrintError()
==================================================================== */

int A2mGdiReadIni(const std::string& filename)
{
    U_ch    buf[255];


    A2mReadA2mIni(filename);
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"PGHEAD", buf, 255) == 0)
	A2M_PGHEAD = std::string((char *)buf);
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"PGFOOT", buf, 255) == 0)
	A2M_PGFOOT = std::string((char *)buf);
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"FONTFAMILY", buf, 255) == 0)
	A2M_FONTFAMILY = buf[0];

    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"FONTSIZE",       &A2M_FONTSIZE);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"FONTINCR",       &A2M_FONTINCR);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"TABLEFONTSIZE",  &A2M_TFONTSIZE);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"NUMBERING",      &A2M_NUMBERS);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"LMARGIN",        &A2M_GDI_LMARG);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"RMARGIN",        &A2M_GDI_RMARG);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"TMARGIN",        &A2M_GDI_TMARG);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"BMARGIN",        &A2M_GDI_BMARG);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"COLOR",          &A2M_GDI_COLOR);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"GDI", (U_ch *)"TABLEBORDER",    &A2M_GDI_TBORDER);

    return(0);
}

/*************** GRAPHICS **********************/

#define A2M_STD_COLOR 4

/*NH*/
static void A2mGdiPrepGrf(A2MGRF& ag)
{
    ag.ag_spacea = (8 * WprLOGY) / 72;
    ag.ag_spaceb = (8 * WprLOGY) / 72;
    ag.ag_w      = (ag.ag_size[0] * WprLOGX) / 2.54;
    ag.ag_h      = (ag.ag_size[1] * WprLOGY) / 2.54;

    if(ag.ag_title) {
	A2mGdiPrepPar1(*ag.ag_title);
	A2mGdiPrepPar2(*ag.ag_title, ag.ag_w);
	}
    if(ag.ag_footnote) {
	A2mGdiPrepPar1(*ag.ag_footnote);
	A2mGdiPrepPar2(*ag.ag_footnote, ag.ag_w);
	}
}

/**
 *  @brief Windows GDI graph device.
 */
struct A2MGDIDEV : A2MGRFDEV
{
    explicit A2MGDIDEV(A2MGDI& gdi) : out(gdi) {}

    void init(A2MGRF& ag) override;
    void end(A2MGRF& ag) override;
    void line(int axis, double x1, double y1, double x2, double y2, int props) override;
    void par(int axis, double x, double y, A2MPAR& par, const std::string& align, const std::string& color) override;
    void box(int axis, double x, double y, double w, double h, int props) override;
    void poly_line(int axis, std::span<const double> vals, int props) override;

private:
    A2MGDI& out;            /* GDI output in which the graph is printed */
    int     gr_w = 0;       /* Width and height of the graph (pixels) */
    int     gr_h = 0;

    void to_pixels(double x1, double y1, int& gx1, int& gy1);
};

/*NH*/
void A2MGDI::write_grf(A2MGRF& ag)
{
    A2MGDIDEV dev(*this);
    ag.print(dev);
}

/*NH*/
// coordinates of the graph (points) -> pixels
void A2MGDIDEV::to_pixels(double x1, double y1, int& gx1, int& gy1)
{
    gx1 = out.gd_margx + (x1 * WprLOGX) / 72;
    gy1 = out.gd_margy + out.gd_cury + gr_h - (y1 * WprLOGY) / 72;  // vertical resolution (was WprLOGX)
}

/*NH*/
void A2MGDIDEV::init(A2MGRF& ag)
{
    if(ag.ag_title) {          /* JMP 19-02-98 */
	out.write_par(*ag.ag_title, 0, out.gd_cury, ag.ag_w, ag.ag_title->ap_ppr.pp_just);  /* JMP 24-02-98 */
	out.gd_cury += ag.ag_title->ap_h + ag.ag_title->ap_spacea;
	}
    gr_w = ag.ag_w;
    gr_h = ag.ag_h;
    WprSetPen(1, A2mPtsToPix(ag.ag_box), 0); /* JMP 20-02-98 */
    WprSetBrush(ag.ag_fillbrush); /* JMP 20-02-98 */
    if(A2M_GDI_COLOR) WprSetColor(ag.ag_fillcolor);  /* JMP 20-02-98 */
    else              WprSetColor(0); /* JMP 24-02-98 */
    if(ag.ag_fillbrush || ag.ag_box) /* JMP 20-02-98 */
       WprRectangle(out.gd_margx, out.gd_margy + out.gd_cury,
		 gr_w, gr_h);
}

/*NH*/
void A2MGDIDEV::end(A2MGRF& ag)
{
    if(ag.ag_footnote == 0) return;
    out.gd_cury += ag.ag_h + ag.ag_footnote->ap_spaceb;
    out.write_par(*ag.ag_footnote, 0, out.gd_cury, ag.ag_w, -1);
    out.gd_cury += ag.ag_footnote->ap_h;
}

/*NH*/
void A2MGDIDEV::line(int axis, double x1, double y1, double x2, double y2, int props)
{
    int     gx1, gy1, gx2, gy2;


    switch(axis) {
	case -1 : break;
	case  0 : x1 += GR_X_0; y1 += GR_Y_0;
		  x2 += GR_X_0; y2 += GR_Y_0;
		  break;
	default : x1 += GR_X_0; y1 += GR_Z_0;
		  x2 += GR_X_0; y2 += GR_Z_0;
		  break;
    }

    A2mGdiSetPen(props);
    to_pixels(x1, y1, gx1, gy1);
    to_pixels(x2, y2, gx2, gy2);
    WprLine(gx1, gy1, gx2, gy2);
}

/*NH*/
void A2MGDIDEV::par(int axis, double x, double y, A2MPAR& par, const std::string& align, const std::string& color)
{
    int     gx1, gy1;

    switch(axis) {
	case -1 : break;
	case  0 : x += GR_X_0; y += GR_Y_0; break;
	default : x += GR_X_0; y += GR_Z_0;
    }

    y += A2M_FONTSIZE / 3;
    to_pixels(x, y, gx1, gy1);
    gx1 -= out.gd_margx;
    gy1 -= out.gd_margy;

    A2mGdiPrepPar1(par);
    A2mGdiPrepPar2(par, gr_w);
    par.ap_spaceb = 0;
    par.ap_lmarg = 0;
    switch(align[0]) {
	case 'L' : break;
	case 'C' : gx1 -= par.ap_w / 2; break;
	case 'R' : gx1 -= par.ap_w; break;
	}

    gy1 -= par.ap_h / 2;
    out.write_par(par, gx1, gy1, par.ap_w, -1);
}

/*NH*/
void A2MGDIDEV::box(int axis, double x, double y, double w, double h, int props)
{
    double      y_0 = 0;
    int         gx1, gy1, gx2, gy2;


    switch(axis) {
	case -1 : break;
	case  0 : x += GR_X_0; y_0 = GR_Y_0; break;
	default : x += GR_X_0; y_0 = GR_Z_0; break;
    }

    if(h < 0) {h = -h; y -= h;}
    if(w < 0) {w = -w; x -= w;}

    to_pixels(x,     y_0 + y,     gx1, gy1);
    to_pixels(x + w, y_0 + y + h, gx2, gy2);
    A2mGdiSetPen(0);
    A2mGdiSetBrush(props);
/*    WprSetBrush(props + 2);
    WprSetColor(props + 2);
/* JMP 19-02-98 */
    WprRectangle(gx1, gy1, gx2 - gx1, gy2 - gy1);
}

/*NH*/
// vals: x,y pairs
void A2MGDIDEV::poly_line(int axis, std::span<const double> vals, int props)
{
    int     i;
    int     nobs = (int)vals.size() / 2;
    double  y_0;
    std::vector<long> lvals(nobs * 2);

    if(axis == 0) y_0 = GR_Y_0;
    else y_0 = GR_Z_0;

    A2mGdiSetPen(props);

    for(i = 0; i < nobs; i++) {
	int gx, gy;
	to_pixels(GR_X_0 + vals[i * 2], y_0 + vals[i * 2 + 1], gx, gy);
	lvals[i * 2] = gx;
	lvals[i * 2 + 1] = gy;
	}
    WprPolyline(lvals.data(), nobs);
}

/*********** TEMPORARY OBJECTS ******************/

/*NH*/
static void A2mGdiSetBrush(int props)
{
    int     col, brush;

    if(A2M_GDI_COLOR) {
	switch(props) {
	    case 1 : col = 2; brush = 8; break;
	    case 2 : col = 3; brush = 8; break;
	    case 3 : col = 4; brush = 8; break;
	    case 4 : col = 5; brush = 8; break;
	    case 5 : col = 6; brush = 8; break;
	    case 6 : col = 7; brush = 8; break;
	    case 7 : col = 2; brush = 5; break;
	    case 8 : col = 3; brush = 5; break;
	    case 9 : col = 4; brush = 5; break;
	    case 10: col = 5; brush = 5; break;
	    case 11: col = 6; brush = 5; break;
	    case 12: col = 7; brush = 5; break;
	    default: col = 0; brush = 0; break; /* JMP 22-04-2004 */
	    }
	 }
    else {
	col = 0;
	switch(props) {
	    case 1 :  brush = 8; break;
	    case 2 :  brush = 5; break;
	    case 3 :  brush = 2; break;
	    case 4 :  brush = 7; break;
	    case 5 :  brush = 4; break;
	    case 6 :  brush = 1; break;
	    case 7 :  brush = 6; break;
	    case 8 :  brush = 3; break;
	    case 9 :  brush = 0; break;
	    case 10:  brush = 8; break;
	    case 11:  brush = 5; break;
	    case 12:  brush = 2; break;
	    default:  brush = 0; break; /* JMP 22-04-2004 */
	    }
	 }

    WprSetBrush(brush);
    WprSetColor(col);
}

/*NH*/
static void A2mGdiSetPen(int props)
{
    if(A2M_GDI_COLOR) {
	switch(props) {
	    case 1 : WprSetPen(1, A2mPtsToPix(1), 2); break;
	    case 2 : WprSetPen(1, A2mPtsToPix(1), 3); break;
	    case 3 : WprSetPen(1, A2mPtsToPix(1), 4); break;
	    case 4 : WprSetPen(1, A2mPtsToPix(1), 5); break;
	    case 5 : WprSetPen(1, A2mPtsToPix(1), 6); break;
	    case 6 : WprSetPen(1, A2mPtsToPix(1), 7); break;
	    case 7 : WprSetPen(2, A2mPtsToPix(1), 2); break;
	    case 8 : WprSetPen(2, A2mPtsToPix(1), 3); break;
	    case 9 : WprSetPen(2, A2mPtsToPix(1), 4); break;
	    case 10: WprSetPen(2, A2mPtsToPix(1), 5); break;
	    case 11: WprSetPen(2, A2mPtsToPix(1), 6); break;
	    case 12: WprSetPen(2, A2mPtsToPix(1), 7); break;
	    default: WprSetPen(1, 1, 0); break;
	    }
	}
    else {
	switch(props) {
	    case 1 : WprSetPen(1, A2mPtsToPix(1), 0); break;
	    case 2 : WprSetPen(1, A2mPtsToPix(2), 0); break;
	    case 3 : WprSetPen(2, A2mPtsToPix(1), 0); break;
	    case 4 : WprSetPen(3, A2mPtsToPix(1), 0); break;
	    case 5 : WprSetPen(4, A2mPtsToPix(1), 0); break;
	    case 6 : WprSetPen(5, A2mPtsToPix(1), 0); break;
	    case 7 : WprSetPen(1, A2mPtsToPix(3), 0); break;
	    case 8 : WprSetPen(1, A2mPtsToPix(4), 0); break;
	    case 9 : WprSetPen(2, A2mPtsToPix(1), 0); break;
	    case 10: WprSetPen(3, A2mPtsToPix(1), 0); break;
	    case 11: WprSetPen(4, A2mPtsToPix(1), 0); break;
	    case 12: WprSetPen(5, A2mPtsToPix(1), 0); break;
	    default: WprSetPen(1, 1, 0); break;
	    }
	}
}

#endif


