/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"

#ifndef _WIN32

/*NH*/
int A2mToGdiPrinter(void)
{
    return(-1);
}

#else

extern int A2M_CUROBJ;

static void A2mGdiPrepPar2(A2MPAR& ap, int w);
static int A2mGdiCalcLineWH(A2MSTRLIST& as, int from, int& w, int& h);
static void A2mGdiCalcRect(A2MPAR& ap, int marg);
static void A2mGdiCalcSubRect(A2MSTRLIST& as, int from, int to, long& w, long& h);
static void A2mGdiPrepTbl2(A2MTBL& at);
static int A2mGdiTblTitleH(A2MTBL& at);
static int A2mGdiTblFootnoteH(A2MTBL& at);
static int A2mGdiCalcTblW(A2MTBL& at, int from, int nc);

/**
 *  @brief Printer output (ask: displays the dialog box of the printer). The title of the job (ou_outfile)
 *         is not used: the print jobs are always named "Wscr4".
 */
struct A2MGDIPRT : A2MGDI
{
    HWND    gp_owner;       /* Owner window of the dialog box */

    A2MGDIPRT(HWND hWndOwner) : gp_owner(hWndOwner) {}

protected:
    int init(int ask) override
    {
        if(gd_prt.open(gp_owner, ask != 0)) return(-1);

        gd_margx = gd_prt.logx / 2;             /* 0.5" marges gauche et droite */
        gd_margy = gd_prt.logy / 4;             /* 0.25" marges haut et bas */
        gd_w = gd_prt.horzres - gd_prt.logx;        /* 0.5" marges gauche et droite */
        gd_h = gd_prt.vertres - 3 * gd_margy;   /* 0.25" marges haut, 0.5" bas */
        return(0);
    }

    void close() override { gd_prt.close(); }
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

&TI Variables globales
----------------------
Les variables globales suivantes peuvent être modifiées dans le programme.

&IT Variables influençant la lecture du fichier
-----------------------------------------------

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

&SA A2mToRtf(), A2mToMif(),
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
	    prep_par1(*ap);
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
	    prep_tbl1(*at);
	    prep_tbl_ws(*at, gd_w);
	    A2mGdiPrepTbl2(*at);
	    calc_tbl_h(*at);

	    if(at->at_break)
		ao.ao_h = sub_tbl_h(*at, 1, at->at_nc - 1, 0) +
			   sub_tbl_h(*at, 1, at->at_nc - 1, 1);
	    else
		ao.ao_h = at->at_h;

	    ao.ao_h1 = 0;
	    ao.ao_spaceb = at->at_spaceb;
	    ao.ao_spacea = at->at_spacea;
	    ao.ao_newpage = at->at_newpage;  /* JMP 08-09-97 */
	    break;

	case A2M_GRF :
	    ag = ao.get<A2MGRF>();
	    prep_grf(*ag);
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
	    if(ago->ag_y >= 0) gd_cury  = (ago->ag_y / 2.54) * gd_prt.logy - gd_prt.offsety - gd_margy;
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
	gd_margx = (am.am_left / 2.54) * gd_prt.logx - gd_prt.offsetx;
	if(gd_margx < 0) gd_margx = 0;
	gd_w = gd_prt.horzres - gd_margx - gd_margx2;
	if(gd_w <= 50) {
	    gd_margx = gd_prt.horzres - gd_margx2 - gd_prt.logx / 2;
	    gd_w = gd_prt.horzres - gd_margx - gd_margx2;
	    }
	}

    if(am.am_right >= 0) {
	gd_margx2 = (am.am_right / 2.54) * gd_prt.logx - gd_prt.offsetx;
	if(gd_margx2 < 0) gd_margx2 = 0;
	gd_w = gd_prt.horzres - gd_margx - gd_margx2;
	if(gd_w <= 50) {
	    gd_margx2 = gd_prt.horzres - gd_margx - gd_prt.logx / 2;
	    gd_w = gd_prt.horzres - gd_margx - gd_margx2;
	    }
	}
}

/*NH*/
void A2MGDI::prep_par1(A2MPAR& ap)
{
    A2MPPR  *pp;

    if(ap.ap_strs.no_line()) return;
    ap.split_strs();
    calc_sizes(ap);
    pp = &(ap.ap_ppr);
    ap.ap_spacea = (pp->pp_spacea * gd_prt.logy) / 72;
    ap.ap_spaceb = (pp->pp_spaceb * gd_prt.logy) / 72;
    ap.ap_lmarg = (pp->pp_lmarg * gd_prt.logx) / 72;
}

/*NH*/
static void A2mGdiPrepPar2(A2MPAR& ap, int w)
{
    if(ap.ap_as2.empty()) return;

    A2mGdiCalcRect(ap, w - ap.ap_lmarg);
}

/*NH*/
int A2MGDI::pts_to_pix(int pts) const
{
    return((gd_prt.logx * pts) / 72);
}

/*NH*/
void A2MGDI::write_par(A2MPAR& ap, int x, int y, int w, int just)
{
    int     i, bulw, bulh, bulm, lw, lh, pos;

    if(ap.ap_as2.empty()) return;

    if(ap.ap_ppr.pp_bullet) {
	bulm = (8 * gd_prt.logx) / 72;
	bulw = (2 * gd_prt.logx) / 72;
	bulh = (2 * gd_prt.logy) / 72;
	gd_prt.set_pen(1, pts_to_pix(2), 0);
	gd_prt.set_brush(2);
	gd_prt.rectangle(gd_margx + x + ap.ap_lmarg - bulm,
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

    gd_prt.set_pen(type, pts_to_pix(1), 0);
//    gd_prt.line(gd_margx, gd_cury, gd_margx + gd_w, gd_cury);
    gd_prt.line(0, gd_cury, gd_prt.horzres, gd_cury);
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
	    set_font(as[i].as_fnt);
	    cy = y;
	    if(as[i].as_fnt.af_pos) cy += as[i].as_fnt.af_pos * as[i].as_h / 2;
	    gd_prt.print_string(gd_margx + x,
			   gd_margy + cy, as[i].as_txt);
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
void A2MGDI::set_font(A2MFNT& fnt)
{
    int     size = fnt.af_size;

/*    if(fnt->af_sub || fnt->af_sup) size = (3 * size) / 5; */
    if(A2M_GDI_COLOR) gd_prt.set_color(fnt.af_color);
    else              gd_prt.set_color(0);                 /* JMP 24-02-98 */
    gd_prt.set_font(fnt.af_family, size,
	       fnt.af_bold, fnt.af_italic, fnt.af_underline + 2 * fnt.af_strike); /* JMP 11-04-00 */
}

/*NH*/
void A2MGDI::calc_sizes(A2MPAR& ap)
{
    int     i;
    long    wmin = ap.ap_lmarg, wmax = ap.ap_lmarg;
    SIZE    size;
    A2MSTRLIST& as = ap.ap_as2;

    ap.ap_w = ap.ap_h = 0;
    ap.ap_wmin = ap.ap_wmax = 0;
    for(i = 0 ; i < as.size() ; i++) {
	as[i].as_w = as[i].as_h = 0;
	switch(as[i].as_type) {
	    case A2M_TEXT :
		if(as[i].as_txt.empty()) continue;
		set_font(as[i].as_fnt);
		size = gd_prt.string_size(as[i].as_txt);
		as[i].as_w = size.cx;
		as[i].as_h = size.cy;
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
	set_font(ap.ap_ppr.pp_fnt);
	ap.ap_h = (short)gd_prt.string_size("I").cy;
	}
}

/****************** TABLES ************************/

/*NH*/
void A2MGDI::prep_tbl1(A2MTBL& at)
{
    A2MTC   *tc;
    int     i, j;

    if(at.at_title) prep_par1(*at.at_title);
    if(at.at_footnote) prep_par1(*at.at_footnote);

    if(at.at_tspacea > -10000)
	at.at_spacea = (at.at_tspacea * gd_prt.logy) / 72;
    else
	at.at_spacea = (4 * gd_prt.logy) / 72;

    if(at.at_tspaceb > -10000)
	at.at_spaceb = (at.at_tspaceb * gd_prt.logy) / 72;
    else
	at.at_spaceb = (2 * gd_prt.logy) / 72;

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_type) continue;
	for(j = 0 ; j < at.at_nc ; j++) {
	    tc = &at.at_tls[i].atl_tcs[j];
	    if(tc->atc_par) {
		prep_par1(*tc->atc_par);
		tc->atc_par->ap_spacea = 0;
		tc->atc_par->ap_spaceb = 0;
		tc->atc_w = tc->atc_par->ap_w;
		}
	    }
	}
}


/*NH*/
void A2MGDI::prep_tbl_ws(A2MTBL& at, int w)
{
    A2MTC   *tc;
    A2MPAR  *ap;
    int     i, j, maxw;
    int     totw = 0, marg = gd_prt.logx / 20;

    if(at.at_title) A2mGdiPrepPar2(*at.at_title, w);
    if(at.at_footnote) A2mGdiPrepPar2(*at.at_footnote, w);

    /* Calcul des largeurs en pix de chaque colonne */
    at.at_ws.assign(at.at_nc, 0);
    if(!at.at_widths.empty()) {
	for(i = 0 ; i < at.at_nc ; i++)
	    at.at_ws[i] = (at.at_widths[i] / 2.54) * gd_prt.logx;
	}
    else {
	for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	    if(at.at_tls[i].atl_type) continue;
	    for(j = 0 ; j < at.at_nc ; j++) {
		tc = &at.at_tls[i].atl_tcs[j];
		ap = tc->atc_par.get();
		if(ap && tc->atc_ncells == 1) {
		    at.at_ws[j] = std::max<int>(at.at_ws[j], (ap->ap_wmax + ap->ap_lmarg + 2 * marg));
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
		    at.at_ws[j] = std::max<int>(at.at_ws[j], (ap->ap_wmin + ap->ap_lmarg + 2 * marg));
		// at.at_ws[j] = std::min<int>(at.at_ws[j], ap->ap_wmax);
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
void A2MGDI::calc_tbl_h(A2MTBL& at)
{
    A2MTC   *tc;
    A2MPAR  *ap;
    int     i, j, h = 0, lh;

    h += A2mGdiTblTitleH(at);

    at.at_hhead = at.at_hfoot = at.at_hbody = at.at_hbody1 = 0;
    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_type) {
	    lh = gd_prt.logy / 10;
	    }
	else {
	    lh = 0;
	    for(j = 0 ; j < at.at_nc ; j++) {
		ap = at.at_tls[i].atl_tcs[j].atc_par.get();
		if(ap) lh = std::max<int>(lh, ap->ap_h);
		}
	    }
	h += lh;
	switch(at.at_tls[i].atl_hbf) {
	    case 0 : at.at_hhead += lh; break;
	    case 2 : at.at_hfoot += lh; break;
	    default: at.at_hbody += lh;
		     at.at_hbody1 = std::max<int>(at.at_hbody1, lh);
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
int A2MGDI::sub_tbl_h(A2MTBL& at, int from, int nc, int hbf)
{
    A2MPAR  *ap;
    int     i, j, h = 0, ch;

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_hbf != hbf) continue;
	if(at.at_tls[i].atl_type) {
	    h += gd_prt.logy / 10;
	    continue;
	    }
	ch = 0;
	ap = at.at_tls[i].atl_tcs[0].atc_par.get();
	if(ap) ch = ap->ap_h;
	for(j = 0 ; j < nc ; j++) {
	    ap = at.at_tls[i].atl_tcs[from + j].atc_par.get();
	    if(ap) ch = std::max<int>(ch, ap->ap_h);
	    }
	h += ch;
	if(hbf == 1 && at.at_break) break; /* Body1 */
	}

    return(h + gd_prt.logy / 20);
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
    hmin += sub_tbl_h(at, from, nc, 2);

    for( ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_hbf != hbf) continue;
	cx = 0;
	ch = 0;
	if(at.at_tls[i].atl_type) {
	    if(wr) {
		gd_prt.set_pen(1, pts_to_pix(1), 0);
		gd_prt.set_brush(2);
		gd_prt.rectangle(gd_margx,
			     gd_margy + cy + gd_prt.logy / 20, w, 1);
		}
	    cy += gd_prt.logy / 10;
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
	gd_prt.set_pen(1, pts_to_pix(b), 0);
	if(A2M_GDI_COLOR) gd_prt.set_color(at.at_shadcol[hbf % 2]);
	else              gd_prt.set_color(0); /* JMP 24-02-98 */
	gd_prt.set_brush(at.at_shadbrush[hbf % 2]);
	gd_prt.rectangle(gd_margx, gd_margy + gd_cury,
				w, cy - gd_cury + gd_prt.logy / 20);
	gd_prt.set_color(0);
	}
    else gd_cury = cy + gd_prt.logy / 20;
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
    int     cw = 0, k, ncells, marg = gd_prt.logx / 20, just;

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
    hmin += sub_tbl_h(at, from, nc, 0);
    hmin += sub_tbl_h(at, from, nc, 1);
    if(at.at_break == 0) hmin += sub_tbl_h(at, from, nc, 2);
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
	gd_cury += gd_prt.logy / 5;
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
	gd_cury += gd_prt.logy / 5;
	from += nc;
	}
}

/*NH*/
void A2MGDI::form_feed()
{
    if(gd_cury == 0) return;
    page_head();
    page_foot();
    gd_prt.form_feed();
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
    prep_par1(*ap);
    A2mGdiPrepPar2(*ap, gd_w);

    gd_prt.set_pen(1, 1, 0);
    gd_prt.set_brush(2);
    gd_prt.rectangle(gd_margx, yr + gd_margy, gd_w, 1);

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

/*************** GRAPHICS **********************/

#define A2M_STD_COLOR 4

/*NH*/
void A2MGDI::prep_grf(A2MGRF& ag)
{
    ag.ag_spacea = (8 * gd_prt.logy) / 72;
    ag.ag_spaceb = (8 * gd_prt.logy) / 72;
    ag.ag_w      = (ag.ag_size[0] * gd_prt.logx) / 2.54;
    ag.ag_h      = (ag.ag_size[1] * gd_prt.logy) / 2.54;

    if(ag.ag_title) {
	prep_par1(*ag.ag_title);
	A2mGdiPrepPar2(*ag.ag_title, ag.ag_w);
	}
    if(ag.ag_footnote) {
	prep_par1(*ag.ag_footnote);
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
    gx1 = out.gd_margx + (x1 * out.gd_prt.logx) / 72;
    gy1 = out.gd_margy + out.gd_cury + gr_h - (y1 * out.gd_prt.logy) / 72;  // vertical resolution (was out.gd_prt.logx)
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
    out.gd_prt.set_pen(1, out.pts_to_pix(ag.ag_box), 0); /* JMP 20-02-98 */
    out.gd_prt.set_brush(ag.ag_fillbrush); /* JMP 20-02-98 */
    if(A2M_GDI_COLOR) out.gd_prt.set_color(ag.ag_fillcolor);  /* JMP 20-02-98 */
    else              out.gd_prt.set_color(0); /* JMP 24-02-98 */
    if(ag.ag_fillbrush || ag.ag_box) /* JMP 20-02-98 */
       out.gd_prt.rectangle(out.gd_margx, out.gd_margy + out.gd_cury,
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

    out.set_pen(props);
    to_pixels(x1, y1, gx1, gy1);
    to_pixels(x2, y2, gx2, gy2);
    out.gd_prt.line(gx1, gy1, gx2, gy2);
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

    out.prep_par1(par);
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
    out.set_pen(0);
    out.set_brush(props);
    out.gd_prt.rectangle(gx1, gy1, gx2 - gx1, gy2 - gy1);
}

/*NH*/
// vals: x,y pairs
void A2MGDIDEV::poly_line(int axis, std::span<const double> vals, int props)
{
    int     i;
    int     nobs = (int)vals.size() / 2;
    double  y_0;
    std::vector<POINT> points(nobs);

    if(axis == 0) y_0 = GR_Y_0;
    else y_0 = GR_Z_0;

    out.set_pen(props);

    for(i = 0; i < nobs; i++) {
	int gx, gy;
	to_pixels(GR_X_0 + vals[i * 2], y_0 + vals[i * 2 + 1], gx, gy);
	points[i] = {gx, gy};
	}
    out.gd_prt.polyline(points);
}

/*********** TEMPORARY OBJECTS ******************/

/*NH*/
void A2MGDI::set_brush(int props)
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

    gd_prt.set_brush(brush);
    gd_prt.set_color(col);
}

/*NH*/
void A2MGDI::set_pen(int props)
{
    if(A2M_GDI_COLOR) {
	switch(props) {
	    case 1 : gd_prt.set_pen(1, pts_to_pix(1), 2); break;
	    case 2 : gd_prt.set_pen(1, pts_to_pix(1), 3); break;
	    case 3 : gd_prt.set_pen(1, pts_to_pix(1), 4); break;
	    case 4 : gd_prt.set_pen(1, pts_to_pix(1), 5); break;
	    case 5 : gd_prt.set_pen(1, pts_to_pix(1), 6); break;
	    case 6 : gd_prt.set_pen(1, pts_to_pix(1), 7); break;
	    case 7 : gd_prt.set_pen(2, pts_to_pix(1), 2); break;
	    case 8 : gd_prt.set_pen(2, pts_to_pix(1), 3); break;
	    case 9 : gd_prt.set_pen(2, pts_to_pix(1), 4); break;
	    case 10: gd_prt.set_pen(2, pts_to_pix(1), 5); break;
	    case 11: gd_prt.set_pen(2, pts_to_pix(1), 6); break;
	    case 12: gd_prt.set_pen(2, pts_to_pix(1), 7); break;
	    default: gd_prt.set_pen(1, 1, 0); break;
	    }
	}
    else {
	switch(props) {
	    case 1 : gd_prt.set_pen(1, pts_to_pix(1), 0); break;
	    case 2 : gd_prt.set_pen(1, pts_to_pix(2), 0); break;
	    case 3 : gd_prt.set_pen(2, pts_to_pix(1), 0); break;
	    case 4 : gd_prt.set_pen(3, pts_to_pix(1), 0); break;
	    case 5 : gd_prt.set_pen(4, pts_to_pix(1), 0); break;
	    case 6 : gd_prt.set_pen(5, pts_to_pix(1), 0); break;
	    case 7 : gd_prt.set_pen(1, pts_to_pix(3), 0); break;
	    case 8 : gd_prt.set_pen(1, pts_to_pix(4), 0); break;
	    case 9 : gd_prt.set_pen(2, pts_to_pix(1), 0); break;
	    case 10: gd_prt.set_pen(3, pts_to_pix(1), 0); break;
	    case 11: gd_prt.set_pen(4, pts_to_pix(1), 0); break;
	    case 12: gd_prt.set_pen(5, pts_to_pix(1), 0); break;
	    default: gd_prt.set_pen(1, 1, 0); break;
	    }
	}
}

#endif


