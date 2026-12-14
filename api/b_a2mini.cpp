/**
 *  @header4iode
 *
 *  List of functions
 *  -----------------
 *      void B_A2mSetRtfTitle(U_ch* title)  Modifies the RTF title (A2M_RTF_TITLE)
 *      void B_A2mSetRtfCopy(U_ch* title)   Modifies the RTF copyrights text (A2M_RTF_COPYRIGHT)
 *  
 *  
 *  List of global variables
 *  ------------------------
 *      double   A2M_GWIDTH = 9.5       Default graph width in cm
 *      double   A2M_GHEIGHT = 6.5      Default graph height in cm
 *      int      A2M_BOXWIDTH = 1       Width of the box around the graphs (0 for no box)
 *      int      A2M_BACKBRUSH = 50     Intensity of the graph background brushes
 *      int      A2M_BACKCOLOR = 'b'    Color of the graph background: one of "Bwrgbcmy"
 *      int      A2M_GIF_TRCOLOR_NB     Number of the TR color of the gif graphs // JMP 1/5/2022 
 *  
 */
#include "api/b_a2mini.h"
#include "api/legacy/a2m/s_proa2m.h"      // A2mGIF_HTML


// Called by the HTML output of A2M (api/legacy/a2m/s_a2mhtm.c): GIF graphs are not generated
int A2mGIF_HTML(A2MGRF *go, unsigned char* filename)
{
    return 0;
}


/**
 *  Modifies the RTF title (A2M_RTF_TITLE = title of the .hlp help file).
 *  title is transformed in ANSI coding when saved in A2M_RTF_TITLE.
 *  
 *  @param [in] unsigned char* title    title in OEM coding
 */
void B_A2mSetRtfTitle(U_ch* title)
{
    if(title == 0) return;
    SCR_free(A2M_RTF_TITLE);
    A2M_RTF_TITLE = SCR_stracpy(title);
    SCR_strip(A2M_RTF_TITLE);
    SCR_OemToAnsi(A2M_RTF_TITLE, A2M_RTF_TITLE);
}


/**
 *  Modifies the RTF copyrights text (A2M_RTF_COPYRIGHT = copyright text of the .hlp help file).
 *  title is transformed in ANSI coding when saved in A2M_RTF_COPYRIGHT.
 *  
 *  @param [in] unsigned char* title    title in OEM coding
 */
void B_A2mSetRtfCopy(U_ch* title)
{
    if(title == 0) return;
    SCR_free(A2M_RTF_COPYRIGHT);
    A2M_RTF_COPYRIGHT = SCR_stracpy(title);
    SCR_strip(A2M_RTF_COPYRIGHT);
    SCR_OemToAnsi(A2M_RTF_COPYRIGHT, A2M_RTF_COPYRIGHT);
}
