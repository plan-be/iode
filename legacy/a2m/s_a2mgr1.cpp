/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"
#include "scr4/ini/s_ini.h"

extern FILE    *A2M_fdrtf;

/*NH*/
// prints the graph ao and frees it
int A2mRtfPrintGrf(std::unique_ptr<A2MOBJ> ao)
{
#if defined(SCRW32) || defined (DOSW32)
#ifndef NOEMF // Suppression des EMF/WMF pour iodew
    A2MGRF  *ag = ao->get<A2MGRF>();
    int     w, h;

    w = ag->ag_size[0] * 10;
    h = ag->ag_size[1] * 10;
    if(A2mGdiWMFInit("_scr4.wmf", w, h)) return(-1);

//    w = (ag->ag_size[0] * 1440.0) / 2.54;
//    h = (ag->ag_size[1] * 1440.0) / 2.54;
    w = ag->ag_size[0] * 1000.0;
    h = ag->ag_size[1] * 1000.0;

    A2mGdiPrintObj(std::move(ao));
    A2mGdiPrintObj(nullptr);
    A2mGdiWMFEnd();
    fprintf(A2M_fdrtf, "\n{{\\pict\\wmetafile8\\picw%d\\pich%d\n", w, h);
    SCR_dumphexfd("_scr4.wmf", A2M_fdrtf, 1);
    fprintf(A2M_fdrtf, "}\n\\par}\n");
    unlink("_scr4.wmf");
#endif    
#endif
    return(0);
}

