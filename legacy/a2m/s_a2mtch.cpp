/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"

int ChrtInit(void);
int ChrtEnd(int hdl);
int ChrtParams(int hdl, char *txt, double ym, double yM, double xm, double xM);
int ChrtAdd(int hdl, char *title, int axis, int type, int nobs, double *vals);

/*NH*/
int A2mChrtInit(const std::string& outfile)
{
    return(0);
}

/*NH*/
// prints the object ao and frees it
int A2mChrtPrintObj(std::unique_ptr<A2MOBJ> ao)
{
    int     hdl;

    if(ao->ao_type == A2M_GRF) {
	hdl = ChrtInit();
	A2mChrtPrintGrf(hdl, *ao->get<A2MGRF>());
	ChrtEnd(hdl);
	}

    return(0);
}

/*NH*/
int A2mChrtEnd(int hdl)
{
    return(0);
}

/*NH*/
int A2mChrtPrintGrf(int hdl, A2MGRF& grf)
{
    int     i;
    char    *title = 0;

    if(grf.ag_title && !grf.ag_title->ap_strs[0].as_txt.empty())
        title = (char *)grf.ag_title->ap_strs[0].as_txt.c_str();
    ChrtParams(hdl, title,
		    grf.ag_mins[1], grf.ag_maxs[1],
		    grf.ag_mins[2], grf.ag_maxs[2]);
    if(grf.ag_gxy.empty()) return(0);
    for(i = 0; i < (int)grf.ag_gxy.size(); i++) { /* JMP 25-02-03 */
	title = 0;
	if(grf.ag_gxy[i].xy_title && !grf.ag_gxy[i].xy_title->ap_strs[0].as_txt.empty())
	    title = (char *)grf.ag_gxy[i].xy_title->ap_strs[0].as_txt.c_str();
	ChrtAdd(hdl, title,
		     grf.ag_gxy[i].xy_axis, grf.ag_gxy[i].xy_type,
		     grf.ag_gxy[i].nobs(), grf.ag_gxy[i].xy_vals.data());
    }
    return(0);
}






