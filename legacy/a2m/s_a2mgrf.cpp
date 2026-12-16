/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"

extern  unsigned char A2M_GALIGN;


int     A2MGRFBARCURRENT, A2MGRFBARNB, A2MGRFMAXOBS, A2MGRFHASZ;
int     A2MGRFMULTI_NOBS;   // number of observations of the longest series (size of the stacked bar sums)
double  A2MGRFBARWIDTH;

int A2MGRFFONTSIZE=10;
double A2M_Margins[3];



// device on which the current graph is drawn (see A2MGRF::print())
static A2MGRFDEV *A2M_GRF_DEV = nullptr;

int A2MGRF::print(A2MGRFDEV& dev)
{
    A2M_GRF_DEV = &dev;
    init();
    draw();
    end();
    A2M_GRF_DEV = nullptr;
    return(0);
}

int A2MGRF::init()
{
    double  width = ag_size[0],
	    height = ag_size[1];

	A2MGRFID = A2mGrfBeginObj();
    memset(A2MGRF0, 0, sizeof(double) * 3);
    A2MGRFDIM[0] = width * A2MPCM;
    A2MGRFDIM[1] = height * A2MPCM;
    A2MGRFDIM[2] = height * A2MPCM;

    A2M_GRF_DEV->init(*this);
    return(0);
}

int A2MGRF::end()
{
    A2mGrfGroup();
    A2M_GRF_DEV->end(*this);
    return(0);
}

double GR_Box[4];

int A2MGRF::draw()
{
    draw_title();
    draw_grid();
    draw_xy();
    draw_legend();

	/* add box last (GR_Box is set by draw_grid(), which does nothing for a graph without series) */
	if(!ag_gxy.empty()) A2mGrfBox(0, GR_Box[0], GR_Box[1], GR_Box[2], GR_Box[3], 0);
    return(0);
}

int A2MGRF::draw_title()
{
	return(0);
}

int A2MGRF::draw_legend()
{
    double  x, y;

    if(ag_legends[0]) {
		x = GR_WIDTH-A2M_Margins[0]; y = A2M_Margins[1]- 2*A2M_FONTSIZE;
		A2M_GRF_DEV->par(-1, x, y, *ag_legends[0], "Right", "Black");
	}

	if(ag_legends[1]) {
		x = A2M_Margins[0]; y = GR_HEIGHT - A2M_FONTSIZE;
		A2M_GRF_DEV->par(-1, x, y, *ag_legends[1], "Left", "Black");
	}

	if(ag_legends[2]) {
		x = GR_WIDTH-A2M_Margins[0]; y = GR_HEIGHT - A2M_FONTSIZE;
		A2M_GRF_DEV->par(-1, x, y, *ag_legends[2], "Right", "Black");
    }
    return(0);

}

int A2MGRF::bar_nbr()
{
	int i, j, maxobs = 0, nobs;

	A2MGRFHASZ                  = 0;
	A2MGRFMULTI_NOBS    = 0;
	A2MGRFBARNB         = 0;
	A2MGRFBARCURRENT    = 0;
	A2MGRFBARWIDTH      = 10.0;


	for(i = 0; i < (int)ag_gxy.size(); i++) {
		if(ag_gxy[i].xy_axis == 1) A2MGRFHASZ = 1;
		A2MGRFMULTI_NOBS = std::max<int>(A2MGRFMULTI_NOBS, ag_gxy[i].nobs());
		if(ag_gxy[i].xy_type != 'B') continue;

		A2MGRFBARNB++;
		nobs = 0;
		for(j = 1; j < 2 * ag_gxy[i].nobs(); j = j + 2) {
		    if(A2mIsAvailable(ag_gxy[i].xy_vals[j])) nobs ++;
		}
		if(nobs > maxobs) maxobs = nobs;
    }
	if(A2MGRFBARNB != 0) {
		if(A2M_GR_MULTIBAR > 0) A2MGRFBARNB = 1 + A2MGRFHASZ;
		A2MGRFBARWIDTH = (ag_size[0] * A2MPCM)/((maxobs + 1) * A2MGRFBARNB * 2);
	}

	A2MGRFMAXOBS = maxobs;
    return(0);
}

/*
A2mGrfBarNbr(agrf)
A2MGRF  *agrf;
{
    int i, maxobs = 0;

    A2MGRFBARNB         = 0;
    A2MGRFBARCURRENT    = 0;
    A2MGRFBARWIDTH      = 10.0;

    for(i = 0; i < (int)agrf->ag_gxy.size(); i++) {
	if(agrf->ag_gxy[i].xy_type != 'B') continue;

	A2MGRFBARNB++;
	if(agrf->ag_gxy[i].nobs() > maxobs)
	    maxobs = agrf->ag_gxy[i].nobs();
    }
    if(A2MGRFBARNB != 0)
	A2MGRFBARWIDTH = (agrf->ag_size[0] * A2MPCM)/
	    ((maxobs + 1) * A2MGRFBARNB * 2);

	return(0);
}
*/
int A2M_NBGR;

int     GR_nbdec[3];
double  GR_incr[3], GR_left[3], GR_right[3];

int A2MGRF::draw_grid()
{
	double  nb_axes;
	int     i;
	int     nbgr;
	double  diff;
	std::array<int, 3>    nbdec;
	std::array<double, 3> mins, maxs, incr, left, right, lbar;

	// GB 16/03/2009
	if(ag_gxy.empty()) return(0);
	bar_nbr();
	A2M_NBGR = calc_mins(mins, maxs); // GB 16/03/2009
	if(A2M_NBGR > 2) nbgr = 3;
	else  nbgr = A2M_NBGR;

	for(i = 0; i < 3; i ++) {
		calc_incr(ag_grid[i], mins[i], maxs[i], incr[i], nbdec[i], left[i], right[i], lbar[i]);

		if(A2mIsAvailable(ag_mins[i]) && left[i] < ag_mins[i])
			left[i] = ag_mins[i];
		if(A2mIsAvailable(ag_maxs[i]) && right[i] > ag_maxs[i])
			right[i] = ag_maxs[i];

		if(i == 0 && A2MGRFBARNB != 0) {
			if(left[0]  == mins[0]) left[0]  -= lbar[0];
			if(right[0] == maxs[0]) right[0] += lbar[0];
		}
	}

	if(A2mIsAvailable(left[2]) && A2mIsAvailable(right[2])) // GB 16/03/2009
		nb_axes = 2.0;
	else
		nb_axes = 1.333;

	A2M_Margins[0] = 3*A2M_FONTSIZE;
	A2M_Margins[1] = (2 + nbgr) *A2M_FONTSIZE; // GB 16/03/2009
	A2M_Margins[2] = (2 + nbgr) *A2M_FONTSIZE; // GB 16/03/2009

	A2mGrfTranslate(A2M_Margins[0], A2M_Margins[1], A2M_Margins[2]);
	for(i = 0; i < 3; i ++) { // GB 16/03/2009
		if(!A2mIsAvailable(right[i]) || !A2mIsAvailable(left[i]))
			A2MGRFSCALE[i] = A2M_NAN;
		else {
			diff = right[i] - left[i];
			if(diff == 0)
				A2MGRFSCALE[i] = 1.0; /* JMP 26-04-02 */
			else {
			if(i == 0)
//                              A2MGRFSCALE[i] = (A2MGRFDIM[i] - (2*A2M_Margins[i]))/(right[i] - left[i]);
				A2MGRFSCALE[i] = (A2MGRFDIM[i] - (nb_axes*A2M_Margins[i]))/(right[i] - left[i]);
			else
//                              A2MGRFSCALE[i] = (A2MGRFDIM[i] - (A2M_Margins[i]+A2M_Margins[0]/2))/(right[i] - left[i]);
				A2MGRFSCALE[i] = (A2MGRFDIM[i] - A2M_Margins[i] - A2M_FONTSIZE)/(right[i] - left[i]);
			}
		}
	}

	A2mGrfOrigin(left, right);
	plot_grid(left, right, incr, nbdec);
	return(0);
}

int A2MGRF::draw_xy()
{
    if(ag_gxy.empty()) return(0);

    A2mGrfBeginObj();
    plot();
    A2mGrfEndObj();
    return(0);
}

int A2mGrfBeginObj(void)
{
    return(GR_obj_id++);
}

int A2mGrfEndObj(void)
{
    A2M_GRF_DEV->group_obj();
    return(0);
}

int A2mGrfGroup(void)
{
    A2M_GRF_DEV->group();
    return(0);
}

// Stacked bars (A2M_GR_MULTIBAR > 0): sums of the values per observation (index = position of the
// observation in the series, of any type), sized A2MGRFMULTI_NOBS
static std::vector<double> A2MGRFMULTI_Y, A2MGRFMULTI_Z;
int             A2MGRFMULTI_Y_STACK, A2MGRFMULTI_Z_STACK;

int A2MGRF::plot()
{
	int     i, pen = 1, brush = 1, sign = 1;
	A2MGXY  *gxy;

	A2MGRFBARNB = 0;
	for(i = 0; i < (int)ag_gxy.size(); i++) {
		gxy = &ag_gxy[i];
		if(gxy->xy_type == 'B' && A2M_GR_MULTIBAR == 0) A2MGRFBARNB++;
	}

	if(A2M_GR_MULTIBAR > 0) {
		A2MGRFBARNB = 1 + A2MGRFHASZ;
		A2MGRFMULTI_Y.assign(A2MGRFMULTI_NOBS, 0.0);
		A2MGRFMULTI_Y_STACK = 0;
		A2MGRFMULTI_Z.assign(A2MGRFMULTI_NOBS, 0.0);
		A2MGRFMULTI_Z_STACK = 0;
	}

	for(i = 0; i < (int)ag_gxy.size(); i++) {
		gxy = &ag_gxy[i];

		A2mGrfBeginObj();

		switch(gxy->xy_type) {
			case 'L' :  A2mGrfPlotXy(gxy->xy_axis, gxy->xy_type,
				gxy->xy_vals, pen);
				if(gxy->xy_title) A2mGrfLabel(i, gxy->xy_type, *gxy->xy_title, pen);   // series without title: no label
				pen++;
				break;
			case 'B' :  A2mGrfPlotXy(gxy->xy_axis, gxy->xy_type,
				gxy->xy_vals, brush);
				if(gxy->xy_title) A2mGrfLabel(i, gxy->xy_type, *gxy->xy_title, brush);   // series without title: no label
				if(A2M_GR_MULTIBAR > 0) {
					if(gxy->xy_axis == 0) A2MGRFMULTI_Y_STACK = 1;
					else                              A2MGRFMULTI_Z_STACK = 1;
				}
				brush ++;
				break;
			case 'S' :
				sign ++;
				break;
		}
		A2mGrfEndObj();
	}

	if(A2M_GR_MULTIBAR > 0) {
		A2MGRFMULTI_Y.clear();
		A2MGRFMULTI_Z.clear();
	}
	return(0);
}



int A2mGrfOrigin(const std::array<double, 3>& left, const std::array<double, 3>& right)
{
	GR_X_origin = GR_Y_origin = GR_Z_origin = 0.0;

	if(right[1] < 0) {
	A2mGrfTranslate(0.0, (double) fabs(right[1] - left[1]) * GR_Y_scale, 0.0);
	GR_Y_origin = right[1];
	}
	else {
	if(left[1] < 0) A2mGrfTranslate(0.0, (double) fabs(left[1]) * GR_Y_scale, 0.0);
	else GR_Y_origin = left[1];
	}

	if(right[2] < 0) {
	A2mGrfTranslate(0.0, 0.0, (double) fabs(right[2] - left[2]) * GR_Z_scale);
	GR_Z_origin = right[2];
	}
	else {
	if(left[2] < 0) A2mGrfTranslate(0.0, 0.0, (double) fabs(left[2]) * GR_Z_scale);
	else GR_Z_origin = left[2];
	}

    if(left[0] < 0) A2mGrfTranslate((double) fabs(left[0]) * GR_X_scale, 0.0, 0.0);
    else GR_X_origin = left[0];

    return(0);
}

int A2mGrfTranslate(double x, double y, double z)
{
    GR_X_0 += x;
    GR_Y_0 += y;
    GR_Z_0 += z;
    return(0);
}

int A2mGrfBox(int axis, double x, double y, double w, double h, int props)
{
    double  y_origin, y_scale;

    if(axis == 0) {
		y_origin = GR_Y_origin;
		y_scale  = GR_Y_scale;
	}
	else {
		y_origin = GR_Z_origin;
		y_scale  = GR_Z_scale;
	}

	A2M_GRF_DEV->box(axis, (x - GR_X_origin) * GR_X_scale, (y - y_origin) * y_scale,
	w * GR_X_scale, h * GR_Y_scale, props);

	return(0);
}


int A2mGrfLine(int axis, double x1, double y1, double x2, double y2, int props)
{
	double  y_origin, y_scale;

	if(axis == 0) {
		y_origin = GR_Y_origin;
		y_scale  = GR_Y_scale;
	}
	else {
		y_origin = GR_Z_origin;
		y_scale  = GR_Z_scale;
	}
	A2M_GRF_DEV->line(axis, (x1 - GR_X_origin) * GR_X_scale, (y1 - y_origin) * y_scale,
		(x2 - GR_X_origin) * GR_X_scale, (y2 - y_origin) * y_scale, props);

	return(0);
}

int A2MGRF::plot_grid(const std::array<double, 3>& left, const std::array<double, 3>& right, const std::array<double, 3>& incr, const std::array<int, 3>& nbdec)
{
	int      i, k, l, level, clevel;
	double   j, start, stop;
	char     fmt[10], label[80];

//    A2mGrfBox(0, left[0], left[1], right[0] - left[0], right[1] - left[1], 0);
	for(i = 0; i < 3; i++) {
		A2mGrfBeginObj();
		if(!A2mIsAvailable(left[i]) || !A2mIsAvailable(right[i])) continue;

		if(i == 0) k = 1;
		else k = 0;

		sprintf(fmt, "%c.%df", '%', nbdec[i]);
		start = ceil(left[i]/incr[i]) * incr[i];
		stop = right[i];

		level = 1 + ((stop - start)/incr[i])/20;   // GB 22/04/04
		clevel = 0;                                // GB 22/04/04
		for(j = start; j <= stop; j += incr[i]) {
			if(clevel == level) clevel = 0;
			// many decimals for very small increments: the label may not fit in 80 chars
			snprintf(label, sizeof(label), fmt, j);
			A2MPAR  par(ag_pprs, "Graph", label);
			grid_line(ag_grid[i], left[k], right[k], j, &par, i, right[i], clevel % level); // GB 22/04/04
			clevel ++;
			if(j + incr[i] == j) break;     // increment too small for the values: infinite loop
		}
		A2mGrfEndObj();
	}

	for(i = 0; i < 3; i++) {
		if(ag_labs[i].empty()) continue;

		A2mGrfBeginObj();
		if(i == 0) k = 1;
		else k = 0;

		for(A2MLAB& lab : ag_labs[i]) {
			grid_line('M', left[k], right[k], lab.al_val, lab.al_par.get(), i, right[i], 0); // GB 22/04/04
		}
		A2mGrfEndObj();
	}

	for(i = 0; i < 3; i++) {
		if(ag_grids[i].empty()) continue;

		A2mGrfBeginObj();
		if(i == 0) k = 1;
		else k = 0;

		for(const A2MGRID& grid : ag_grids[i]) {
			grid_line(grid.ag_type, left[k], right[k], grid.ag_val, NULL, i, right[i], 0);          // GB 22/04/04
		}
		A2mGrfEndObj();
	}


/*      A2mGrfBox(0, left[0], left[1], right[0] - left[0], right[1] - left[1], 0);*/

	GR_Box[0] = left[0];
	GR_Box[1] = left[1];
	GR_Box[2] = right[0] - left[0];
	GR_Box[3] = right[1] - left[1];

	return(0);
}

int A2MGRF::grid_line(int type, double left, double right, double span, A2MPAR *text, int dir, double maxi, int level)
{
	int     axis;
	char    align[10];
	double  w, x1, x2, y1, y2, xt, yt, lf, m;

	if(is_char_in(ag_grid[dir], "Tt") && A2M_GALIGN == 'M') m = 0.5;
	else m = 0.0;

	if(span == 0.0) type = 'M'; /* NULL Axis */
	if(type == 'N' || type == 'n') return(0);

	switch(dir) {
	case 1:
	case 2: lf = A2M_FONTSIZE/GR_X_scale;
		break;
	case 0: lf = A2M_FONTSIZE/GR_Y_scale;
		break;
    }

    switch(type) {
	case 't' :
	case 'm' :
	    w = left + lf/2; break;
	case 'T' :
	case 'M' :
	default  :     /* 0 (no .ggrid) or an unknown type: as 'M', the default of .ggrid */
	    w = right; break;
    }

	switch(dir) {
	case 0: x1 = span, y1 = left,
		x2 = span, y2 = w;
		xt = x2, yt = y1 - lf * (1+level*0.75);  // GB 22/04/04
		axis = 0;
		strcpy(align, "Center");
		break;
	case 1: x1 = left, y1 = span,
		x2 = w, y2 = span;
		xt = x1 - lf/2, yt = y1;
		axis = 0;
		strcpy(align, "Right");
		break;
	case 2:
		x1 = right - lf/2; /* Right always minor */
		x2 = right;
		y1 = span;
		y2 = span;
		xt = right + lf/2, yt = y1;
		axis = 1;
		strcpy(align, "Left");
		break;
    }

    if(type != 'N')  A2mGrfLine(axis, x1, y1, x2, y2, -1);   /* JMP 26-04-02 */

    if(text != NULL) {
	if(is_char_in(ag_grid[dir], "Tt") && A2M_GALIGN == 'M') {
	    if(xt + m <= maxi)
	       A2mGrfPar(axis, xt + m, yt, *text, align, "Black");
	}
	else
	    A2mGrfPar(axis, xt, yt, *text, align, "Black");
	}

    return(0);
}

int A2mGrfPar(int axis, double x1, double y1, A2MPAR& par, const std::string& align, const std::string& color)
{
    char    *ptr;
    double  y_origin, y_scale;

    if(axis == 0) {
	y_origin = GR_Y_origin;
	y_scale  = GR_Y_scale;
    }
    else {
	y_origin = GR_Z_origin;
	y_scale  = GR_Z_scale;
    }

    A2M_GRF_DEV->par(axis, (x1 - GR_X_origin) * GR_X_scale,
		 (y1 - y_origin) * y_scale,
		 par, align, color);

    return(0);
}

// vals: x,y pairs
int A2mGrfPlotXy(int axis, int type, std::span<const double> vals, int props)
{
	int     i, *stacked;
	int     nobs = (int)vals.size() / 2;
	double  width;
	double  y_origin, y_scale;
	double  *multi;

	if(axis == 0) {
		y_origin = GR_Y_origin;
		y_scale  = GR_Y_scale;
		multi = A2MGRFMULTI_Y.data();
		stacked = &A2MGRFMULTI_Y_STACK;
	}
	else {
		y_origin = GR_Z_origin;
		y_scale  = GR_Z_scale;
		multi = A2MGRFMULTI_Z.data();
		stacked = &A2MGRFMULTI_Z_STACK;
	}

	std::vector<double> scaled(2 * nobs);       // x,y pairs
	for(i = 0; i < nobs; i++) {
		if(A2mIsAvailable(vals[i*2])) scaled[i*2] = (vals[i*2] - GR_X_origin) * GR_X_scale;
		else scaled[i*2] = A2M_NAN;
		if(A2mIsAvailable(vals[i*2+1])) {
			if(A2M_GR_MULTIBAR == 0 || *stacked == 0)
				scaled[i*2+1] = (vals[i*2+1] - y_origin) * y_scale;
			else {
				scaled[i*2+1] = (vals[i*2+1]) * y_scale;
			}
		}
		else scaled[i*2+1] = A2M_NAN;

	}

	width = A2MGRFBARWIDTH;
	switch(type) {
	case 'L' :
		A2mGrfPolyLine(axis, scaled, props);
		break;

	case 'B' :
		if(A2M_GR_MULTIBAR > 0) {
			if (axis == 0) A2MGRFBARCURRENT = 0;
			else               A2MGRFBARCURRENT = 1;
		}
		A2mGrfPolyBar(axis, scaled, width, props);
		if(A2M_GR_MULTIBAR == 0) A2MGRFBARCURRENT++;
		break;
	}

	for(i = 0; i < nobs; i++) {
		if(A2mIsAvailable(vals[i*2+1])) {
			if(A2M_GR_MULTIBAR > 0)
				if(*stacked == 0) {
					multi[i] += (vals[i*2+1] - y_origin) * y_scale;
				}
				else
					multi[i] += (vals[i*2+1]) * y_scale;
		}
	}

    return(0);
}

// vals: x,y pairs
int A2mGrfPolyBar(int axis, std::span<const double> vals, double width, int props)
{
    int     i, nbar = A2MGRFBARNB, cbar = A2MGRFBARCURRENT;
    int     nobs = (int)vals.size() / 2;
    double      *multi;


    if(axis == 0) {
		multi = A2MGRFMULTI_Y.data();
    }
    else {
		multi = A2MGRFMULTI_Z.data();
	}

	for(i = 0; i < nobs; i++) {
		if(!A2mIsAvailable(vals[i*2]) || !A2mIsAvailable(vals[i*2+1])) continue;
		if(A2M_GR_MULTIBAR == 0) A2M_GRF_DEV->box(axis, vals[i*2] - (nbar/2.0 - cbar)*width, 0.0, width, vals[i*2+1], props);
		else A2M_GRF_DEV->box(axis, vals[i*2] - (nbar/2.0 - cbar)*width, multi[i], width, vals[i*2+1], props);
	}

	return(0);
}

int A2MGRF::calc_mins(std::array<double, 3>& mins, std::array<double, 3>& maxs) // GB 16/03/2009
{
	int     i, j, a, nbgr,hasZ;
	A2MGXY  *gxy;
	std::vector<double> multiy, multiz;     // sums per observation (stacked bars)

	for(i = 0; i < 3; i++) {
		mins[i] = A2M_NAN;
		maxs[i] = A2M_NAN;
	}

	hasZ = A2MGRFHASZ;
	if(A2M_GR_MULTIBAR > 0) {
/*
		maxnobs = 0;
		for(i = 0; i < (int)agrf->ag_gxy.size(); i++) {
			gxy = &agrf->ag_gxy[i];
			maxnobs = std::max<int>(maxnobs, gxy->nobs());
		}
*/
		multiy.assign(A2MGRFMULTI_NOBS, 0.0);
		multiz.assign(A2MGRFMULTI_NOBS, 0.0);
	}

	nbgr = 0;
	for(i = 0; i < (int)ag_gxy.size(); i++) {
		nbgr ++;
		gxy = &ag_gxy[i];
		for(j = 0; j < gxy->nobs(); j++) {
			a = 1 + gxy->xy_axis;

			if(A2mIsAvailable(gxy->xy_vals[2*j])) {
				/* MIN */
				if(!A2mIsAvailable(mins[0])) mins[0] = gxy->xy_vals[2 * j];
				else {
					if(mins[0] > gxy->xy_vals[2 * j]) mins[0] = gxy->xy_vals[2 * j];
				}

				/* MAX */
				if(!A2mIsAvailable(maxs[0])) maxs[0] = gxy->xy_vals[2 * j];
				else {
					if(maxs[0] < gxy->xy_vals[2 * j])
					maxs[0] = gxy->xy_vals[2 * j];
				}
			}

			if(A2mIsAvailable(gxy->xy_vals[2*j +1])) {
				/* MIN */
				if(!A2mIsAvailable(mins[a])) mins[a] = gxy->xy_vals[2 * j + 1];
				else {
					if(mins[a] > gxy->xy_vals[2 * j + 1])
					mins[a] = gxy->xy_vals[2 * j + 1];
				}

				/* MAX */
				if(A2M_GR_MULTIBAR > 0) {
					if(a == 1) multiy[j] += gxy->xy_vals[2 * j + 1];
					else       multiz[j] += gxy->xy_vals[2 * j + 1];
				}
				if(!A2mIsAvailable(maxs[a])) maxs[a] = gxy->xy_vals[2 * j + 1];
				else {
					if(maxs[a] < gxy->xy_vals[2 * j + 1])
					maxs[a] = gxy->xy_vals[2 * j + 1];
				}
			}
		}
	}

	if(A2M_GR_MULTIBAR > 0) {
		mins[1] = mins[2] = 0;
		for (j = 0; j < A2MGRFMULTI_NOBS; j ++) {
			if(!A2mIsAvailable(maxs[1]))  maxs[1] = multiy[j];
			else if(maxs[1] < multiy[j]) maxs[1] = multiy[j];

			if(hasZ)  {
				if(!A2mIsAvailable(maxs[2]))  maxs[2] = multiz[j];
				else if(maxs[2] < multiz[j]) maxs[2] = multiz[j];
			}
		}

	}

	for(i = 0; i < 3; i++) {
		if(A2mIsAvailable(ag_mins[i])) mins[i] = std::min<double>(mins[i], ag_mins[i]);
		if(A2mIsAvailable(ag_maxs[i])) maxs[i] = std::max<double>(maxs[i], ag_maxs[i]);

		if(mins[i] == maxs[i]) {
			mins[i] -= 1.0;
			maxs[i] += 1.0;
		}
	}

	return(nbgr);
}

int A2MGRF::calc_incr(short grid, double mini, double maxi, double& incr, int& nbdec, double& left, double& right, double& lbar)
{
    double  d, ld, x;

    if(!A2mIsAvailable(mini) || !A2mIsAvailable(maxi)) {
		left = incr = right = A2M_NAN;
		nbdec = -1;
		return(0);
	}

	d = (double) maxi - mini;
	ld =  pow(10.0, floor(log10(d)));

	while(d/ld  <= 3) ld /= 2;
	incr = ld;
//  lbar = ld;
	if(ld > 1) lbar = ld/5.0;
	else lbar = ld;

	if(grid == 'T' || grid == 't') {  /* GB 22/04/2004  */
		if (A2M_GALIGN == 'M' || A2M_GALIGN == 'm') incr = 1;
		else incr = std::max<double>(1.0, floor(incr));
	}

	/* get nbr of significant decimals */
	x = incr - floor(incr);
	if (x == 0.0) x = incr;
	nbdec = 0;
	while(x < 1 && x != 0) {
		nbdec++;
		x *= 10;
		x =  x - floor(x);
	}

	if(grid == 'T' || grid == 't') {  /* GB 20/05/2004 no gap at right and left*/
		left = mini;
		right = maxi;
	}
	else {
		left = (ceil(mini/incr) - 1) * incr;
		right= (floor(maxi/incr) + 1) * incr;
	}

	if(fabs(mini) - fabs(left) == incr) left = mini;
	if(fabs(right) - fabs(maxi) == incr) right = maxi;

	return(0);
}

int A2MPAR::is_empty()
{
	int             i;
	A2MSTR  *as;

	for(i = 0; i < ap_strs.size(); i++) {
		as = &ap_strs[i];
		if(!as->as_txt.empty()) return(0);   // Not Empty
	}
	return(1); // Empty Par
}

int A2mGrfLabel(int nbr, int type, A2MPAR& title, int props)
{
	int         i, line, col;
	double      x, y, width;

	if(title.is_empty()) return(0); // GB 17/03/2009

	line = nbr%3;
	col = nbr/3;

	x = col * GR_WIDTH/2.0 + A2M_FONTSIZE;
	if(A2M_NBGR < 4)
		y = (0.9 * A2M_NBGR - line) * A2M_FONTSIZE;
	else
		y = (2.7 - line) * A2M_FONTSIZE;

    switch(type) {
    /*
	case 'L' :  A2M_GRF_DEV->line(0,
			x - GR_X_0,
			y - GR_Y_0 - A2M_FONTSIZE / 2,
			x + 2 * A2M_FONTSIZE - GR_X_0,
			y - GR_Y_0 - A2M_FONTSIZE / 2,
			props);
		    break;
	case 'B' :  A2M_GRF_DEV->box(0,
			x - GR_X_0, y - GR_Y_0 - A2M_FONTSIZE,
			(double) 2.0 * A2M_FONTSIZE, (double) 0.75 * A2M_FONTSIZE,
			props);
		    break;
    */
	case 'L' :  A2M_GRF_DEV->line(-1,
			x,
			y + A2M_FONTSIZE / 3,
			x + 2 * A2M_FONTSIZE,
			y + A2M_FONTSIZE / 3,
			props);
		    break;
	case 'B' :  A2M_GRF_DEV->box(-1,
			x, y - 0.075 * A2M_FONTSIZE,
			(double) 2.0 * A2M_FONTSIZE, (double) 0.75 * A2M_FONTSIZE,
			props);
		    break;
    }

    A2M_GRF_DEV->par(-1, x + 3.0*A2M_FONTSIZE, y, title, "Left", "Black");

    return(0);
}


// vals: x,y pairs
int A2mGrfPolyLine(int axis, std::span<const double> vals, int props)
{
    int     i, start, stop;
    int     nobs = (int)vals.size() / 2;

    i = 0;
    while(i < nobs) {
		for(; i < nobs; i++) if(A2mIsAvailable(vals[i*2]) && A2mIsAvailable(vals[i*2+1])) break;
		start = i;

		for(; i < nobs; i++) if(!A2mIsAvailable(vals[i*2]) || !A2mIsAvailable(vals[i*2+1])) break;
		stop = i;

		A2M_GRF_DEV->poly_line(axis, vals.subspan(start * 2, (stop - start) * 2), props);
	}

	return(0);
}












