/* The A2M script language was created and developed by Jean-Marc Paul. */
#pragma once




/* s_a2mrd.cpp */
A2MFILE *A2mOpen(char *filename,int type);
int A2mClose(A2MFILE *af);
A2MPAR *A2mNewPar(char *tag);
int A2mSetParTag(A2MPAR *ap,unsigned char *tag);
int A2mFreePar(A2MPAR *ap);
int A2mFreeStrs(A2MSTR **as);
A2MTBL *A2mNewTbl(void);
A2MTOP *A2mNewTopic(void);
int A2mFreeTopic(A2MTOP *atp);
A2MPAGE *A2mNewPage(void);
int A2mFreePage(A2MPAGE *apg);
A2MLINE *A2mNewLine(void);
int A2mFreeLine(A2MLINE *al);
int A2mAddTblLine(A2MTBL *at,int type,int pos);
int A2mSetTblNc(A2MTBL *at,int nc);
int A2mFreeTbl(A2MTBL *at);
A2MGRF *A2mNewGrf(void);
int A2mFreeGrids(A2MGRID **grids);
int A2mFreeLabs(A2MLAB **labs);
int A2mFreeGXY(A2MGXY **gxy);
int A2mFreeGrf(A2MGRF *ag);
A2MOBJ *A2mNewObj(int type);
int A2mFreeObj(A2MOBJ *ao);
int A2mReadVar(A2MFILE *af,unsigned char **var);
int A2mReadInt(A2MFILE *af);
int A2mDefCh(A2MFILE *af,int *escch);
int A2mDefPar(A2MFILE *af,char *parname);
A2MOBJ *A2mReadLine(A2MFILE *af,int type);
A2MOBJ *A2mReadPage(A2MFILE *af);
A2MOBJ *A2mReadTopic(A2MFILE *af);
A2MOBJ *A2mReadPar(A2MFILE *af);
int A2mSupdbl(unsigned char *txt,int ljust);
int A2mReadTblLine(A2MFILE *af,A2MTBL *at,int pos);
int A2mReadTblWidth(A2MFILE *af,A2MTBL *at);
int A2mReadParLine(A2MFILE *af,A2MPAR **ap);
A2MOBJ *A2mReadTbl(A2MFILE *af);
int A2mEndTbl(A2MTBL* at);
int A2mReadGrTxt(A2MFILE *af,unsigned char **txt);
double A2mRead1Dbl(A2MFILE *af);
int A2mReadGrGrids(A2MFILE *af,A2MGRID ***grds);
int A2mReadGrLabs(A2MFILE *af,A2MLAB ***labs);
int A2mReadGrGrid(A2MFILE *af,short *grid);
int A2mReadGrXY(A2MFILE *af,A2MGXY ***gxys,int axis);
int A2mReadAlign(A2MFILE *af);
int A2mReadGrTY(A2MFILE *af,A2MGXY ***gxys,int axis);
int A2mSkipBrackets(A2MFILE *af);
A2MOBJ *A2mReadGraph(A2MFILE *af);
A2MOBJ *A2mReadCmd(A2MFILE *af);
int A2mReadCmdNoObj(A2MFILE *af,char str[]);
int A2mReadTShading(A2MFILE *af);
A2MOBJ *A2mRead(A2MFILE *af);
int A2mAddParStrAlloc(A2MSTR ***as,int *nl);
int A2mAddParStr(A2MSTR ***as,int *nl,A2MSTR *as_proto);
A2MSTR **A2mAddParLine(A2MSTR **as,unsigned char *txt);
unsigned char *A2mError(A2MFILE *af);
int A2mFindPpr(char *partag);
A2MPPR *A2mCreatePpr(char *partag);
int A2mReadParString(A2MFILE *af,unsigned char *str);
int A2mReadParVal(A2MFILE *af);
int A2mReadParChars(A2MFILE *af,char *chars,int upper);
int A2mReadParChar(A2MFILE *af);
int A2mReadParAlias(A2MFILE *af,A2MPPR *pp);
int A2mReadParDef(A2MFILE *af);
A2MPAR *A2mTxt2Par(char *tag,char *txt);
int A2mReadTopics(char* a2mfile);
int A2mFreeTopics(void);
int A2mReadA2mIni(char *filename);
int A2mAnalysePeriod(char *str,double *period,double *skip);
int A2mHHReplace1(U_ch* res, U_ch* txt, U_ch* txtu, A2MTOP* atp);
int A2mFreeAnchors(void);
int A2mFindAnchor(char *ref);
int A2mFreeFNotes(void);
int A2mAddFNote(char* ref);

/* s_a2mseg.cpp */
int A2mCreateParCatalog(A2MFILE *af);
int A2mSetParProps(char *tag,A2MPPR *pp);
int A2mSetFontProps(unsigned char *ctag,A2MFNT *fnt);
int A2mSetFont(A2MPAR *ap,A2MSTR *as,A2MFNT *fnt);
int A2mSplitStrs(A2MPAR *ap);
int A2mSplitStr(A2MSTR ***pas2,int *pn,unsigned char *txt,A2MFNT *fnt);
int A2mCalcNumbering(int numb,unsigned char *txt);
int A2mFrCatFile(FILE *fdout,char *outfile,char *ext);

/* s_a2mhtm.cpp */
int A2mToHtml(char *a2mfile,char *outfile, int wh);
int A2mToHtmlStrip(char* a2mfile, char* outfile, int strp, int wh);
int A2mHtmlInit(char *outfile,int wh);
int A2mHtmlEnd(void);
int A2mHtmlPrintObj(A2MOBJ *ao, int del);
int A2mHtmlCalcBlc(A2MPAR *ap);
int A2mHtmlOpenTab(int blc);
int A2mHtmlPrintPar(A2MPAR *ap,int tbl,int tcol);
int A2mHtmlFindTag(A2MPPR *pp,char *tag);
int A2mHtmlCalcTagFnt(char *tag,A2MFNT *fnt);
int A2mHtmlPrintStr(A2MPAR *ap,int n,A2MFNT *fntt, int tbl);
int A2mHtmlResetFont(void);
int A2mHtmlPrintAttr(A2MPAR *ap,int n,A2MFNT *fntt);
int A2mHtmlPrintChar(FILE *fd, int ch);
int A2mHtmlPrintTbl(A2MTBL *at);
int A2mHtmlPrintGrf(A2MGRF *ag);
int A2mHtmlAFrame(char *filename);
int A2mHtmlReadIni(char *filename);
int A2mHtmlHhp(char* outfile);
int A2mHtmlPrintFNotes(void);
int A2mHtmlPrintTopicCnt(A2MTOP *atp);
int A2mHtmlPrintTopic(A2MTOP* atp, int alias);
int A2mHtmlPrintTopicKey(A2MTOP* atp);
int A2mHtmlAnchor(char* ref);
int A2mHtmlFNote(char* ref);
int A2mReadAnchor(A2MFILE *af, int save);

/* s_a2mmsg.cpp */
void A2mMessage(char *msg);
/* Public A2mMessage */
extern void (*A2mMessage_super)(char* msg); // if not null, replaces the default implementation A2mMessage()
void A2mMessage_toggle(int IsOn);

/* s_a2mcsv.cpp */
int A2mToCsv(char *a2mfile,char *outfile);
int A2mCsvInit(char *outfile);
int A2mCsvEnd(void);
int A2mCsvPrintObj(A2MOBJ *ao);
int A2mCsvPrintPar(A2MPAR *ap,int tbl,int tcol);
int A2mCsvPrintStr(A2MPAR *ap,int n);
int A2mCsvPrintChar(int ch);
int A2mCsvPrintTbl(A2MTBL *at);
int A2mCsvPrintGrf(A2MGRF *ag);
int A2mCsvAFrame(char *filename);
int A2mCsvReadIni(char *filename);

/* s_a2mrtf.cpp */
int A2mToRtf(char *a2mfile,char *outfile,int wh);
int A2mRtfInit(char *outfile,int wh);
int A2mRtfEnd(char *outfile);
int A2mRtfPrintObj(A2MOBJ *ao);
int A2mRtfHpj(char *outfile);
int A2mRtfPrintTopic(A2MTOP *atp);
int A2mRtfPrintCntTxt(unsigned char *txt);
int A2mRtfPrintTopicCnt(A2MTOP *atp);
int A2mRtfPrintPar(A2MPAR *ap,int tbl);
int A2mRtfSetParProps(A2MPAR *ap,int tbl);
int A2mRtfPrintTxt(FILE *fd,unsigned char *txt);
int A2mRtfPrintStr(A2MPAR *ap,int n);
int A2mRtfPrintStrImage(A2MPAR *ap,int n);
int A2mRtfPrintAttr(A2MPAR *ap,int n);
int A2mRtfPrintChar(FILE *fd,int ch);
int A2mRtfPrintTbl(A2MTBL *at);
int A2mRtfPrintTblLines(A2MTBL *at,int hbf);
int A2mRtfCellxs(A2MTBL *at,int line,int hbf,int hline);
int A2mRtfCalcFirstLine(A2MTBL *at,int hbf);
int A2mRtfCalcLastLine(A2MTBL *at,int hbf);
int A2mRtfPrintGrf(A2MOBJ *ao);
int A2mRtfAFrame(char *filename,int type);
int A2mRtfHeader(void);
int A2mRtfStyles(void);
int A2mRtfReadIni(char *filename);
void A2mRtfPrintPgHeadFoot(U_ch * txt, int type);
int A2mRtfPrintPage(A2MPAGE* ap, int tbl);


/* s_a2mmem.cpp */
A2MFILE *A2mMemBegin(int dest,unsigned char *outfile,int ask);
int A2mMemRecord(A2MFILE *af,unsigned char *str);
int A2mMemRecordFile(A2MFILE *af,unsigned char *filename);
int A2mMemFlush(A2MFILE *af);
int A2mMemEnd(A2MFILE *af);

/* s_a2merr.cpp */
int A2mPrintError(A2MFILE *af,unsigned char *msg);

/* s_a2mfrm.cpp */
FILE *A2mFrOpenFile(char *outfile,char *ext);
int A2mFrUnlinkFiles(char *outfile);
int A2mToMif(char *a2mfile,char *outfile);
int A2mFrInit(char *outfile);
int A2mFrPrintObj(A2MOBJ *ao);
int A2mFrEnd(char *outfile);
int A2mFrPrintPar(A2MPAR *ap,int dest,int shift,int tbl,int grf,int just, U_ch *var);
int A2mFrPrintStr(FILE *fd,A2MPAR *ap,int n);
int A2mFrPrintChar(FILE *fd,int ch);
int A2mFrAFrame(FILE *fd,char *filename,int type);
int A2mFrPrintAttr(FILE *fd,A2MPAR *ap,int n);
int A2mFrPrintTbl(A2MTBL *at);
int A2mFrCalcShading(int val);
char *A2mFrRuling(int line);
int A2mFrPrintTblFmt(FILE *fd,A2MTBL *at);
int A2mFrPrintTblLines(A2MTBL *at,int hbf);
int A2mFrFontCatalog(void);
char *A2mFrAlignment(int just);
char *A2mFrNoYes(int ny);
char *A2mFrPlacement(int newpage);
char *A2mFrFontFamily(int family);
int A2mFrCatalogPar(void);
int A2mFrCatalog1Par(FILE *fd,A2MPPR *pp);
int A2mFrmReadIni(char *filename);
int A2mFrPrintGrf(A2MGRF *agrf);
int A2mFrGrfInit(A2MGRF *ag);
int A2mFrGrfEnd(A2MGRF *ag);
int A2mFrGrfPen(A2MPEN *pen);
int A2mFrGrfBrush(A2MBRUSH *brush);
int A2mFrGrfLine(int axis,double x1,double y1,double x2,double y2,int props);
int A2mFrGrfText(int axis,double x,double y,char *string,char *align,char *color);
int A2mFrGrfPar(int axis,double x,double y,A2MPAR *par,char *align,char *color);
int A2mFrGrfGroupObj(void);
int A2mFrGrfGroup(void);
int A2mFrGrfBox(int axis,double x,double y,double w,double h,int props);
int A2mFrGrfPolyLine(int axis,int nobs,double *vals,int props);
int A2mFrGrfPolyBar(int axis,int nobs,double *vals,double width,int props);
int A2mFrGrfPrepare(void);
int A2mFrGrfGetPen(int props,A2MPEN *pen);
int A2mFrGrfGetBrush(int props,A2MBRUSH *brush);

/* s_a2mgrf.cpp */
int A2mGrfPrint(A2MGRF *agrf);
int A2mGrfInit(A2MGRF *ag);
int A2mGrfEnd(A2MGRF *ag);
int A2mGrf(A2MGRF *agrf);
int A2mGrfTitle(A2MGRF *agrf);
int A2mGrfLegend(A2MGRF *agrf);
int A2mGrfBarNbr(A2MGRF *agrf);
int A2mGrfGrid(A2MGRF *agrf);
int A2mGrfXy(A2MGRF *agrf);
int A2mGrfBeginObj(void);
int A2mGrfEndObj(void);
int A2mGrfGroup(void);
int A2mGrfPlot(A2MGRF *agrf);
int A2mGrfOrigin(double *left,double *right);
int A2mGrfTranslate(double x,double y,double z);
int A2mGrfBox(int axis,double x,double y,double w,double h,int props);
int A2mGrfLine(int axis,double x1,double y1,double x2,double y2,int props);
int A2mGrfPlotGrid(A2MGRF *agrf,double *left,double *right,double *incr,int *nbdec);
int A2mGrfGridLine(A2MGRF *agrf,int type,double left,double right,double span,A2MPAR *text,int dir, double maxi, int level);
int A2mGrfPar(int axis,double x1,double y1,A2MPAR *par,char *align,char *color);
int A2mGrfPlotXy(int axis,int type,int nobs,double *vals,int props);
int A2mGrfPolyBar(int axis,int nobs,double *vals,double width,int props);
int A2mGrfMins(A2MGRF *agrf,double mins[],double maxs[]);
int A2mGrfIncr(A2MGRF *agrf, short grid, double mini, double maxi, double *incr, int *nbdec, double *left, double *right, double *lbar);
int A2mGrfLabel(int nbr,int type,A2MPAR *title,int props);
int A2mGrfPolyLine(int axis,int nobs,double *vals,int props);

#if defined(DOSWIN) || defined(SCRW32) || defined(WINDOWS)
/* s_a2mgdi.cpp */
int A2mGdiPrinterInit(HWND hWndOwner,int Dlg,unsigned char *JobTitle);
int A2mGdiAllInit(void);
int A2mGdiPrinterEnd(void);
int A2mGdiAllEnd(void);
int A2mToGdiPrinter(HWND hWndOwner,int Dlg,unsigned char *JobTitle,unsigned char *a2mfile);
int A2mGdiPrintObj(A2MOBJ *ao);
int A2mCalcObjSize(A2MOBJ *ao,int w);
int A2mGdiWriteObj(A2MOBJ *ao);
int A2mGdiPrepPar1(A2MPAR *ap);
int A2mGdiPrepPar2(A2MPAR *ap,int w);
int A2mPtsToPix(int pts);
int A2mGdiWritePar(A2MPAR *ap,int x,int y,int w,int just);
int A2mGdiCalcLineWH(A2MSTR **as,int from,int *w,int *h);
int A2mGdiPrintLine(A2MSTR **as,int from,int x,int y);
int A2mGdiCalcRect(A2MPAR *ap,int marg);
int A2mGdiCalcSubRect(A2MSTR **as,int from,int to,long *w,long *h);
int A2mGdiSetFont(A2MFNT *fnt);
int A2mGdiCalcSizes(A2MPAR *ap);
int A2mGdiPrepTbl1(A2MTBL *at);
int A2mGdiPrepTblWs(A2MTBL *at,int w);
int A2mGdiPrepTbl2(A2MTBL *at);
int A2mGdiCalcTblH(A2MTBL *at);
int A2mGdiTblTitleH(A2MTBL *at);
int A2mGdiTblFootnoteH(A2MTBL *at);
int A2mGdiSubTblH(A2MTBL *at,int from,int nc,int hbf);
int A2mGdiCalcTblW(A2MTBL *at,int from,int nc);
int A2mWriteTblHBFwr(A2MTBL *at,int from,int nc,int hbf,int i,int wr);
int A2mWriteTblHBF(A2MTBL *at,int from,int nc,int hbf);
int A2mWriteTblCellwr(A2MTBL *at,int line,int from,int j,int nc,int *cx,int cy,int *ch,int wr);
int A2mGdiWriteSubTbl(A2MTBL *at,int from,int nc,int w);
int A2mGdiWriteTbl(A2MTBL *at);
int A2mFormFeed(void);
int A2mPageTitle(unsigned char *txt,int yt,int yr,int just);
int A2mPageHead(void);
int A2mPageFoot(void);
int A2mGdiReadIni(char *filename);
int A2mGdiPrepGrf(A2MGRF *ag);
int A2mGdiWriteGrf(A2MGRF *ag);
int A2mGdiTsf(double x1,double y1,int *gx1,int *gy1);
int A2mGdiGrfInit(A2MGRF *ag);
int A2mGdiGrfEnd(A2MGRF *ag);
int A2mGdiGrfLine(int axis,double x1,double y1,double x2,double y2,int props);
int A2mGdiGrfPar(int axis,double x,double y,A2MPAR *par,char *align,char *color);
int A2mGdiGrfGroupObj(void);
int A2mGdiGrfGroup(void);
int A2mGdiGrfBox(int axis,double x,double y,double w,double h,int props);
int A2mGdiGrfPolyLine(int axis,int nobs,double *vals,int props);
int A2mGdiGrfPolyBar(int axis,int nobs,double *vals,double width,int props);
int A2mGdiSetPen(int pen);
int A2mGdiGrfPrepare(void);

/* s_a2memf.cpp */
int A2mGdiEMFInit(unsigned char *filename,int w,int h);
int A2mGdiEMFEnd(void);
int A2mGdiWMFEnd(void);
int A2mGdiWMFInit(unsigned char *filename,int w,int h);
int A2mToGdiEMF(unsigned char *a2mfile,unsigned char *outfile,int w,int h);
int A2mGdiEMFGrf(char *a2mfile,char *outfile);

/* s_a2mswf.cpp */
int A2mSWF_HTML(FILE* fd, int w, int h, A2MGRF* grf, int cnt);
int A2mSWFIni(void);

/* s_a2mgif.c (not part of legacy_a2m: A2mGIF_HTML() is a stub in s_a2mhtm.cpp) */
int A2mGIF_HTML(A2MGRF *go, U_ch* filename); 

/* s_a2mmd.cpp */
int A2mToMD(char* a2mfile, char* outfile);
int A2mMDInit(char* outfile);
U_ch *A2mReadFile(char *filename);
int A2mMDEnd(char* outfile);
int A2mMDPrintObj(A2MOBJ* ao, int del);
int A2mMDPrintTopic(A2MTOP *atp, int alias);
int A2mMDCalcBlc(A2MPAR* ap);
U_ch* A2mMDCalcResetAttrSTATIC(void);
U_ch* A2mMDCalcAttrSTATIC(A2MPAR* ap, int n, A2MFNT* fntt);
int A2mMDPrintAttr(A2MPAR* ap, int n, A2MFNT* fntt);
U_ch* A2mMDCalcCharSTATIC(int ch, int code);
char* A2mMDAFrame(char* filename);
char *A2mMDFNote(char* ref);
int A2mMDPrintFNotes(void);
U_ch* A2mMDCalcStr(A2MPAR* ap, int n, A2MFNT *fntt, int tbl, int code);
U_ch* A2mMDCalcStrs(A2MPAR* ap, A2MFNT* fnt, int tbl, int code);
U_ch *A2mMDCalcPar(A2MPAR* ap, int tbl, int tcol);
int A2mMDPrintPar(A2MPAR* ap, int tbl, int tcol);
int A2mMDFindTag(A2MPPR* pp, char* tag);
int A2mMDCalcTagFnt(char* tag, A2MFNT* fnt);
int A2mMDGetCenter(A2MPAR *ap);
int A2mMDPrintTbl(A2MTBL* at);
int A2mMDPrintGrf(A2MGRF* ag);
int A2mMDAnchor(char* ref);
char* A2mMDacatff(char* txt1, char* txt2);

/* s_a2mtch.cpp */
int A2mChrtInit(char* outfile);
int A2mChrtPrintObj(A2MOBJ *ao);
int A2mChrtEnd(int hdl);
int A2mChrtPrintGrf(int hdl, A2MGRF* grf);

#endif /* DOSWIN ... */

