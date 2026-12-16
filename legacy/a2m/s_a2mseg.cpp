/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"

/******** Catalogue de paragraphes *********************/

int A2M_DFT_LMARGIN = 0; /* JMP 23-03-98 */

//int A2M_MAXPARLEVEL = 3;

int A2MFILE::create_par_catalog()
{
    CPPFILE *cpp = af_cpp.get();
    U_ch    buf[512];
    int     size, i;

    if(A2M_FONTSIZE < 6) A2M_FONTSIZE = 6;
    if(A2M_TFONTSIZE < 4) A2M_TFONTSIZE = 4;
    if(A2M_FONTINCR < 2) A2M_FONTINCR = 2;

    // Titres
    for(i = A2M_MAXPARLEVEL ; i >= 3 ; i--) {
	sprintf((char *)buf,".pardef tit_%d copy=tit_3 html=%d number=%d\n",  i, i + 1, i + 1);
	CppRecord(cpp, buf);
	}
    size = A2M_FONTSIZE + A2M_FONTINCR;
    sprintf((char *)buf, ".pardef tit_2 copy=tit_1 html=3 spaceb=%d spacea=%d size=%d number=3\n", size, size/2, size);
    CppRecord(cpp, buf);
    size = A2M_FONTSIZE + 2 * A2M_FONTINCR;
    sprintf((char *)buf, ".pardef tit_1 html=2 bold=y spaceb=%d spacea=%d keepwn=y size=%d number=2 lmargin=%d family=%c\n", size, size/2, size, A2M_DFT_LMARGIN, A2M_FONTFAMILY);
    CppRecord(cpp, buf);
    size = A2M_FONTSIZE + 4 * A2M_FONTINCR;
    sprintf((char *)buf, ".pardef tit_0 html=1 spaceb=%d spacea=%d bold=y keepwn=y size=%d number=1 justify=center newpage=y family=%c\n", size, size/2, size, A2M_FONTFAMILY);
    CppRecord(cpp, buf);

    // Enums
    for(i = A2M_MAXPARLEVEL ; i > 0 ; i--) {
	sprintf((char *)buf, ".pardef enum_%d copy=enum_0 lmargin=%d\n", i, 24 + 8 * i);
	CppRecord(cpp, buf);
	}
    CppRecord(cpp, (U_ch *)".pardef enum_0 copy=par_0 lmargin=24 bullet=y\n");

    // Courrier avec shift
    for(i = A2M_MAXPARLEVEL ; i >= 0 ; i--) {
	sprintf((char *)buf, ".pardef cmde_%d copy=cmd_0 lmargin=%d\n", i, A2M_DFT_LMARGIN + 16 + 8 * i);
	CppRecord(cpp, buf);
	}
    // Courrier à la marge
    for(i = A2M_MAXPARLEVEL ; i > 0 ; i--) {
	sprintf((char *)buf, ".pardef cmd_%d copy=cmd_0\n", i);
	CppRecord(cpp, buf);
	}

    size = A2M_FONTSIZE;
    sprintf((char *)buf, ".pardef cmd_0 spaceb=2 spacea=4 size=%d color=green lmargin=%d family=courier bold=y family=C\n", size, A2M_DFT_LMARGIN);
    CppRecord(cpp, buf);

    // Notes, pari, pari2, parb, parb2
    size = A2M_FONTSIZE;
    sprintf((char *)buf, ".pardef note spaceb=6 spacea=6 size=%d color=red lmargin=%d family=%c\n", size, A2M_DFT_LMARGIN, A2M_FONTFAMILY);
    CppRecord(cpp, buf);

    size = A2M_FONTSIZE; /* JMP 29-10-97 */
    sprintf((char *)buf, ".pardef pari2 copy=pari spaceb=%d spacea=%d size=%d\n", size, size/2, size); /* JMP 29-10-97 */
    CppRecord(cpp, buf);

    size = A2M_FONTSIZE + A2M_FONTINCR;

    sprintf((char *)buf, ".pardef paru2 copy=paru size=%d\n", size - 1);
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef paru copy=par_0 italic=n bold=n underline=y keepwn=y spaceb=%d spacea=%d size=%d\n", size, size/2, size);
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef pari2 copy=pari size=%d\n", size - 1);
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef pari copy=par_0 italic=y bold=yes underline=n keepwn=y spaceb=%d spacea=%d size=%d\n", size, size/2, size);
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef parb2 copy=parb size=%d\n", size - 1);
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef parb copy=par_0 bold=y keepwn=y spaceb=%d spacea=%d size=%d\n", size, size/2, size);
    CppRecord(cpp, buf);

    size = A2M_FONTSIZE - A2M_FONTINCR;
    sprintf((char *)buf, ".pardef PageNum italic=y lmargin=0 size=8 spacea=0 spaceb=0 family=Times\n");
    CppRecord(cpp, buf);

    sprintf((char *)buf, ".pardef GraphFooter spaceb=0 spacea=0 lmargin=0 size=8 family=%c\n", A2M_TFONTFAMILY);
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef GraphHeader spaceb=0 spacea=0 lmargin=0 size=8 bold=yes family=%c\n", A2M_TFONTFAMILY);
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef GraphLegend spaceb=0 spacea=0 lmargin=0 size=8 italic=yes family=%c\n", A2M_TFONTFAMILY);
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef GraphLabel spaceb=0 spacea=0 lmargin=0 size=8 family=%c\n", A2M_TFONTFAMILY);
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef GraphTitle copy=TableTitle justify=center\n");
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef GraphFootnote copy=TableFootnote\n");
    CppRecord(cpp, buf);

    sprintf((char *)buf, ".pardef Table copy=TableTitle justify=left\n");
    CppRecord(cpp, buf);
    size = A2M_FONTSIZE;
    sprintf((char *)buf, ".pardef TableTitle bold=y lmargin=0 size=%d spacea=%d spaceb=%d family=%c\n", size, size, size, A2M_FONTFAMILY); /* JMP 26-02-98 */
    CppRecord(cpp, buf);

    size = A2M_FONTSIZE;
    sprintf((char *)buf, ".pardef TableFootnote italic=y lmargin=0 size=%d spacea=%d spaceb=%d family=%c\n", size, size, size/2, A2M_FONTFAMILY);
    CppRecord(cpp, buf);

    CppRecord(cpp, (U_ch *)".pardef HeaderLeft   copy=TableHeader justify=Left\n");
    CppRecord(cpp, (U_ch *)".pardef HeaderCenter copy=TableHeader justify=Center\n");
    CppRecord(cpp, (U_ch *)".pardef HeaderRight  copy=TableHeader justify=Right\n");
    CppRecord(cpp, (U_ch *)".pardef HeaderDec    copy=TableHeader justify=Decimal\n");
    CppRecord(cpp, (U_ch *)".pardef HeaderJust   copy=TableHeader justify=Justify\n");

    CppRecord(cpp, (U_ch *)".pardef FooterLeft   copy=TableFooter justify=Left\n");
    CppRecord(cpp, (U_ch *)".pardef FooterCenter copy=TableFooter justify=Center\n");
    CppRecord(cpp, (U_ch *)".pardef FooterRight  copy=TableFooter justify=Right\n");
    CppRecord(cpp, (U_ch *)".pardef FooterDec    copy=TableFooter justify=Decimal\n");
    CppRecord(cpp, (U_ch *)".pardef FooterJust   copy=TableFooter justify=Justify\n");

    CppRecord(cpp, (U_ch *)".pardef CellLeft   copy=TableCell justify=Left\n");
    CppRecord(cpp, (U_ch *)".pardef CellCenter copy=TableCell justify=Center\n");
    CppRecord(cpp, (U_ch *)".pardef CellRight  copy=TableCell justify=Right\n");
    CppRecord(cpp, (U_ch *)".pardef CellDecimal copy=TableCell justify=Decimal\n");
    CppRecord(cpp, (U_ch *)".pardef CellJust   copy=TableCell justify=Justify\n");

    CppRecord(cpp, (U_ch *)".pardef TableFooter copy=TableCell bold=y italic=yes\n");
    CppRecord(cpp, (U_ch *)".pardef TableHeader copy=TableCell bold=y\n");


    size = A2M_TFONTSIZE;
    sprintf((char *)buf, ".pardef TableCell lmargin=0 size=%d spacea=0 spaceb=0 family=%c\n", size, A2M_TFONTFAMILY); /* JMP 26-02-98 */
    CppRecord(cpp, buf);

    // Para pour enum
    for(i = A2M_MAXPARLEVEL ; i >= 0 ; i--) {
	sprintf((char *)buf, ".pardef pare_%d copy=par_0 lmargin=%d\n", i, A2M_DFT_LMARGIN + 16 + i * 8);
	CppRecord(cpp, buf);
	}

    // Para std : ts alignés sur la marge
    for(i = A2M_MAXPARLEVEL ; i > 0 ; i--) {
	sprintf((char *)buf, ".pardef par_%d copy=par_0\n", i);
	CppRecord(cpp, buf);
	}

    size = A2M_FONTSIZE;
    sprintf((char *)buf, ".pardef par_0 spaceb=2 spacea=4 size=%d lmargin=%d family=%c justify=justify\n",
		    size, A2M_DFT_LMARGIN, A2M_FONTFAMILY); /* JMP 12-02-99 */
    CppRecord(cpp, buf);

    // Newpage
    CppRecord(cpp, (U_ch *)".pardef newpage lmargin=0 size=2 spacea=0 spaceb=0 newpage=y\n"); /* JMP 17-01-02 */

    // Para pour Header et Footer
    sprintf((char *)buf, ".pardef Header copy=footer\n");
    CppRecord(cpp, buf);
    sprintf((char *)buf, ".pardef Footer family=%c size=%d justify=center\n", A2M_FONTFAMILY, A2M_FONTSIZE - 2);
    CppRecord(cpp, buf);

    return(0);
}

/**
 *  @brief Returns the properties of the tag `tag`, or those of "par_1" if `tag` is not in the
 *         catalog, or default properties if "par_1" is not in the catalog either.
 */
A2MPPR A2MPPRCAT::get(const std::string& tag) const
{
    int     pprnb;

    pprnb = find(tag);
    if(pprnb < 0) pprnb = find("par_1");
    if(pprnb < 0) return A2MPPR();
    return pprs[pprnb];
}

int A2MFNT::set_props(const std::string& ctag)
{
    return(0);
}

/**
 *  @brief Sets `fnt` to the font of the paragraph.
 */
int A2MPAR::set_font(A2MFNT& fnt) const
{
    fnt = ap_ppr.pp_fnt;
    return(0);
}

/**
 *  @brief Sets `fnt` to the font of the paragraph modified by the attributes of the substring `as`.
 */
int A2MPAR::set_font(const A2MSTR& as, A2MFNT& fnt) const
{
    const A2MFNT  *asfnt;

    set_font(fnt);
    asfnt = &(as.as_fnt);
    fnt.set_props(as.as_ctag);

    fnt.af_size += asfnt->af_asize;
    if(asfnt->af_color    ) fnt.af_color    = asfnt->af_color;
    if(asfnt->af_family   ) fnt.af_family   = asfnt->af_family   ;
    if(asfnt->af_italic   ) fnt.af_italic   = asfnt->af_italic   ;
    if(asfnt->af_bold     ) fnt.af_bold     = asfnt->af_bold     ;
    if(asfnt->af_underline) fnt.af_underline= asfnt->af_underline;
    if(asfnt->af_strike   ) fnt.af_strike   = asfnt->af_strike   ;
    if(asfnt->af_pos      ) fnt.af_pos      = asfnt->af_pos      ;
    if(asfnt->af_caps     ) fnt.af_caps     = asfnt->af_caps     ;

    return(0);
}


/* Génère des segments de strings avec des séparateurs
    uniquement où c'est permis et adaptation des fonts */

int A2MPAR::split_strs()
{
    A2MSTRLIST  as2;
    A2MSTR  *as;
    A2MFNT  fnt;
    int     i;
    std::string buf;

    set_ppr();

    if(A2M_NUMBERS && ap_ppr.pp_number) {
	A2mCalcNumbering(ap_ppr.pp_number - 1, buf);
	if(ap_strs.empty()) set_font(fnt);
	else                set_font(ap_strs[0], fnt);
	as2.split(buf, fnt);
	}

    for(i = 0 ; i < ap_strs.size() ; i++) {
	as = &ap_strs[i];
	set_font(*as, fnt);
	switch(as->as_type) {
	    case A2M_NEWLINE :
		as2.add(A2M_NEWLINE);
		break;
	    case A2M_IMAGE   :
	    case A2M_IMAGEF  :
	    case A2M_IMAGER  :
	    case A2M_IMAGEFR : {
		A2MSTR& img = as2.add(A2M_IMAGE);
		img.as_txt  = as->as_txt;
		break;
		}
	    case A2M_TAB     :
		as2.split(" ", fnt);
		break;
	    case A2M_TEXT    :
		as2.split(as->as_txt, fnt);
		break;
	    }
	}

    as2.add(A2M_SEP);
    ap_as2 = std::move(as2);
    return(0);
}

/**
 *  @brief Appends the words of `txt` (separated after one of " ,+;*") to the list, each
 *         followed by an A2M_SEP substring.
 */
void A2MSTRLIST::split(const std::string& txt, const A2MFNT& fnt)
{
    size_t  start = 0, end;

    while(start < txt.size()) {
	end = txt.find_first_of(" ,+;*", start);
	A2MSTR& as = add(A2M_TEXT);
	as.as_txt = txt.substr(start, end == std::string::npos ? std::string::npos : end + 1 - start);
	as.as_fnt = fnt;
	if(end == std::string::npos) return;
	add(A2M_SEP);
	start = end + 1;
	}
}

int A2M_NUMB[10];

int A2mCalcNumbering(int numb, std::string& txt)
{
    int     i;

    txt.clear();
    // numb comes from the input (.pardef ... number=n): ignore the levels out of the counters
    if(numb < 0 || numb > (int)(sizeof(A2M_NUMB) / sizeof(A2M_NUMB[0]))) return(0);
    for(i = numb ; i < sizeof(A2M_NUMB) / sizeof(A2M_NUMB[0]); i++)
	A2M_NUMB[i] = 0;
    if(numb == 0) return(0);

    A2M_NUMB[numb - 1]++;

    if(numb == 1)
	txt = std::to_string(A2M_NUMB[0]) + ". ";
    else {
	for(i = 0 ; i < numb - 1; i++)
	    txt += std::to_string(A2M_NUMB[i]) + ".";
	txt += std::to_string(A2M_NUMB[numb - 1]) + " ";
	}

    return(0);
}

int A2mFrCatFile(FILE * fdout, const std::string& outfile, const std::string& ext)
{
    char    buf[256];
    FILE    *fd;
    int     ch;

    SCR_change_ext(buf, (char *)outfile.c_str(), (char *)ext.c_str());
    fd = fopen(buf, "r");
    if(fd == 0) return(-1);
    while(1) {
	ch = getc(fd);
	if(ch == EOF) break;
	putc(ch, fdout);
	}
    fclose(fd);
    return(0);
}






