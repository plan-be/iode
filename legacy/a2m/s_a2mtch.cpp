/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"

int ChrtInit(void);
int ChrtEnd(int hdl);
int ChrtParams(int hdl, char *txt, double ym, double yM, double xm, double xM);
int ChrtAdd(int hdl, char *title, int axis, int type, int nobs, double *vals);

/**
 *  @brief TeeChart output: only the graphs are displayed.
 */
struct A2MCHRT : A2MOUTPUT
{
    int end() override { return(0); }

protected:
    int init(int ask) override { return(0); }
    void print_obj(A2MOBJ& ao) override { print_content(ao); }     // no message
    void print_grf(A2MGRF& ag) override;
};

/*NH*/
std::unique_ptr<A2MOUTPUT> A2mNewChrtOutput()
{
    return std::make_unique<A2MCHRT>();
}

/*NH*/
void A2MCHRT::print_grf(A2MGRF& ag)
{
    int     hdl;

    hdl = ChrtInit();
    A2mChrtPrintGrf(hdl, ag);
    ChrtEnd(hdl);
}

/*NH*/
int A2mChrtPrintGrf(int hdl, A2MGRF& grf)
{
    int     i;
    char    *title = grf.ag_title ? (char *)grf.ag_title->first_text() : 0;
    ChrtParams(hdl, title,
		    grf.ag_mins[1], grf.ag_maxs[1],
		    grf.ag_mins[2], grf.ag_maxs[2]);
    if(grf.ag_gxy.empty()) return(0);
    for(i = 0; i < (int)grf.ag_gxy.size(); i++) { /* JMP 25-02-03 */
	title = grf.ag_gxy[i].xy_title ? (char *)grf.ag_gxy[i].xy_title->first_text() : 0;
	ChrtAdd(hdl, title,
		     grf.ag_gxy[i].xy_axis, grf.ag_gxy[i].xy_type,
		     grf.ag_gxy[i].nobs(), grf.ag_gxy[i].xy_vals.data());
    }
    return(0);
}
