/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"
#ifndef UNIX
#include <io.h>
#endif

extern int A2MGRFBARCURRENT;
extern int A2MGRFBARNB;

/* Paramétre général */

/********** PARAMETRES ************/

/* Public */
int    A2M_FRM_GIFTOBMP = 0; /* JMP 01-04-03 */
int    A2M_FRM_GIFTOPNG = 0; /* JMP 23-08-2015 */
double A2M_FRM_BRECT[2] = {9.33, 6.4}; /* cm */  /* JMP 25-02-99 */
int    A2M_FRM_DPI = 120;               /* JMP 18-02-99 */
double A2M_FRM_PENWIDTH = 2.0;          /* JMP 18-02-99 */
//char   *A2M_FRM_BASEFONT = "Trebuchet MS"; /* JMP 21-11-2011 */
char   *A2M_FRM_BASEFONT = "Arial"; /* JMP 05-01-2017 */

/* Private */
int A2mFrColorCatalog(void);
int A2mFrPrintNewPage(A2MPAGE& apg);
char    *A2M_FRCOLORS[] = {
    "Black",
    "White",
    "Red",
    "Green",
    "Blue",
    "Cyan",
    "Magenta",
    "Yellow",
    "c1", "c2", "c3", "c5", "c6", "c7", "c8", "c9"
};

/*NH*/
/*NH*/
// opens outfile (with the extension ext if not empty) for writing; null on error
std::unique_ptr<FILE, A2MFCLOSE> A2mFrOpenFile(const std::string& outfile, const std::string& ext)
{
    std::string filename = ext.empty() ? outfile : A2mChangeExt(outfile, ext);
    return std::unique_ptr<FILE, A2MFCLOSE>(fopen(filename.c_str(), "w+"));
}

/*NH*/
int A2mFrUnlinkFiles(const std::string& outfile)
{
    std::remove(A2mChangeExt(outfile, "frt").c_str());
    std::remove(A2mChangeExt(outfile, "frw").c_str());
    
    return(0);
}

/* ================================================================
Interpréte le contenu d'un fichier a2m et génére un fichier .mif (Frame
Maker).

&EN a2mfile = nom du fichier a2m à interpréter
&EN outfile = nom du fichier mif à générer

&RT La fonction retourne 0 si le processus s'est bien déroulé, -1 sinon.

La syntaxe des fichiers a2m est décrite dans un chapitre spécifique.

&TI Fichier a2m.ini
-------------------
Le fichier a2m.ini (ou un autre) contient des paramétres pour
l'impression et la lecture du fichier a2m. Pour que ces paramétres
soient pris en compte par le programme A2mToMif(), il faut appeler la
fonction A2mFrmReadIni(filename) avant de lancer la fonction
d'interprétation et d'impression.

&CO
    #include <s_a2m.h>

    A2mFrmReadIni("myfile.ini");
    A2mToMif("myfile", "test.mif");
&TX

&TI Variables globales

Les variables globales décrites dans le fichier .ini peuvent également
étre modifiées dans le programme.

&IT Variables influenéant la lecture du fichier
-----------------------------------------------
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
-------------------------------------------
Ces variables sont définies dans la section [MAKER] du fichier .ini.

&EN int A2M_FONTSIZE = taille par défaut des caractéres dans les
    paragraphes (10 pts par défaut)
&EN int A2M_FONTINCR = incrément de taille de caractéres (2 par défaut)
&EN int A2M_FONTFAMILY = police de caractére par défaut ('H', 'T' ou 'C')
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

&EN int A2M_FRM_TCOLOR = 1 (dft) pour impression en couleur des
    tableaux, 0 en B/W
&EN int A2M_FRM_TBORDER = épaisseur des cadres des tableaux (1 par dft)
&EN int A2M_FRM_TCOL1 = largeur de la colonne 1 des tableaux en mm
	(dft 60)
&EN int A2M_FRM_TCOLN = largeur des autres colonnes des tableaux en mm
	(dft 15)
&EN int A2M_FRM_HLINES = 1 pour des lignes horizontales dans les
    tableaux (dft 0)
&EN int A2M_FRM_VLINES = 1 pour des lignes verticales dans les tableaux
    (dft 0)
&EN int A2M_FRM_REF = 1 générer des références dans le texte associé aux
    images, 0 sinon (dft 1)
&EN int A2M_FRM_TTITLE = 1 pour inclure le titre des tableaux dans le tableau

&RT
&EN 0 en cas de succés
&EN -1 si le fichier ne peut étre ouvert
&EN -2 si les fichiers output n'ont pé étre créés

&SA A2mFrmReadIni(), A2mToRtf(), A2mToGdi(), A2mToHtml(), A2mPrintError()
==================================================================== */

int A2mToMif(const std::string& a2mfile, const std::string& outfile)
{
    std::unique_ptr<A2MFILE> af;
    std::unique_ptr<A2MOBJ> ao;   // read_obj() result, moved to the *PrintObj() function

    af = std::make_unique<A2MFILE>(a2mfile, 0);
    if(!af->is_open()) return(-1);

    if(A2mFrInit(outfile)) {
        af.reset();
        return(-2);
    }

    while(1) {
        ao = af->read_obj();
        if(ao == 0) break;
        A2mFrPrintObj(std::move(ao));
    }

    A2mFrEnd(outfile, *af->af_pprs);
    af.reset();
    return(0);
}

/*NH*/
int A2mFrInit(const std::string& outfile)
{
    extern int A2M_CUROBJ;

    A2M_TBLID = A2M_FRAMEID = 1;
    A2M_CUROBJ = 1;
    A2MGRFOBJID = 1; // JMP 06/07/2022

    A2M_fdfrm = A2mFrOpenFile(outfile, "");
    A2M_fdtbl = A2mFrOpenFile(outfile, "frt");
    A2M_fdfrw = A2mFrOpenFile(outfile, "frw");
    if(!A2M_fdtbl || !A2M_fdfrw || !A2M_fdfrm) {
        // closes the files that could be opened
        A2M_fdfrm.reset();
        A2M_fdtbl.reset();
        A2M_fdfrw.reset();
        A2mFrUnlinkFiles(outfile);
        return(-2);
    }

    fprintf(A2M_fdfrm.get(), "<MIFFile 3.0> # created by SCR4/AL1\n");
    A2mFrFontCatalog();
    A2mFrColorCatalog();
    fprintf(A2M_fdfrm.get(), "<AFrames\n");
    return(0);
}

/*NH*/
// prints the object ao and frees it
int A2mFrPrintObj(std::unique_ptr<A2MOBJ> ao)
{
    char        msg[80];
    extern int  A2M_CUROBJ;

    sprintf(msg, "Printing Object %d", A2M_CUROBJ++);
    A2mMessage(msg);

    if(ao->ao_type == A2M_PAR)
        A2mFrPrintPar(*ao->get<A2MPAR>(), 0, 0, 0, 0, -1, "");

    if(ao->ao_type == A2M_TBL)
        A2mFrPrintTbl(*ao->get<A2MTBL>());

    if(ao->ao_type == A2M_GRF)
        A2mFrPrintGrf(*ao->get<A2MGRF>());

    if(ao->ao_type == A2M_PAGE)
        A2mFrPrintNewPage(*ao->get<A2MPAGE>());

    return(0);
}

/*NH*/
int A2mFrEnd(const std::string& outfile, const A2MPPRCAT& pprs)
{
    A2M_fdfrw.reset();
    A2M_fdtbl.reset();

    fprintf(A2M_fdfrm.get(), ">\n");
    A2mFrCatalogPar(pprs);
    fprintf(A2M_fdfrm.get(), "<Tbls\n");
    A2mFrCatFile(A2M_fdfrm.get(), outfile, "frt");
    fprintf(A2M_fdfrm.get(), ">\n");
    fprintf(A2M_fdfrm.get(), "<TextFlow\n");
    A2mFrCatFile(A2M_fdfrm.get(), outfile, "frw");
    fprintf(A2M_fdfrm.get(), ">\n"); /* JMP 04-12-06 */
    A2M_fdfrm.reset();
    A2mFrUnlinkFiles(outfile);
    return(0);
}

/*NH*/
int A2mFrPrintNewPage(A2MPAGE& apg)
{
    fprintf(A2M_fdfrw.get(), " <Para <Pgf <PgfTag `newpage'>> <ParaLine <String ` '> >>\n");
    /* JMP 17-01-02 */
    return(0);
}
/*NH*/
int A2mFrCalcBlc(A2MPAR& ap)
{
    /* GB 03/05/04 */
    if(ap.ap_strs.empty()) return(0);
    const std::string& txt = ap.ap_strs[0].as_txt;
    size_t  i = txt.find_first_not_of(' ');
    if(i == std::string::npos) return(0);
    return((int)i); /* JMP 07-04-08 */
}

/*NH*/
int A2mFrPrintPar(A2MPAR& ap, int dest, int shift, int tbl, int grf, int just, const std::string& var)
{
    FILE    *fd;
    int     i;
    //int     blc;

    if(ap.ap_strs.no_line()) return(0);
    ap.set_ppr();
    if(dest) fd = A2M_fdtbl.get();
    else     fd = A2M_fdfrw.get();

    if(shift) fprintf(fd, "     ");
    fprintf(fd, " <Para <Pgf <PgfTag `%s'> ", ap.ap_tag.c_str());

    /* SUPPR JMP 7/4/2008 pb frame et html
        blc = A2mFrCalcBlc(ap);
    */
    /* GB 03/05/04 */
    /*    if(blc != 0) fprintf(fd, " <PgfLIndent  %d pt>  <PgfFIndent  %d pt> ", 2* blc, 2* blc);
    SUPPR JMP 7/4/2008 pb frame et html
    */
    if(just >= 0 && just != ap.ap_ppr.pp_just) {  /* JMP 14-04-00 */
        fprintf(fd, "<PgfAlignment ");
        switch(just) {
            case 1 :
                fprintf(fd, "Center>");
                break;
            case 2 :
                fprintf(fd, "Right>");
                break;
            case 3 :
                fprintf(fd, "Left>");
                break; /* JMP 14-04-00 */
            case 4 :
                fprintf(fd, "LeftRight>");
                break;
            default:
                fprintf(fd, "Left>");
                break;
        }
    }

    fprintf(fd, "> <ParaLine ");
    for(i = 0 ; i < ap.ap_strs.size() ; i++)
        A2mFrPrintStr(fd, ap, i);

    if(!var.empty()) fprintf(fd, "\n    <Variable <VariableName `%s'>>\n", var.c_str());

    if(shift) fprintf(fd, "     ");
    fprintf(fd, " >");
    if(tbl) fprintf(fd, " <ParaLine <ATbl %d>>\n", tbl);
    if(grf) fprintf(fd, " <ParaLine <AFrame %d>>\n", grf);
    fprintf(fd, " >\n");
    return(0);

}

/*NH*/
int A2mFrPrintStr(FILE * fd, A2MPAR& ap, int n)
{
    A2MSTR  *as = &ap.ap_strs[n];
    int     i;

    A2mFrPrintAttr(fd, ap, n);

    switch(as->as_type) {
        case A2M_TEXT :
            fprintf(fd, " <String `");
            for(U_ch c : as->as_txt) A2mFrPrintChar(fd, c);
            fprintf(fd, "'>");
            return(0);

        case A2M_IMAGEFR:
        case A2M_IMAGER:
        case A2M_IMAGEF:
        case A2M_IMAGE :
        case A2M_ANCHOR :  /* JMP 18-05-11 */
            A2mFrAFrame(fd, as->as_txt, as->as_type);
            return(0);
        case A2M_NEWLINE  :
            fprintf(fd, " > <ParaLine <Char HardReturn>> <ParaLine ");
            return(0);
        case A2M_TAB :
            fprintf(fd, " <Char Tab>");
            return(0);
        case A2M_BHREF:
            fprintf(fd, "<Marker <MType 8> <MTypeName `Hypertext'> <MText `message URL %s'> >", as->as_txt.c_str());
            return(0);
        case A2M_EHREF:
            return(0);
    }
    return(0);
}

/*NH*/
int A2mFrPrintChar(FILE * fd, int ch)
{
    U_ch    *str;

    switch(ch) {
        case '('    :
            str = (U_ch *)"(";
            break;
        case ')'    :
            str = (U_ch *)")";
            break;
        case '{'    :
            str = (U_ch *)"{";
            break;
        case '}'    :
            str = (U_ch *)"}";
            break;
        case '<'    :
            str = (U_ch *)"<";
            break;
        case '>'    :
            str = (U_ch *)"\\x3E ";
            break;
        case '`'    :
            str = (U_ch *)"\\xD4 ";
            break;
        case '\''   :
            str = (U_ch *)"\\xD5 ";
            break;
        case '\\'   :
            str = (U_ch *)"\\\\";
            break;
        case 21     :
            str = (U_ch *)"\\xa4 ";
            break;  /* Par */
        case 129    :
            str = (U_ch *)"\\x9f ";
            break; /* u trema */
        case 130    :
            str = (U_ch *)"\\x8e ";
            break; /* e aigu */
        case 131    :
            str = (U_ch *)"\\x89 ";
            break; /* a circomflexe */
        case 132    :
            str = (U_ch *)"\\x8a ";
            break; /* a trema */
        case 133    :
            str = (U_ch *)"\\x88 ";
            break; /* a grave */
        case 135    :
            str = (U_ch *)"\\x8d ";
            break; /* c cedille */
        case 136    :
            str = (U_ch *)"\\x90 ";
            break; /* e circomflexe */
        case 137    :
            str = (U_ch *)"\\x91 ";
            break; /* e trema */
        case 138    :
            str = (U_ch *)"\\x8f ";
            break; /* e grave */
        case 139    :
            str = (U_ch *)"\\x95 ";
            break; /* i trema */
        case 140    :
            str = (U_ch *)"\\x94 ";
            break; /* i circomflexe */
        case 142    :
            str = (U_ch *)"\\x80 ";
            break; /* A trema */
        case 147    :
            str = (U_ch *)"\\x99 ";
            break; /* o circomfl */
        case 148    :
            str = (U_ch *)"\\x9a ";
            break; /* o trema */
        case 150    :
            str = (U_ch *)"\\x9e ";
            break; /* u circomflexe */
        case 151    :
            str = (U_ch *)"\\x9d ";
            break; /* u grave */
        case 153    :
            str = (U_ch *)"\\x85 ";
            break; /* O trema */
        case 154    :
            str = (U_ch *)"\\x86 ";
            break; /* U trema */
        case 167    :
            str = (U_ch *)"\\xbc ";
            break; /* number  */
        case 211    :
            str = (U_ch *)"\\xe8 ";
            break; /* E trema */
        case 225    :
            str = (U_ch *)"\\xa7 ";
            break; /* ss allemand */
        case 238    :
            str = (U_ch *)"\\xd5";
            break;  /* quote  */
        case 239    :
            str = (U_ch *)"\\xd2";
            break;  /* double quote left  */
        case 240    :
            str = (U_ch *)"\\xd3";
            break;  /* double quote right */
        case 248    :
            str = (U_ch *)"\\xfb ";
            break; /* number  */
        default     :
            str = (U_ch *)"";
    }
    if(str[0] == 0) fprintf(fd, "%c", ch);
    else            fprintf(fd, "%s", str);

    return(0);
}

/*NH*/
int A2mFrAFrame(FILE * fd, const std::string& rfilename, int type)
{
    int     isgif = 0, ispdf = 0; /* JMP 03-03-99 */
    std::string filename;

    /* TEXTFLOW */
    fprintf(fd," <AFrame %d>\n", A2M_FRAMEID);
    /*    if(A2M_FRM_REF) fprintf(fd," <String `FIGURE %d'>\n", A2M_FRAMEID); /* JMP 14-12-97 */
    if(type == A2M_IMAGER || type == A2M_IMAGEFR) 
        fprintf(fd," <String `Figure %d'>\n", A2M_FRAMEID); /* JMP 14-12-97 */

    /* ANCHORED FRAME */
    if(A2M_FRM_GIFTOBMP && U_index((U_ch *)rfilename.c_str(), (U_ch *)".gif") > 0) /* JMP 01-04-03 */
        filename = A2mChangeExt(rfilename, "bmp");
    else if(A2M_FRM_GIFTOPNG && U_index((U_ch *)rfilename.c_str(), (U_ch *)".gif") > 0) /* JMP 23-08-2015 */
        filename = A2mChangeExt(rfilename, "png");
    else
        filename = rfilename;

    if(U_index((U_ch *)filename.c_str(), (U_ch *)".gif") > 0 || U_index((U_ch *)filename.c_str(), (U_ch *)".GIF") > 0) isgif = 1;
    if(U_index((U_ch *)filename.c_str(), (U_ch *)".pdf") > 0 || U_index((U_ch *)filename.c_str(), (U_ch *)".PDF") > 0) ispdf = 1;
    fprintf(A2M_fdfrm.get(), " <Frame\n  <ID %d>\n", A2M_FRAMEID);
    if(A2M_FRM_PENWIDTH > 0.0) fprintf(A2M_fdfrm.get(), "  <Pen 15>  <PenWidth %lf pt>\n", A2M_FRM_PENWIDTH); /* JMP 18-02-99 */
    fprintf(A2M_fdfrm.get(), "  <Fill 15>\n  <Separation 0>\n"); /* JMP 18-02-99 */

    /*    if(isgif)
    	fprintf(A2M_fdfrm.get(), "  <BRect  1.29103\" 5.18056\" 5.91794\" 3.23\">\n");
        else
    	fprintf(A2M_fdfrm.get(), "  <BRect  1.29103\" 5.18056\" 5.91794\" 3.23\">\n");
    /* JMP 18-02-99 */
    if(type != A2M_ANCHOR) { /* JMP 18-05-11 */
        fprintf(A2M_fdfrm.get(), "  <BRect  1.0cm 1.0cm %lfcm %lfcm>\n",      /* JMP 18-02-99 */
                A2M_FRM_BRECT[0], A2M_FRM_BRECT[1]); /* JMP 18-02-99 */

        fprintf(A2M_fdfrm.get(), "  <FrameType Below>\n  <NSOffset 0.00\">\n");       /* JMP 18-05-11 */
        fprintf(A2M_fdfrm.get(), "  <BLOffset -3.06\">\n  <AnchorAlign Center>\n");   /* JMP 18-05-11 */
        fprintf(A2M_fdfrm.get(), "  <Cropped Yes>\n");                                /* JMP 18-05-11 */
    }
    else
        fprintf(A2M_fdfrm.get(), "  <FrameType Inline>\n  <NSOffset 0.00\">\n"); /* JMP 18-05-11 */

    if(type == A2M_IMAGEF || type == A2M_IMAGEFR)
        fprintf(A2M_fdfrm.get(), "  <Float Yes >\n");

    if(!filename.empty()) {
        fprintf(A2M_fdfrm.get(), "  <ImportObject\n");
        if(A2M_FRM_PENWIDTH > 0.0) fprintf(A2M_fdfrm.get(), "   <Pen 0>\n"); /* JMP 18-02-99 */
        fprintf(A2M_fdfrm.get(), "   <ImportObFile `%s'>\n", filename.c_str());
        /* fprintf(A2M_fdfrm.get(), "   <BRect  0.29231\" 0.375\" 5.33333\" 2.5\">\n"); /* JMP 18-02-99 */
        /* fprintf(A2M_fdfrm.get(), "   <BRect  0.29231\" 0.375\" %lf\" %lf\">\n",
        			A2M_FRM_BRECT[0] - 0.6, A2M_FRM_BRECT[1] - 0.73);
        /* JMP 25-02-99 */
        if(1 || type == A2M_IMAGER || type == A2M_IMAGEFR) // JMP 8/1/2017
            //fprintf(A2M_fdfrm.get(), "   <BRect  0.75 cm 0.95 cm %lf cm %lf cm>\n",
            fprintf(A2M_fdfrm.get(), "   <BRect  0.75 cm 0.65 cm %lf cm %lf cm>\n",
                    A2M_FRM_BRECT[0] - 1.5, A2M_FRM_BRECT[1] - 1.2);
        else
            fprintf(A2M_fdfrm.get(), "   <BRect  0.75 cm 0.2 cm %lf cm %lf cm>\n",
                    A2M_FRM_BRECT[0] - 1.5, A2M_FRM_BRECT[1] - 0.4);

        if(isgif) {
            fprintf(A2M_fdfrm.get(), "   <ImportObUpdater `GIF'>\n");
            fprintf(A2M_fdfrm.get(), "   <BitMapDpi %d>\n", A2M_FRM_DPI); /* JMP 18-02-99 */
        }
        else if(ispdf) {
            fprintf(A2M_fdfrm.get(), "   <ImportObUpdater `PDF'>\n"); /* JMP 03-03-99 */
            fprintf(A2M_fdfrm.get(), "   <BitMapDpi 0>\n");           /* JMP 18-02-99 */
            fprintf(A2M_fdfrm.get(), "   <ImportObFixedSize Yes>\n"); /* JMP 03-03-99 */
        }
        else {
            fprintf(A2M_fdfrm.get(), "   <BitMapDpi %d>\n", A2M_FRM_DPI); /* JMP 18-02-99 */
        }
        fprintf(A2M_fdfrm.get(), "  > # end import\n");
    }

    /*    if(A2M_FRM_REF) { */                          /* JMP 14-12-97 */
    if(1 || type == A2M_IMAGER || type == A2M_IMAGEFR) { /* JMP remis le 25-02-99 */ // JMP 8/1/2017
        fprintf(A2M_fdfrm.get(), "  <TextLine\n");
        //fprintf(A2M_fdfrm.get(), "   <TLOrigin  %lf cm 0.6 cm>\n", A2M_FRM_BRECT[0] / 2.0);
        fprintf(A2M_fdfrm.get(), "   <TLOrigin  %lf cm 0.4 cm>\n", A2M_FRM_BRECT[0] / 2.0);
        fprintf(A2M_fdfrm.get(), "   <TLAlignment Center >\n");
        fprintf(A2M_fdfrm.get(), "   <Angle 0>\n");
        fprintf(A2M_fdfrm.get(), "   <Font\n");
        fprintf(A2M_fdfrm.get(), "    <FTag `Figure'>\n");
        fprintf(A2M_fdfrm.get(), "   > # end of Font\n");
        fprintf(A2M_fdfrm.get(), "   <String `FIGURE %d'>\n", A2M_FRAMEID);
        fprintf(A2M_fdfrm.get(), "  > # end of TextLine\n");

    } /* JMP 25-02-99 */

    fprintf(A2M_fdfrm.get(), " > # end frame %d\n", A2M_FRAMEID++);
    return(0);
}

/*NH*/
int A2mFrPrintAttr(FILE * fd, A2MPAR& ap, int n)
{
    A2MFNT  fnt, fntp;
    A2MSTR  *asp = 0, *as;

    as = &ap.ap_strs[n];
    if(n) asp = &ap.ap_strs[n - 1];
    ap.set_font(*as, fnt);
    if(asp) ap.set_font(*asp, fntp);
    else    ap.set_font(fntp);

    if(fnt.af_underline != fntp.af_underline) {
        if(fnt.af_underline) fprintf(fd, " <Font <FUnderline Yes>>");
        else                 fprintf(fd, " <Font <FUnderline No>>");
    }

    if(fnt.af_strike != fntp.af_strike) {
        if(fnt.af_strike) fprintf(fd, " <Font <FStrike Yes>>");
        else              fprintf(fd, " <Font <FStrike No>>");
    }

    if(fnt.af_bold != fntp.af_bold) {
        if(fnt.af_bold) fprintf(fd, " <Font <FBold Yes>>");
        else            fprintf(fd, " <Font <FBold No>>");
    }

    if(fnt.af_italic != fntp.af_italic) {
        if(fnt.af_italic) fprintf(fd, " <Font <FItalic Yes>>");
        else              fprintf(fd, " <Font <FItalic No>>");
    }

    if(fnt.af_family != fntp.af_family) {
        if(fnt.af_family == 'C') fprintf(fd, " <Font <FTag `Courier'>>");
        else if(fnt.af_family == 'G') fprintf(fd, " <Font <FTag `Symbol'>>"); /* JMP 18-05-11 */
        else                     fprintf(fd, " <Font <FTag `'>>");
    }

    if(fnt.af_size != fntp.af_size)
        fprintf(fd, " <Font <FSize %d>>", fnt.af_size);

    if(fnt.af_color != fntp.af_color)
        fprintf(fd, " <Font <FColor `%s'>>", A2M_FRCOLORS[fnt.af_color]);

    if(fnt.af_pos != fntp.af_pos)
        fprintf(fd, " <Font <FDY %d%%>>", -fnt.af_pos * 30); /* JMP 17-05-11 */

    return(0);
}

/*NH*/
int A2mFrPrintTbl(A2MTBL& at)
{
    /* 1. fdfrw */
    if(at.at_title && A2M_FRM_TTITLE == 0)
        A2mFrPrintPar(*at.at_title, 0, 0, A2M_TBLID, 0, -1, "");
    else {
        fprintf(A2M_fdfrw.get(), " <Para <Pgf <PgfTag `Table'>>\n"); /* JMP 25-02-99 */
        fprintf(A2M_fdfrw.get(), "  <ParaLine <ATbl %d>>\n", A2M_TBLID);
        fprintf(A2M_fdfrw.get(), " >\n");
    }

    /* 2. fdtbl */
    fprintf(A2M_fdtbl.get(), " <Tbl <TblID %d>\n", A2M_TBLID++);

    if(!at.at_tag.empty()) fprintf(A2M_fdtbl.get(), " <TblTag `%s'>",  at.at_tag.c_str());
    else           fprintf(A2M_fdtbl.get(), " <TblTag `Format A'>");

    fprintf(A2M_fdtbl.get(), " <TblNumColumns %d>\n", at.at_nc);
    A2mFrPrintTblFmt(A2M_fdtbl.get(), at);
    if(at.at_title && A2M_FRM_TTITLE) {
        fprintf(A2M_fdtbl.get(), " <TblTitle\n");
        fprintf(A2M_fdtbl.get(), "    <TblTitleContent\n");
        A2mFrPrintPar(*at.at_title, 1, 0, 0, 0, -1, "Table Continuation");
        fprintf(A2M_fdtbl.get(), "    > # end of TblTitleContent\n");
        fprintf(A2M_fdtbl.get(), "   > # end of TblTitle\n");
    }
    A2mFrPrintTblLines(at, 0); /* Heading */
    A2mFrPrintTblLines(at, 1); /* Body */
    A2mFrPrintTblLines(at, 2); /* Footing */

    fprintf(A2M_fdtbl.get(), " >\n");

    if(at.at_footnote) A2mFrPrintPar(*at.at_footnote, 0, 0, 0, 0, -1, "");
    return(0);
}

/*NH*/
int A2mFrCalcShading(int val)
{
    switch(val) {
        case 8 :
            return(3);
        case 7 :
            return(4);
        case 6 :
            return(4);
        case 5 :
            return(5);
        case 4 :
            return(5);
        case 3 :
            return(6);
        default:
            return(15);
    }
}

/*NH*/
std::string A2mFrRuling(int line)
{
    if(line == 0) return("None");
    else if(line == 1) return("Thin");
    return("Thick");
}


/*NH*/
int A2mFrPrintTblFmt(FILE * fd, A2MTBL& at)
{
    int     i, b = at.at_border;

    if(b < 0) b = A2M_FRM_TBORDER;

    fprintf(fd, "  <TblFormat\n");
    if(A2M_FRM_TTITLE == 0) fprintf(fd, "   <TblTitlePlacement None>\n");
    fprintf(fd, "   <TblWidth %d mm>\n", A2M_FRM_TWIDTH);  /* JMP 02-04-98 */
    fprintf(fd, "   <TblCellMargins 2pt 2pt 2pt 2pt>\n");           /* JMP 02-04-98 */
    fprintf(fd, "   <TblBlockSize 10>\n");                  /* JMP 02-04-98 */
    fprintf(fd, "   <TblAlignment TblLRuling>\n");             /* JMP 02-04-98 */

    if(!at.at_widths.empty()) {
        for(i = 0 ; i < at.at_nc ; i++)
            fprintf(A2M_fdtbl.get(), " <TblColumn <TblColumnNum %d> <TblColumnWidth %lf cm>>\n", i, at.at_widths[i]); /* JMP 30-07-98 */
    }
    else {
        fprintf(A2M_fdtbl.get(), " <TblColumn <TblColumnNum 0> <TblColumnWidthA 0 %d mm>>\n", A2M_FRM_TCOL1);
        for(i = 1 ; i < at.at_nc ; i++) {
            if(at.at_nc == 2)
                fprintf(A2M_fdtbl.get(), " <TblColumn <TblColumnNum 1> <TblColumnWidthA 0 %d mm>>\n", A2M_FRM_TCOL1);
            else
                fprintf(A2M_fdtbl.get(), " <TblColumn <TblColumnNum %d> <TblColumnWidthP 1>>\n", i);
        }
    }

    if(at.at_shadbrush[0]) {
        fprintf(fd, "   <TblHFFill %d>\n", A2mFrCalcShading(at.at_shadbrush[0]));
        fprintf(fd, "   <TblHFSeparation 4>\n");
        if(A2M_FRM_TCOLOR)
            fprintf(fd, "   <TblHFColor `%s'>\n", A2M_FRCOLORS[at.at_shadcol[0]]);
        else
            fprintf(fd, "   <TblHFColor `None'>\n");
    }
    if(at.at_shadbrush[1]) {
        fprintf(fd, "   <TblBodyFill %d>\n", A2mFrCalcShading(at.at_shadbrush[1]));
        fprintf(fd, "   <TblBodySeparation 4>\n");
        if(A2M_FRM_TCOLOR)
            fprintf(fd, "   <TblBodyColor `%s'>\n", A2M_FRCOLORS[at.at_shadcol[1]]);
        else
            fprintf(fd, "   <TblBodyColor `None'>\n");
        fprintf(fd, "   <TblXFill %d>\n", A2mFrCalcShading(at.at_shadbrush[1]));
        fprintf(fd, "   <TblXSeparation 4>\n");
        if(A2M_FRM_TCOLOR)
            fprintf(fd, "   <TblXColor `%s'>\n", A2M_FRCOLORS[at.at_shadcol[1]]);
        else
            fprintf(fd, "   <TblXColor `None'>\n");
    }
    fprintf(fd, "   <TblLRuling `%s'>\n", A2mFrRuling(b).c_str());
    fprintf(fd, "   <TblBRuling `%s'>\n", A2mFrRuling(b).c_str());
    fprintf(fd, "   <TblRRuling `%s'>\n", A2mFrRuling(b).c_str());
    fprintf(fd, "   <TblTRuling `%s'>\n", A2mFrRuling(b).c_str());
    fprintf(fd, "   <TblColumnRuling `%s'>\n", A2mFrRuling(A2M_FRM_VLINES).c_str());
    fprintf(fd, "   <TblXColumnRuling `%s'>\n", A2mFrRuling(A2M_FRM_VLINES).c_str());
    fprintf(fd, "   <TblBodyRowRuling `%s'>\n", A2mFrRuling(A2M_FRM_HLINES).c_str());
    fprintf(fd, "   <TblXRowRuling `%s'>\n", A2mFrRuling(A2M_FRM_HLINES).c_str());
    fprintf(fd, "   <TblHFRowRuling `%s'>\n", A2mFrRuling(A2M_FRM_HLINES).c_str());
    fprintf(fd, "   <TblSeparatorRuling `%s'>\n", A2mFrRuling(b).c_str());
    fprintf(fd, "  >\n");
    return(0);
}

/*NH*/
int A2mFrTblNbLines(A2MTBL& at, int hbf)
{
    int     nb = 0, i;

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
        if(at.at_tls[i].atl_hbf != hbf) continue;
        if(at.at_tls[i].atl_type) continue;
        nb++;
    }
    return(nb);
}

/*NH*/
int A2mFrPrintTblLines(A2MTBL& at, int hbf)
{
    A2MTC   *tc;
    int     i, j, line = 0, just;

    if(A2mFrTblNbLines(at, hbf) == 0) return(0); /* JMP 04-12-06 */

    switch(hbf) {
        case 0 :
            fprintf(A2M_fdtbl.get(), "  <TblH\n");
            break;
        case 1 :
            fprintf(A2M_fdtbl.get(), "  <TblBody\n");
            break;
        case 2 :
            fprintf(A2M_fdtbl.get(), "  <TblF\n");
            break;
    }

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
        if(at.at_tls[i].atl_hbf != hbf) continue;
        if(at.at_tls[i].atl_type) {
            line = 1;
            continue;
        }
        fprintf(A2M_fdtbl.get(), "   <Row\n");
        for(j = 0 ; j < at.at_nc ; j++) {
            tc = &at.at_tls[i].atl_tcs[j];
            fprintf(A2M_fdtbl.get(), "    <Cell ");
            if(tc->atc_ncells > 1) fprintf(A2M_fdtbl.get(), " <CellColumns %d>",
                                               tc->atc_ncells);
            fprintf(A2M_fdtbl.get(), "\n     <CellContent\n");
            just = tc->atc_center;                                      /* JMP 28-01-99 */
            if(tc->atc_center == 5) just = -1; /* JMP 28-01-99 */
            if(tc->atc_center >= 6) just -= 6; /* JMP 17-03-00 */
            if(tc->atc_par) A2mFrPrintPar(*tc->atc_par, 1, 6, 0, 0, just, "");
            fprintf(A2M_fdtbl.get(), "     >\n");
            if(line) fprintf(A2M_fdtbl.get(), "     <CellTRuling `Thin'>\n");
            fprintf(A2M_fdtbl.get(), "    >\n");
        }
        fprintf(A2M_fdtbl.get(), "   >\n");
        line = 0;
    }
    fprintf(A2M_fdtbl.get(), "  >\n");
    return(0);
}

/*NH*/
int A2mFrFontCatalog(void)
{
    int     pts = 10;
    
    fprintf(A2M_fdfrm.get(), "<FontCatalog\n");
    fprintf(A2M_fdfrm.get(), " <Font\n");
    fprintf(A2M_fdfrm.get(), "  <FTag `Courier'>\n");
    fprintf(A2M_fdfrm.get(), "  <FFamily `Courier New'>\n");
    fprintf(A2M_fdfrm.get(), "  <FSize  %d pt>\n", pts);
    fprintf(A2M_fdfrm.get(), "  <FWeight `Regular'>\n");
    fprintf(A2M_fdfrm.get(), "  <FAngle `Regular'>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Font\n");
    fprintf(A2M_fdfrm.get(), " <Font\n");
    fprintf(A2M_fdfrm.get(), "  <FTag `Symbol'>\n");
    fprintf(A2M_fdfrm.get(), "  <FFamily `Symbol'>\n");
    fprintf(A2M_fdfrm.get(), "  <FSize  %d pt>\n", pts);
    fprintf(A2M_fdfrm.get(), "  <FWeight `Regular'>\n");
    fprintf(A2M_fdfrm.get(), "  <FAngle `Regular'>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Font\n");
    fprintf(A2M_fdfrm.get(), " <Font\n");
    fprintf(A2M_fdfrm.get(), "  <FTag `Figure'>\n");
    //fprintf(A2M_fdfrm.get(), "  <FFamily `%s'>\n", A2M_FRM_BASEFONT);
    fprintf(A2M_fdfrm.get(), "  <FFamily `Cambria'>\n");
    fprintf(A2M_fdfrm.get(), "  <FWeight `Bold'>\n");
    fprintf(A2M_fdfrm.get(), "  <FSize  9.0 pt>\n");
    fprintf(A2M_fdfrm.get(), "  <FWeight `Regular'>\n");
    fprintf(A2M_fdfrm.get(), "  <FAngle `Regular'>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Font\n");
    fprintf(A2M_fdfrm.get(), " <Font\n");
    fprintf(A2M_fdfrm.get(), "  <FTag `Graph'>\n");
    fprintf(A2M_fdfrm.get(), "  <FFamily `%s'>\n", A2M_FRM_BASEFONT);
    fprintf(A2M_fdfrm.get(), "  <FSize  8.0 pt>\n");
    fprintf(A2M_fdfrm.get(), "  <FWeight `Regular'>\n");
    fprintf(A2M_fdfrm.get(), "  <FAngle `Regular'>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Font\n");
    fprintf(A2M_fdfrm.get(), " <Font\n");
    fprintf(A2M_fdfrm.get(), "  <FTag `GraphLegend'>\n");
    fprintf(A2M_fdfrm.get(), "  <FFamily `%s'>\n", A2M_FRM_BASEFONT);
    fprintf(A2M_fdfrm.get(), "  <FSize  8.0 pt>\n");
    fprintf(A2M_fdfrm.get(), "  <FItalic Yes>\n");
    fprintf(A2M_fdfrm.get(), "  <FWeight `Regular'>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Font\n");
    fprintf(A2M_fdfrm.get(), " <Font\n");
    fprintf(A2M_fdfrm.get(), "  <FTag `GraphLabel'>\n");
    fprintf(A2M_fdfrm.get(), "  <FFamily `%s'>\n", A2M_FRM_BASEFONT);
    fprintf(A2M_fdfrm.get(), "  <FSize  8.0 pt>\n");
    fprintf(A2M_fdfrm.get(), "  <FWeight `Regular'>\n");
    fprintf(A2M_fdfrm.get(), "  <FAngle `Regular'>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Font\n");
    fprintf(A2M_fdfrm.get(), " <Font\n");
    fprintf(A2M_fdfrm.get(), "  <FTag `GraphFooter'>\n");
    fprintf(A2M_fdfrm.get(), "  <FFamily `%s'>\n", A2M_FRM_BASEFONT);
    fprintf(A2M_fdfrm.get(), "  <FBold Yes>\n");
    fprintf(A2M_fdfrm.get(), "  <FSize  8.0 pt>\n");
    fprintf(A2M_fdfrm.get(), "  <FAngle `Regular'>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Font\n");
    fprintf(A2M_fdfrm.get(), " <Font\n");
    fprintf(A2M_fdfrm.get(), "  <FTag `GraphHeader'>\n");
    fprintf(A2M_fdfrm.get(), "  <FFamily `%s'>\n", A2M_FRM_BASEFONT);
    fprintf(A2M_fdfrm.get(), "  <FBold Yes>\n");
    fprintf(A2M_fdfrm.get(), "  <FSize  8.0 pt>\n");
    fprintf(A2M_fdfrm.get(), "  <FAngle `Regular'>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Font\n");
    fprintf(A2M_fdfrm.get(), ">\n");
    return(0);
}

/*NH*/
int A2mFrColorCatalog(void)
{
    fprintf(A2M_fdfrm.get(), "<ColorCatalog                            \n");
    fprintf(A2M_fdfrm.get(), " <Color                                  \n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `Black'>                     \n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>                  \n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  0.000000>               \n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>                \n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  100.000000>               \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsBlack>          \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsReserved>       \n");
    fprintf(A2M_fdfrm.get(), " > # end of Color                        \n");
    fprintf(A2M_fdfrm.get(), " <Color                                  \n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `White'>                     \n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>                  \n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  0.000000>               \n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>                \n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  0.000000>                 \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsWhite>          \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsReserved>       \n");
    fprintf(A2M_fdfrm.get(), " > # end of Color                        \n");
    fprintf(A2M_fdfrm.get(), " <Color                                  \n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `Red'>                       \n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>                  \n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  100.000000>             \n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  100.000000>              \n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  0.000000>                 \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsRed>            \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsReserved>       \n");
    fprintf(A2M_fdfrm.get(), " > # end of Color                        \n");
    fprintf(A2M_fdfrm.get(), " <Color                                  \n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `Green'>                     \n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  100.000000>                \n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  0.000000>               \n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  100.000000>              \n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  0.000000>                 \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsGreen>          \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsReserved>       \n");
    fprintf(A2M_fdfrm.get(), " > # end of Color                        \n");
    fprintf(A2M_fdfrm.get(), " <Color                                  \n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `Blue'>                      \n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  100.000000>                \n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  100.000000>             \n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>                \n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  0.000000>                 \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsBlue>           \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsReserved>       \n");
    fprintf(A2M_fdfrm.get(), " > # end of Color                        \n");
    fprintf(A2M_fdfrm.get(), " <Color                                     \n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `Cyan'>                         \n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  100.000000>                   \n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  0.000000>                  \n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>                   \n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  0.000000>                    \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsCyan>              \n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsReserved>          \n");
    fprintf(A2M_fdfrm.get(), " > # end of Color                           \n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `Magenta'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  100.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsMagenta>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsReserved>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `Yellow'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  100.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsYellow>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorAttribute ColorIsReserved>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `Grid'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  15.000000>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `C1'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  31.764709>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  8.627457>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  50.588242>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `C2'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  74.509811>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `C3'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  45.098053>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  83.529419>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  3.921570>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `C4'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  57.254913>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `C5'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  45.098053>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  83.529419>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  3.921570>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `C7'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  39.607849>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  5.882355>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  17.647064>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `C6'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  9.803925>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  5.098038>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  25.490204>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `C8'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  21.960785>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  76.862747>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  0.000000>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), " <Color\n");
    fprintf(A2M_fdfrm.get(), "  <ColorTag `C9'>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorCyan  24.705887>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorMagenta  12.156860>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorYellow  0.000000>\n");
    fprintf(A2M_fdfrm.get(), "  <ColorBlack  64.705887>\n");
    fprintf(A2M_fdfrm.get(), " > # end of Color\n");
    fprintf(A2M_fdfrm.get(), "> # end of ColorCatalog\n");

    return(0);
}

/*NH*/
std::string A2mFrAlignment(int just)
{
    switch(just) {
        case 1 :
            return("Center");
        case 2 :
            return("Right");
        case 3 :
            return("Left");   /* JMP 14-04-00 */
        case 4 :
            return("LeftRight");
        default:
            return("Left");
    }
}

/*NH*/
std::string A2mFrNoYes(int ny)
{
    switch(ny) {
        case 1 :
            return("Yes");
        default:
            return("No");
    }
}

/*NH*/
std::string A2mFrPlacement(int newpage)
{
    switch(newpage) {
        case 1 :
            return("PageTop");
        default:
            return("Anywhere");
    }
}

/*NH*/
std::string A2mFrFontFamily(int family)
{
    switch(family) {
        case 'B' :
            return("Bookman");         /* JMP 26-02-98 */
        case 'P' :
            return("Palatino");        /* JMP 26-02-98 */
        case 'T' :
            //return("Times");
            return("Arial");
        case 'M' :
            return("Trebuchet MS");
        case 'C' :
            //return("Courier");
            return("Courier New");
        default:
            return(A2M_FRM_BASEFONT);    /* JMP 21-11-2011 */
    }
}

/*NH*/
int A2mFrCatalogPar(const A2MPPRCAT& pprs)
{
    int     i;

    fprintf(A2M_fdfrm.get(), "<PgfCatalog\n");
    for(i = 0 ; i < pprs.size() ; i++)
        A2mFrCatalog1Par(A2M_fdfrm.get(), pprs[i]);

    fprintf(A2M_fdfrm.get(), "> # End of PgfCatalog\n");
    return(0);
}

/*NH*/
int A2mFrCatalog1Par(FILE * fd, const A2MPPR& pp)
{
    int     i;

    fprintf(fd, " <Pgf\n");
    fprintf(fd, "  <PgfTag `%s'>\n", pp.pp_tag.c_str());
    fprintf(fd, "  <PgfAlignment %s>\n", A2mFrAlignment(pp.pp_just).c_str());
    fprintf(fd, "  <PgfPlacement %s>\n", A2mFrPlacement(pp.pp_newpage).c_str());
    fprintf(fd, "  <PgfSpBefore  %d pt>\n", pp.pp_spaceb);
    fprintf(fd, "  <PgfSpAfter  %d pt>\n", pp.pp_spacea);
    fprintf(fd, "  <PgfWithNext %s>\n", A2mFrNoYes(pp.pp_keepwn).c_str());
    fprintf(fd, "  <PgfFont\n");
    fprintf(fd, "   <FFamily `%s'>\n", A2mFrFontFamily(pp.pp_fnt.af_family).c_str());
    if(pp.pp_fnt.af_bold)      fprintf(fd, "   <FWeight `Bold'>\n");
    else                        fprintf(fd, "   <FWeight `Regular'>\n");
    if(pp.pp_fnt.af_italic)    fprintf(fd, "   <FAngle `Oblique'>\n");
    else                        fprintf(fd, "   <FAngle `Regular'>\n");
    if(pp.pp_fnt.af_underline) fprintf(fd, "   <FUnderlining FSingle>\n");
    else                        fprintf(fd, "   <FUnderlining FNoUnderlining>\n");
    fprintf(fd, "   <FSize  %d pt>\n", pp.pp_fnt.af_size);
    fprintf(fd, "   <FColor `%s'>\n", A2M_FRCOLORS[pp.pp_fnt.af_color]);
    fprintf(fd, "  > # end of PgfFont\n");
    fprintf(fd, "  <PgfLineSpacing Fixed>\n");
    if(pp.pp_bullet) {
        fprintf(fd, "  <PgfFIndent  %d pt>\n", pp.pp_lmarg);
        fprintf(fd, "  <PgfLIndent  %d pt>\n", pp.pp_lmarg + 8);
        fprintf(fd, "  <PgfAutoNum Yes>\n");
        fprintf(fd, "  <PgfNumFormat `\\xa5 \\\\t'>\n");
        fprintf(fd, "  <PgfNumTabs 1>\n");
        fprintf(fd, "  <TabStop\n");
        fprintf(fd, "   <TSX  %d pt>\n", pp.pp_lmarg + 8);
        fprintf(fd, "   <TSType Left>\n");
        fprintf(fd, "   <TSLeaderStr ` '>\n");
        fprintf(fd, "  > # end of TabStop\n");
    }
    else if(pp.pp_number) {
        fprintf(fd, "  <PgfFIndent  %d pt>\n", pp.pp_lmarg);
        fprintf(fd, "  <PgfLIndent  %d pt>\n", pp.pp_lmarg + 16);
        fprintf(fd, "  <PgfAutoNum Yes>\n");
        fprintf(fd, "  <PgfNumFormat `< \\>");
        for(i = 1 ; i < pp.pp_number - 1 ; i++) fprintf(fd, "<n\\>.");
        if(pp.pp_number > 1) fprintf(fd, "<n+\\> \\\\t'>\n");
        else                  fprintf(fd, " \\\\t'>\n");
    }
    else {
        fprintf(fd, "  <PgfAutoNum No>\n");
        fprintf(fd, "  <PgfLIndent  %d pt>\n", pp.pp_lmarg);
        fprintf(fd, "  <PgfFIndent  %d pt>\n", pp.pp_lmarg);
    }

    fprintf(fd, " > # end of Pgf\n");
    return(0);

}

/* ================================================================
Fixe la valeur des variables globales avant l'interpétation d'un fichier
a2m etla génération d'un fichier mif en se basant sur les définitions du
fichier .ini associé.

Les sections [A2M] et [MAKER] du fichier .ini sont interprétées.

&EN filename = nom du fichier .ini

La syntaxe des fichiers a2m est décrite dans un chapitre spécifique.

&TI Fichier a2m.ini
-------------------
Le fichier a2m.ini (ou un autre) contient des paramétres pour
la lecture du fichier a2m et la génération du fichier mif. Pour que ces
paramétres soient pris en compte par le programme A2mToMif(), il faut
appeler la fonction A2mFrmReadIni(filename) avant de lancer la fonction
d'interprétation et d'impression.

&CO
    #include <s_a2m.h>

    A2mFrmReadIni("myfile.ini");
    A2mToMif("myfile.a2m");
&TX

&SA A2mToGdi(), A2mToRtf(), A2mToMif(), A2mToHtml(), A2mPrintError()
==================================================================== */

int A2mFrmReadIni(const std::string& filename)
{
    char    buf[256];

    A2mReadA2mIni(filename);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"FONTSIZE",       &A2M_FONTSIZE);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"FONTINCR",       &A2M_FONTINCR);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"TABLEFONTSIZE",  &A2M_TFONTSIZE);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"TABLECOLOR",     &A2M_FRM_TCOLOR);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"TABLECOL1",      &A2M_FRM_TCOL1);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"TABLECOLN",      &A2M_FRM_TCOLN);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"TABLESPLIT",     &A2M_FRM_TSPLIT);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"TABLEWIDTH",     &A2M_FRM_TWIDTH);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"TABLEBORDER",    &A2M_FRM_TBORDER);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"TABLEHLINES",    &A2M_FRM_HLINES);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"TABLEVLINES",    &A2M_FRM_VLINES);
    IniReadNumParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"IMAGEREF",       &A2M_FRM_REF);
    if(IniReadTxtParm((U_ch *)filename.c_str(), (U_ch *)"MAKER", (U_ch *)"FONTFAMILY", (U_ch *)buf, 255) == 0)
        A2M_FONTFAMILY = buf[0];

    return(0);
}

/*NH*/
/***************** GRAPHICS ***********************/

/*NH*/
int A2mFrPrintGrf(A2MGRF& agrf)
{
    A2M_GRF_DEV = &A2M_FR_GRF_DEV;
    agrf.print();
    return(0);
}

/*NH*/
int A2mFrGrfInit(A2MGRF& ag)
{
    FILE    *fdfrw = A2M_fdfrw.get(),
             *fdfrm = A2M_fdfrm.get();
    double  width = ag.ag_size[0],
            height = ag.ag_size[1];
    A2MPAR  *prTitle = ag.ag_title.get();

    A2mFrGrfPrepare();
    if(prTitle)
        A2mFrPrintPar(*prTitle, 0, 0, 0, A2M_FRAMEID, -1, "");
    else
        fprintf(fdfrw, " <Para <Pgf <PgfTag `GraphTitle'>> <ParaLine <AFrame %d>>>\n", A2M_FRAMEID);

    /* ANCHORED FRAME */
    fprintf(fdfrm, " <Frame\n  <ID %d>\n  <Pen 15>\n", A2M_FRAMEID);
    fprintf(fdfrm, "  <Units Upt>");
//    fprintf(fdfrm, "  <PenWidth 0.2 pt>\n  <Fill 5>\n  <ObColor `Blue'>\n"); /*4.04*/
    fprintf(fdfrm, "  <PenWidth 0.2 pt>\n"); /*4.04*/
    fprintf(fdfrm, "  <BRect  0 cm 0 cm %5.2lf cm %5.2lf cm>\n", width, height); /*4.04*/
    fprintf(fdfrm, "  <FrameType Below>\n  <NSOffset 0 cm>\n");
    fprintf(fdfrm, "  <Float No >\n");
    fprintf(fdfrm, "  <BLOffset 0.0 cm>\n  <AnchorAlign Left>\n");
    fprintf(fdfrm, "  <Cropped Yes>\n");
    return(0);
}

/*NH*/
int A2mFrGrfEnd(A2MGRF& ag)
{
    FILE    *fd = A2M_fdfrm.get();
    A2MPAR  *prFootnote = ag.ag_footnote.get();

    fprintf(fd, " > # end frame %d\n", A2M_FRAMEID++);
    if(prFootnote) A2mFrPrintPar(*prFootnote, 0, 0, 0, 0, -1, "");
    return(0);
}

int A2mFrGrfPen(const A2MPEN& pen)
{
    int     i;
    FILE    *fd = A2M_fdfrm.get();

    fprintf(fd, "<PenWidth %3.1lf pt> <ObColor `%s'> ", pen.p_width, pen.p_color);
    if(pen.p_nbsegments == 0) fprintf(fd, "<DashedPattern <DashedStyle Solid>>");
    else {
        fprintf(fd, "<DashedPattern <DashedStyle Dashed> <NumSegments %d>", pen.p_nbsegments);
        for(i = 0; i < pen.p_nbsegments; i++)
            fprintf(fd, "<DashSegment  %3.1lf pt> ", pen.p_segment[i]);
        fprintf(fd, ">");
    }
    return(0);
}

/*NH*/
int A2mFrGrfBrush(const A2MBRUSH& brush)
{
    FILE    *fd = A2M_fdfrm.get();

    fprintf(fd, "<DashedPattern <DashedStyle Solid>>");
    fprintf(fd, "<Fill %d> <ObColor `%s'> ", brush.b_fill, brush.b_color);
    return(0);
}

/*NH*/
int A2mFrGrfLine(int axis, double x1, double y1, double x2, double y2, int props)
{
    A2MPEN  pen;
    FILE    *fd = A2M_fdfrm.get();

    switch(axis) {
        case -1 :
            break;
        case  0 :
            x1 += GR_X_0;
            y1 += GR_Y_0;
            x2 += GR_X_0;
            y2 += GR_Y_0;
            break;
        default :
            x1 += GR_X_0;
            y1 += GR_Z_0;
            x2 += GR_X_0;
            y2 += GR_Z_0;
            break;
    }

    fprintf(fd, " <PolyLine <GroupID %d> <Pen 0> ", GR_obj_id);
    A2mFrGrfGetPen(props, pen);
    A2mFrGrfPen(pen);

    fprintf(fd, " <NumPoints 2> <Point %5.2f %5.2f> <Point %5.2f %5.2f>",
            x1, GR_HEIGHT -  y1,
            x2, GR_HEIGHT -  y2);
    fprintf(fd, " >\n");
    return(0);
}

/*NH*/
int A2mFrGrfText(int axis, double x, double y, const std::string& string, const std::string& align, const std::string& color)
{
    FILE    *fd = A2M_fdfrm.get();
    double  y_0;

    if(axis == 0) y_0 = GR_Y_0;
    else y_0 = GR_Z_0;

    fprintf(fd, "<TextLine <GroupID %d>", GR_obj_id);
    fprintf(fd, "  <Font <FTag `Graph'> <FColor `%s'>>", color.c_str());
    fprintf(fd, "  <TLAlignment %s> <TLOrigin %5.2f %5.2f> <String `%s'>",
            align.c_str(), GR_X_0 + x, GR_HEIGHT - (y_0 + y), string.c_str());
    fprintf(fd, " >\n");
    return(0);
}

/*NH
int A2mFrGrfLabel(int nbr, int type, A2MPAR * title, int props)
{
    int         i, line, col;
    double      x, y, width;
    FILE        *fd = A2M_fdfrm.get();

    line = nbr%3;
    col = nbr/3;

    x = col * GR_WIDTH/2.0 + A2M_FONTSIZE;
    y = (3.0 - line) * A2M_FONTSIZE;

    switch(type) {
	case 'L' :  A2mFrGrfLine(0,
			x - GR_X_0, y - GR_Y_0,
			x + 2 * A2M_FONTSIZE - GR_X_0, y - GR_Y_0,
			props);
		    break;
	case 'B' :  A2mFrGrfBox(0,
			x - GR_X_0, y - GR_Y_0 - A2M_FONTSIZE/2,
			(double) 2.0 * A2M_FONTSIZE, (double) 0.75 * A2M_FONTSIZE,
			props);
		    break;
    }

    A2mFrGrfPar(-1, x + 3.0*A2M_FONTSIZE, y - A2M_FONTSIZE/2,
	title, "Left", "Black");
    return(0);
}
*/
/*NH*/
int A2mFrGrfPar(int axis, double x, double y, A2MPAR& par, const std::string& align, const std::string& color)
{
    int         i;
    FILE        *fd = A2M_fdfrm.get();

    switch(axis) {
        case -1 :
            break;
        case  0 :
            x += GR_X_0;
            y += GR_Y_0;
            break;
        default :
            x += GR_X_0;
            y += GR_Z_0;
            break;
    }

    fprintf(fd, "<TextLine <GroupID %d>", GR_obj_id);
    fprintf(fd, "  <Font <FTag `%s'> <FColor `%s'>>", par.ap_tag.c_str(), color.c_str());
    fprintf(fd, "  <TLAlignment %s> <TLOrigin %5.2f %5.2f>", align.c_str(),
            x,  GR_HEIGHT - y);
    for(i = 0 ; i < par.ap_strs.size() ; i++) A2mFrPrintStr(fd, par, i);
    fprintf(fd, ">\n");
    return(0);
}

/*NH*/
int A2mFrGrfGroupObj(void)
{
    FILE    *fd = A2M_fdfrm.get();

    fprintf(fd, "<Group <GroupID %d> <ID %d>>\n", GR_graph_id, GR_obj_id);
    return(0);
}

/*NH*/
int A2mFrGrfGroup(void)
{
    FILE    *fd = A2M_fdfrm.get();

    fprintf(fd, "<Group <ID %d>>\n", GR_graph_id);
    return(0);
}


/*NH*/
int A2mFrGrfBox(int axis, double x, double y, double w, double h, int props)
{
    A2MBRUSH    brush;
    FILE        *fd = A2M_fdfrm.get();
    double      t, y_0 = 0;

    switch(axis) {
        case -1 :
            break;
        case  0 :
            x += GR_X_0;
            y_0 = GR_Y_0;
            break;
        default :
            x += GR_X_0;
            y_0 = GR_Z_0;
            break;
    }

    fprintf(fd,"<Rectangle <GroupID %d> <Pen 0> <PenWidth 0.2 pt>", GR_obj_id);
    A2mFrGrfGetBrush(props, brush);
    A2mFrGrfBrush(brush);

    if(h >= 0) t = y + h;
    else t = y;
    fprintf(fd,"<ShapeRect %5.2f %5.2f %5.2f %5.2f>>\n",
            x, GR_HEIGHT - y_0 - t, w, fabs(h));

    return(0);
}

/*NH*/
// vals: x,y pairs
int A2mFrGrfPolyLine(int axis, std::span<const double> vals, int props)
{
    int     i;
    int     nobs = (int)vals.size() / 2;
    A2MPEN  pen;
    FILE    *fd = A2M_fdfrm.get();
    double  y_0;

    if(axis == 0) y_0 = GR_Y_0;
    else y_0 = GR_Z_0;

    fprintf(fd, "<PolyLine <GroupID %d> <Fill 15> <Pen 0>", GR_obj_id);
    A2mFrGrfGetPen(props, pen);
    A2mFrGrfPen(pen);

    fprintf(fd, "<NumPoints %d>", nobs);
    for(i = 0; i < nobs; i++) {
        fprintf(fd, "<Point %5.2f %5.2f>",
                GR_X_0 + vals[i*2], GR_HEIGHT - (y_0 + vals[i*2+1]));
    }
    fprintf(fd, " >\n");
    return(0);
}

/*NH*/
int A2mFrGrfPolyBar(int axis, std::span<const double> vals, double width, int props)
{
    /*
        int     i,
    	    nbar = A2MGRFBARNB,
    	    cbar = A2MGRFBARCURRENT;

        for(i = 0; i < nobs; i++) {
    	A2mFrGrfBox(axis, vals[i*2] - (nbar/2.0 - cbar)*width, 0.0,
    			  width, vals[i*2+1], props);
        }
    */
    return(0);
}

/*********** TEMPORARY OBJECTS *******************/
/*NH*/
int A2mFrGrfGetPen(int props, A2MPEN& pen)
{
    extern A2MPEN      A2mFrGridPen;
    extern A2MPEN      A2mFrGrfdPen[12];
    extern int         A2MNBRPEN;

    if(props < 0)
        pen = A2mFrGridPen;
    else if(props == 0)
        pen = A2mFrGrfdPen[0];
    else    // series pens 1..A2MNBRPEN-2 (the last one is not defined): cycle when there are more series
        pen = A2mFrGrfdPen[1 + (props - 1) % (A2MNBRPEN - 2)];
    return(0);
}


/*NH*/
int A2mFrGrfGetBrush(int props, A2MBRUSH& brush)
{
    extern A2MBRUSH    A2mFrGrfdBrush[6];
    extern int         A2MNBRBRUSH;

    if(props <= 0)
        brush = A2mFrGrfdBrush[0];
    else    // series brushes 1..A2MNBRBRUSH-1: cycle when there are more bar series
        brush = A2mFrGrfdBrush[1 + (props - 1) % (A2MNBRBRUSH - 1)];
    return(0);
}


/******* FUNCTION TABLE FOR FRAME ***********/



