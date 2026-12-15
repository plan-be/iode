/**
 *  @header4iode
 *  
 *  Functions to generate IODE graphs in A2M format.
 *  The graphs are based on 
 *      - Table structures and a GSample definition, or
 *      - VAR list(s) or combination(s) or VARS. 
 */
#include "api/pch.h"
#include "api/b_errors.h"
#include "api/b_a2mini.h"
#include "api/k_lang.h"
#include "api/objs/kdb.h"
#include "api/objs/objs.h"
#include "api/objs/variables.h"
#include "api/print/print.h"
#include "api/write/write.h"


/**
 *  Displays the table tbl as a graph (in level) on the full sample of the current WS.
 *  
 *  @param [in] Table*    tbl table to print
 *  @return     int         0 on success, -1 on error 
 */
int T_GraphTest(const std::shared_ptr<Table> tbl_ptr)
{
    char gsmpl[20];

    if(!tbl_ptr)
        return -1;

    std::shared_ptr<Sample> smpl = global_ws_var->get_sample();
    if(!smpl) 
        return -1;

    W_InitDisplay();
    std::string str_period = smpl->start_period.to_string();
    sprintf(gsmpl, "%s:%d", (char*) str_period.c_str(), smpl->nb_periods); /* JMP 28-11-93 */
    //KT_nb = 1; // JMP 11/05/2022
    if(T_graph_tbl_1(tbl_ptr, gsmpl, 1)) 
    { // JMP 11-05-2022 : mode = 1 => display 
        std::string err_msg = "Testing failed ...";
        error_manager.append_error(err_msg);
        return -1;
    }

    std::string title = tbl_ptr->get_title(false);
    W_EndDisplay((char*) title.c_str(), -1, -1, -1, -1);
    return 0;
}

static char *T_GRIDS[] = {"MM", "NN", "mm"}; // Grids (Horiz/Vert) M=Major, m = minor, N = no grid 

/**
 *  Initialises a graph by sending a2m commands to W_printf().
 *  
 *  @param [in] double  w       width of the graph (in cm)
 *  @param [in] double  h       height ofg the graph (in cm)
 *  @param [in] int     xgrid   type of x grids (0-2). 0=T, 1=N, 2=t (see a2m for more infos)
 *  @param [in] int     ygrid   type of y grids (0-2). 0=MM, 1=NN, 2=mm (see a2m for more infos)
 *  @param [in] double  ymin    IODE_NAN or min value of the y axis
 *  @param [in] double  ymax    IODE_NAN or max value of the y axis
 *  @param [in] double  zmin    IODE_NAN or min value of the z axis
 *  @param [in] double  zmax    IODE_NAN or max value of the z axis
 *  @param [in] int     align   type of alignment of bars (0-2). 0=L, 1=M, 2=R (see a2m for more infos)
 *  @param [in] int     box     size of the box around the graph (0 for no box)
 *  @param [in] int     brush   id of the background brush (see a2m manual)
 *  @return     int             0 always
 */
int T_GraphInit(double w, double h, 
            int xgrid, int ygrid, 
            double ymin, double ymax, double zmin, 
            double zmax, int align, int box, int brush)
{
    W_printf((char*) ".gb %.2lf %.2lf\n", w, h);
    W_printf((char*) ".ggrid %c%s\n", "TNt"[xgrid], T_GRIDS[ygrid]); /* JMP 26-11-2003 */

    W_printf((char*) ".galign %c\n", "LMR"[align]);
    W_printf((char*) ".gbox %d %c %d\n", box, A2M_BACKCOLOR, brush);


    if(IODE_IS_A_NUMBER(ymin)) W_printf((char*) ".gyMin %lg\n", ymin);
    if(IODE_IS_A_NUMBER(ymax)) W_printf((char*) ".gyMax %lg\n", ymax);
    if(IODE_IS_A_NUMBER(zmin)) W_printf((char*) ".gzMin %lg\n", zmin);
    if(IODE_IS_A_NUMBER(zmax)) W_printf((char*) ".gzMax %lg\n", zmax);
    return 0;
}


/**
 *  Ends a A2M graph definition by sending the a2m command ".ge" to W_printf().
 *
 *  @return     int  0 always  
 */
int T_GraphEnd()
{
    W_printf((char*) ".ge\n");
    W_flush();

    return 0;
}


/**
 *  Generates one graph in A2M format from a Table struct and a GSample.
 *  
 *  @param [in] Table*  tbl     source Table
 *  @param [in] char*   gsmpl   GSample definition
 *  @param [in] int     mode    0 for view mode, not null for print mode 
 *                              (generates A2M RTF topic)
 *  @return     int             0 on success, -1 on error (more than 2 cols in tbl 
 *                              or one of the ref files is not in global_ref_xxx)
 */
int T_graph_tbl_1(const std::shared_ptr<Table> tbl_ptr, const std::string& gsmpl, int mode)
{
    // KT_attr = 4;
    if(tbl_ptr->nb_columns != 2) 
    {
        std::string err_msg = "Only dimension 2 tables can be graphed";
        error_manager.append_error(err_msg);
        return -1;
    }

    std::vector<COL> columns;
    int dim = initialize_columns(tbl_ptr, gsmpl, columns);
    if(dim < 0) 
        return -1;

    std::vector<COL> file_columns;
    std::shared_ptr<Sample> smpl = nullptr;
    T_prep_smpl(columns, file_columns, smpl);
    std::vector<std::string> files = extract_files_tbl(columns);
    if(files.empty())
        return -1;

    std::vector<double> x(smpl->nb_periods);
    double step = 1.0 / get_nb_periods_per_year(smpl->start_period.periodicity);
    x[0] = smpl->start_period.to_float();
    if(step < 1) 
        x[0] += step/2;         // center Q and M periodicity
    for(int i = 1; i < smpl->nb_periods; i++) 
        x[i] = x[i - 1] + step;

    std::vector<double> y(smpl->nb_periods);

    if(mode != 0)
    {
        std::string title = tbl_ptr->get_title(false);
        W_print_rtf_topic((char*) title.c_str());
    } 
    
    int w = T_GraphInit(A2M_GWIDTH, A2M_GHEIGHT,
                    (int) tbl_ptr->get_gridx(), (int) tbl_ptr->get_gridy(),
                    (double)tbl_ptr->y_min, (double)tbl_ptr->y_max,
                    (double)tbl_ptr->z_min, (double)tbl_ptr->z_max,
                    (int) tbl_ptr->get_text_alignment(), tbl_ptr->chart_box, 
                    50 * tbl_ptr->chart_shadow);

    int begin = 1;
    std::string content;
    TableLine* line = nullptr;
    TableCell* cells = nullptr; 
    for(int i = 0; i < tbl_ptr->lines.size() && w >= 0; i++) 
    {
        line = &tbl_ptr->lines[i];
        cells = line->cells.data();

        switch(line->get_type()) 
        {
            case TABLE_LINE_CELL  :
                if(cells[1].get_type() != TABLE_CELL_LEC) 
                    break;
                begin = 0;
                if(T_GraphLine(tbl_ptr, i, columns, smpl, x.data(), y.data(), file_columns))
                    w = -1;
                break;

            case TABLE_LINE_TITLE :
                content = cells[0].get_content(false);
                T_GraphTitle((char*) content.c_str());
                break;

            case TABLE_LINE_FILES :
             // for(j = 0 ; files[j] ; j++) T_add_title(f, files[j], 'L');
                break;

            default :
                break;
        }
    }
    T_GraphEnd();

    return w;
}


/**
 *  Defines the graph title by sending a2m command ".gtitle" to W_printf().
 *
 *  @return     int  0 always  
 */
int T_GraphTitle(char *txt)
{
    W_printf((char*) ".gtitle %s\n", txt);
    return 0;
}


/**
 *  Adds (in A2M) graph *time* axis (.gty or .gtz, see a2m language) 
 *  with its position, type and title.
 *  
 *  @param [in] int     axis    0 for left (y) axis, 1 for right (z) axis
 *  @param [in] int     type    type of chart ('L' or 'B'): see a2m manual for possible choices)
 *  @param [in] char*   txt     axis title
 *  @param [in] char*   fileop  operation on files ("[1%2]" for ex.)
 *  @return     int             0 always
 */
 
int T_GraphLegend(int axis, int type, char *txt, char *fileop)
{
    if(axis == 0) W_printf((char*) ".gty %c \"%s", type, txt);
    else W_printf((char*) ".gtz %c \"%s", type, txt);

    if(fileop != NULL && fileop[0] != 0) W_printf((char*) " %s", fileop);

    W_printf((char*) "\" "); /* GB 25/11/98 */
    return 0;
}


/**
 *  Adds (in A2M) the graph *time* axis corresponding to a TableLine and a specific COL.
 *  
 *  @param [in] TableLine* line  pointer to a Table line
 *  @param [in] const std::vector<COL>& file_columns  unique file operations
 *  @param [in] int    i         nb of the GSample column to use for generating the legend
 *  @return 
 */
static int T_GraphLineTitle(TableLine *line, const std::vector<COL>& file_columns, int i)
{
    std::string fileop;
    const COL* column = &file_columns[i];
    TableCell   *cell = &(line->cells[0]);
    std::string content = cell->get_content(false);

    if(file_columns.size() > 1 || column->cl_opf != COL_NOP)
        fileop = col_to_string(*column, 'f', 0, 2);
    T_GraphLegend(line->right_axis, "LSBL"[(int) line->get_graph_type()], 
                 (char*) content.c_str(), fileop.empty() ? nullptr : fileop.data());
    return 0;
}


/**
 *  Adds (in A2M) graph *xy* axis with its position, type and title.
 *  
 *  @param [in] int     axis    0 for left (y) axis, 1 for right (z) axis
 *  @param [in] int     type    type of chart ('L' or 'B'): see a2m manual for possible choices)
 *  @param [in] char*   txt     axis title
 *  @param [in] char*   fileop  operation on files ("[1%2]" for ex.)
 *  @return     int             0 always
 */
int T_GraphXYLegend(int axis, int type, char *txt, char *fileop)
{
    if(axis == 0) W_printf((char*) ".gxy %c \"%s", type, txt);
    else W_printf((char*) ".gxz %c \"%s", type, txt);

    if(fileop != NULL && fileop[0] != 0) W_printf((char*) " %s", fileop);

    W_printf((char*) "\" ");
    return 0;
}


/**
 *  Adds numerical data on a *time* graph line or bar.
 *  Example of result: "2000Y1 2.3 2.5 ..."
 *  
 *  @param [in] Sample*     smpl    sample of the data in y
 *  @param [in] double*  y       y-values
 *  @return     int                 0 always
 */
int T_GraphTimeData(const std::shared_ptr<Sample> smpl, double *y)
{
    std::string str_period = smpl->start_period.to_string();
    W_printf((char*) "%s ", (char*) str_period.c_str());

    for(int i = 0; i < smpl->nb_periods; i++) 
    {
        std::string value = format_double_value(y[i], 16, -1);
        W_printf((char*) " %s ", value.c_str());
    }
    W_printf((char*) "\n");
    return 0;
}

/**
 *  Adds numerical data on a *xy* graph line or bar.
 *  Example of result: "1.3 3000.2     1.7 2000.3     1.1 1500.0"
 *  
 *  @param [in] int         nb  number of observations in x and y
 *  @param [in] double*  x   x-values
 *  @param [in] double*  y   y-values
 *  @return     int             0 always
 */
int T_GraphXYData(int nb, double *x, double *y)
{
    int     i = 0;
    std::string str_x, str_y;

    for(i = 0; i < nb; i++) {
        str_x = format_double_value(x[i], 16, -1);
        str_y = format_double_value(y[i], 16, -1);
        W_printf((char*) " %s %s ", str_x.c_str(), str_y.c_str());
    }
    W_printf((char*) "\n");
    return 0;
}


/**
 *  Adds graph curves from a table line definition and a calculated GSample. 
 *  The number of generated curves depends on the GSample definition. 
 *  For example, if the GSample is 
 *      2000Y1:20[1;2;1%2]
 *  3 curves will be generated: [1],[2] and [1%2].
 *  
 *  @param [in]  Table*        tbl    Source table
 *  @param [in]  int         i      line number
 *  @param [in, out] std::vector<COL>& columns  compiled GSample containing calculated values
 *                                  for each operation on files and periods
 *  @param [in]  Sample*     smpl   Sample of the data
 *  @param [in]  double*  x      unused  
 *  @param [out] double*  y      data of the 
 *  @param [in] const std::vector<COL>& file_columns  unique file operations
 *  @return 
 *  
 */
int T_GraphLine(const std::shared_ptr<Table> tbl_ptr, int i, std::vector<COL>& columns,
    const std::shared_ptr<Sample> smpl, double* x, double* y, const std::vector<COL>& file_columns)
{
    clear_tbl_columns(columns);
    if(execute_tbl_columns(*tbl_ptr, tbl_ptr->lines[i], columns) < 0)
        return -1;

    TableLine* line = &tbl_ptr->lines[i];
    for(int k = 0; k < file_columns.size(); k++)
    {
        T_GraphLineTitle(line, file_columns, k);

        for(int j = 0 ; j < smpl->nb_periods ; j++) 
            y[j] = IODE_NAN;
        
        int dt = 0;
        COL* cl = nullptr;
        for(int j = 1; j < columns.size(); j += 2)
        {
            cl = &columns[j];
            if(T_find_opf(file_columns, *cl) != k)
                continue;
            dt = cl->cl_per->difference(smpl->start_period);
            y[dt] = cl->cl_res;
        }

        T_GraphTimeData(smpl, y);
    }

    return 0;
}


/**
 *  Tries to find the position in *fcls of the opf (operation on files) in cl.
 *  
 *  @param [in] const std::vector<COL>& file_columns  already found file operations
 *  @param [in] COL*    cl      opf to search
 *  @return     int             -1 of cl not yet present in fcls, pos if present    
 */
int T_find_opf(const std::vector<COL>& file_columns, const COL& column)
{
    for(int i = 0; i < file_columns.size(); i++)
    {
        const COL& file_column = file_columns[i];
        if(file_column.cl_opf == column.cl_opf &&
           file_column.cl_fnb[0] == column.cl_fnb[0] &&
           file_column.cl_fnb[1] == column.cl_fnb[1])
            return i;
    }
    return -1;
}


/**
 *  Given a std::vector<COL> struct (compiled GSample), constructs:
 *      - a new std::vector<COL> struct containing unique files and operation on files
 *      - the minimum Sample smpl containing all periods present in cls.
 *  
 *  @param [in]  const std::vector<COL>& columns       compiled GSample
 *  @param [out] std::vector<COL>& file_columns        unique file operations
 *  @param [out] Sample* smpl   minimum Sample enclosing cls periods
 *  @return 
 */
int T_prep_smpl(const std::vector<COL>& columns, std::vector<COL>& file_columns,
    std::shared_ptr<Sample>& smpl)
{
    const COL* column = &columns[0];
    Period start_period = column->cl_per[0];
    Period end_period = column->cl_per[0];
    smpl = std::make_shared<Sample>(start_period, end_period);
    
    int pos;
    for(const COL& current_column : columns)
    {
        column = &current_column;
        pos = T_find_opf(file_columns, current_column);
        if(pos < 0)
            file_columns.push_back(current_column);

        if(column->cl_per[0].difference(smpl->start_period) < 0)
            smpl->start_period = column->cl_per[0];
        if(column->cl_per[0].difference(smpl->end_period) > 0)
            smpl->end_period = column->cl_per[0];
    }
    smpl->nb_periods = 1 + smpl->end_period.difference(smpl->start_period);
    return 0;
}


// =====================================================================================================
// Generation of graphs based on a list of variables.
// -----------------------------------------------------------------------------------------------------

/**
 *  Sub function of V_graph_vars().
 *  
 *  @param [in] int     gnb         graphic number (unused)
 *  @param [in] int     type        type of chart (0, 2 or 3 for line chart, 1 for Bar chart) TODO: check this 
 *  @param [in] int     xgrid       type of x grids (0-2). 0=T, 1=N, 2=t (see a2m for more infos)
 *  @param [in] int     ygrid       type of y grids (0-2). 0=MM, 1=NN, 2=mm (see a2m for more infos)
 *  @param [in] int     axis        unused
 *  @param [in] double  ymin        IODE_NAN or min value of the y axis
 *  @param [in] double  ymax        IODE_NAN or max value of the y axis
 *  @param [in] Sample* smpl        printing sample
 *  @param [in] int     dt          shift from the sample beginning of the first observation to keep for the graph
 *  @param [in] int     nt          nb of obs to print
 *  @param [in] KDB*    kdb         KDB containing the variables to graph
 *  @param [in] const std::string&  names   Variable names separated by + or -.
 *                                          "A+B" means a graph with the 2 vars A and B
 *  @param [in] int     mode        transformation of the variables (KLG_E_LEVEL, KLG_E_DIFF, KLG_E_GRT,  KLG_E_DIFFY or KLG_E_GRTY)
 *  @return     int                 0 on success, -1 on error
 *
 */
static int V_graph_vars_1(int gnb, int type, int xgrid, int ygrid, int axis,
           double ymin, double ymax, const std::shared_ptr<Sample> smpl, int dt, int nt,
           KDBVariablesPtr kdb, const std::string& names, int mode)
{
    std::vector<std::string> vars = split_skip_empty(names, "+-");
    int ng = (int) vars.size();
    if(ng == 0)
    {
        std::string err_msg = "No variable defined";
        error_manager.append_error(err_msg);
        return -1;
    }

    std::vector<double> y(nt);

    T_GraphInit(A2M_GWIDTH, A2M_GHEIGHT, xgrid, ygrid, ymin, ymax, IODE_NAN, IODE_NAN, 0, A2M_BOXWIDTH, A2M_BACKBRUSH);
    /* GB 10/08/98 */
    std::string title = names + " (" + std::string(KLG_MODES[mode][0]) + ")";
    T_GraphTitle(title.data());

    int rc = -1;
    std::string var_name;
    for(int i = 0 ; i < ng ; i++)
    {
        var_name = vars[i];
        if(!kdb->contains(var_name))
        {
            std::string err_msg = "DataDisplayGraph : '";
            err_msg += vars[i];
            err_msg += "' undefined variable";
            error_manager.append_error(err_msg);
            rc = -1;
            goto fin;
        }

        for(int t = 0; t < nt; t++) 
            y[t] = (double ) KV_get(kdb, var_name, dt + t, mode);

        T_GraphLegend(0, "LSBL"[type], vars[i].data(), NULL);
        T_GraphTimeData(smpl, y.data());
    }

fin:
    T_GraphEnd();

    return rc;
}


/**
 *  Sub function of V_graph() but applied on any KDB of variables.
 *  
 *  @param [in] KDB*    kdb     KDB containing the variables in names
 *  @return     int             0 on success, -1 on error    
 *  
 *  See V_graph() for the other parameter definitions.
 */
 
static int V_graph_vars(int view, int type, int xgrid, int ygrid, int axis, 
    double ymin, double ymax, const std::shared_ptr<Sample> smpl, KDBVariablesPtr kdb,
    const std::vector<std::string>& names, int mode)
{
    int ng = (int) names.size();
    if(ng == 0) 
    {
        std::string err_msg = "DataDisplayGraph : empty variable list";
        error_manager.append_error(err_msg);
        return -1;
    }

    if(!smpl) 
    {
        std::string err_msg = "DataDisplayGraph : No graph sample defined";
        error_manager.append_error(err_msg);
        return -1;
    }

    std::shared_ptr<Sample> smpl_kdb = kdb->get_sample();
    if(!smpl_kdb) 
    {
        std::string err_msg = "DataDisplayGraph : Variables workspace has no sample defined";
        error_manager.append_error(err_msg);
        return -1;
    }

    int nt = smpl->nb_periods;
    int dt = smpl->start_period.difference(smpl_kdb->start_period);
    if(dt < 0) 
    {
        std::string err_msg = "DataDisplayGraph : Graph sample '" + smpl->to_string() + "' ";
        err_msg += "starts before the Variables workspace sample '" + smpl_kdb->to_string() + "'";
        error_manager.append_error(err_msg);
        return -1;
    }

    if(smpl->end_period.difference(smpl_kdb->end_period) > 0) 
    {
        std::string err_msg = "DataDisplayGraph : Graph sample '" + smpl->to_string() + "' ";
        err_msg += "ends after the Variables workspace sample '" + smpl_kdb->to_string() + "'";
        error_manager.append_error(err_msg);
        return -1;
    }

    for(int i = 0; i < ng; i++) 
    {
        if(view) W_InitDisplay();
        V_graph_vars_1(i, type, xgrid, ygrid, axis, ymin, ymax, smpl, dt, nt, kdb, names[i], mode);
        if(view) W_EndDisplay((char*) names[i].c_str(), -ng, -i, -1, -1);
    }

    W_close();
    return 0; /* JMP38 01-10-92 */
}


/**
 *  Prints or displays graph(s) from variable list(s) or combination(s) or variables.
 *  
 *  Example
 *  -------
 *      std::vector<std::string> varlist = {"ACAF", "ACAG", "ACAF+ACAG"};
 *      smpl = std::make_shared<Sample>("1990Y1", "2010Y1");
 *      rc = V_graph(0, 0, 0, 1, 1, 0, IODE_NAN, IODE_NAN, smpl, varlist);
 *  
 *  @param [in] int     view    0 for printing, 1 for displaying the graphs
 *  @param [in] int     mode    transformation of the variables (KLG_E_LEVEL, KLG_E_DIFF, KLG_E_GRT,  KLG_E_DIFFY or KLG_E_GRTY) 
 *  @param [in] int     type    type of graph (see a2m ?)
 *  @param [in] int     xgrid   type of x grids (0-2). 0=T, 1=N, 2=t (see a2m for more infos)
 *  @param [in] int     ygrid   type of y grids (0-2). 0=MM, 1=NN, 2=mm (see a2m for more infos)
 *  @param [in] int     axis    unused
 *  @param [in] double  ymin    IODE_NAN or min value of the y axis
 *  @param [in] double  ymax    IODE_NAN or max value of the y axis
 *  @param [in] Sample* smpl    printing sample
 *  @param [in] const std::vector<std::string>& names   list of VARs to print (one graph per element,
 *                                                      "A+B" for a graph with A and B)
 *  @return     int             0 on success, -1 on error
 */
int V_graph(int view, int mode, int type, int xgrid, int ygrid, int axis,
    double ymin, double ymax, const std::shared_ptr<Sample> smpl, const std::vector<std::string>& names)
{
    int rc = V_graph_vars(view, type, xgrid, ygrid, axis, ymin, ymax, smpl, global_ws_var, names, mode); // JMP 8/8//2022
    return rc;
}



// =============================================================================================================================
// API CHART: used in b_api.c but for what purpose ???
// TODO: answer this question...
// -----------------------------------------------------------------------------------------------------------------------------

// Struct declarations
struct APICHRT
{
    std::vector<std::string>         title;     // title of each line (ANSI code page)
    std::vector<char>                type;      // type of each line ('T' = title, 'L', 'S', 'B' = graph type)
    std::vector<int>                 axis;      // axis of each line
    std::vector<std::vector<double>> data;      // values of each line
    int      i = 0;                             // current line
    int      nb = 0;                            // number of periods

    // makes sure that the current line i exists in the 4 vectors
    void add_line_if_needed()
    {
        if((int) title.size() <= i)
        {
            title.resize(i + 1);
            type.resize(i + 1, 0);
            axis.resize(i + 1, 0);
            data.resize(i + 1);
        }
    }
};

// Global variables
static std::vector<std::unique_ptr<APICHRT>> API_CHARTS;

// Functions declarations
int APIGraphLine(int hdl, Table *tbl, int i, std::vector<COL>& columns,
        const std::shared_ptr<Sample> smpl, double *x, double *y, const std::vector<COL>& file_columns);
int APIGraphTimeData(int hdl, const std::shared_ptr<Sample> smpl, double *y);
int APIGraphTitle(int hdl, char *txt, double *x, int nb);
int APIGraphLegendTitle(int hdl, int axis, int type, char *txt, char *fileop);
int APIGraphLineTitle(int hdl, TableLine *line, const std::vector<COL>& file_columns, int i);
int APIChartAlloc(int nl);
int APIChartFree(int hdl);
int APIChartNl(int hdl);
int APIChartNc(int hdl);
int APIChartType(int hdl, int i);
int APIChartAxis(int hdl, int i);
char *APIChartTitle(int hdl, int i);
double *APIChartData(int hdl, int i);
int APIPrepareChart(Table *tbl, char *gsmpl);


/**
 *  Returns the chart hdl or nullptr if hdl is not an allocated chart.
 */
static APICHRT* APIChartGet(int hdl)
{
    if(hdl < 0 || hdl >= (int) API_CHARTS.size())
        return nullptr;
    return API_CHARTS[hdl].get();
}


int APIGraphLine(int hdl, Table *tbl, int i, std::vector<COL>& columns,
    const std::shared_ptr<Sample> smpl, double *x, double *y, const std::vector<COL>& file_columns)
{
    clear_tbl_columns(columns);
    if(execute_tbl_columns(*tbl, tbl->lines[i], columns) < 0)
        return -1;

    APICHRT* Chrt = API_CHARTS[hdl].get();
    TableLine* line = &tbl->lines[i];
    for(int k = 0; k < file_columns.size(); k++)
    {
        APIGraphLineTitle(hdl, line, file_columns, k);
        for(int j = 0 ; j < smpl->nb_periods ; j++)
             y[j] = IODE_NAN;

        int dt = 0;
        COL* cl = nullptr;
        for(int j = 1; j < columns.size(); j += 2)
        {
            cl = &columns[j];
            if(T_find_opf(file_columns, *cl) != k)
                continue;
            dt = cl->cl_per->difference(smpl->start_period);
            y[dt] = cl->cl_res;
        }

        APIGraphTimeData(hdl, smpl, y);
        Chrt->i++;
    }

    return 0;
}


/**
 *
 *  @param [in] int         hdl
 *  @param [in] Sample*     smpl
 *  @param [in] double*  y
 *  @return
 */
int APIGraphTimeData(int hdl, const std::shared_ptr<Sample> smpl, double *y)
{
    int nb = smpl->nb_periods;
    APICHRT* Chrt = API_CHARTS[hdl].get();
    Chrt->add_line_if_needed();
    Chrt->data[Chrt->i].assign(y, y + nb);
    return 0;
}


/**
 *
 *  @param [in] int         hdl
 *  @param [in] char*       txt
 *  @param [in] double*  x
 *  @param [in] int         nb
 *  @return
 */
int APIGraphTitle(int hdl, char *txt, double *x, int nb)
{
    APICHRT    *Chrt = API_CHARTS[hdl].get();
    Chrt->add_line_if_needed();
    Chrt->type[Chrt->i] = 'T';
    std::string& title = Chrt->title[Chrt->i];
    title = txt;
    SCR_OemToAnsi((unsigned char*) title.data(), (unsigned char*) title.data());
    Chrt->data[Chrt->i].assign(x, x + nb);
    Chrt->i++;
    return 0;
}


/**
 *
 *
 *  @param [in] int     hdl
 *  @param [in] int     axis
 *  @param [in] int     type
 *  @param [in] char*   txt
 *  @param [in] char*   fileop
 *  @return
 */
int APIGraphLegendTitle(int hdl, int axis, int type, char *txt, char *fileop)
{
    APICHRT    *Chrt = API_CHARTS[hdl].get();
    Chrt->add_line_if_needed();
    Chrt->type[Chrt->i] = type;
    Chrt->axis[Chrt->i] = axis;
    std::string& title = Chrt->title[Chrt->i];
    title = txt;
    if(fileop != NULL && fileop[0] != 0)
        title += fileop;
    SCR_OemToAnsi((unsigned char*) title.data(), (unsigned char*) title.data());
    return 0;
}


/**
 *
 *
 *  @param [in] int     hdl
 *  @param [in] TableLine*  line
 *  @param [in] const std::vector<COL>& file_columns
 *  @param [in] int     i
 *  @return
 *
 */
int APIGraphLineTitle(int hdl, TableLine *line, const std::vector<COL>& file_columns, int i)
{
    std::string fileop;
    const COL* column = &file_columns[i];
    TableCell   *cell = &(line->cells[0]);
    std::string content = cell->get_content();

    if(file_columns.size() > 1 || column->cl_opf != COL_NOP)
        fileop = col_to_string(*column, 'f', 0, 2);
    APIGraphLegendTitle(hdl, line->right_axis, "LSBL"[(int) line->get_graph_type()],
                       (char*) content.c_str(), fileop.empty() ? nullptr : fileop.data());
    return 0;
}


/**
 *  Allocates a new chart.
 *
 *  @param [in] int nl  expected number of lines (the chart grows if more lines are added)
 *  @return     int     handle of the new chart
 */
int APIChartAlloc(int nl)
{
    int     i;
    for(i = 0; i < (int) API_CHARTS.size(); i++)
        if(!API_CHARTS[i]) break;
    if(i == (int) API_CHARTS.size())
        API_CHARTS.resize(API_CHARTS.size() + 10);

    API_CHARTS[i] = std::make_unique<APICHRT>();
    if(nl > 0)
    {
        API_CHARTS[i]->title.reserve(nl);
        API_CHARTS[i]->type.reserve(nl);
        API_CHARTS[i]->axis.reserve(nl);
        API_CHARTS[i]->data.reserve(nl);
    }
    return(i);
}


int APIChartFree(int hdl)
{
    if(!APIChartGet(hdl)) return -1;
    API_CHARTS[hdl].reset();
    return 0;
}


int APIChartNl(int hdl)
{
    APICHRT    *Chrt = APIChartGet(hdl);
    if(!Chrt) return 0;
    return(Chrt->i);
}


int APIChartNc(int hdl)
{
    APICHRT    *Chrt = APIChartGet(hdl);
    if(!Chrt) return 0;
    return(Chrt->nb);
}


int APIChartType(int hdl, int i)
{
    APICHRT    *Chrt = APIChartGet(hdl);
    if(!Chrt || i < 0 || i >= (int) Chrt->type.size()) return 0;
    return(Chrt->type[i]);
}


int APIChartAxis(int hdl, int i)
{
    APICHRT    *Chrt = APIChartGet(hdl);
    if(!Chrt || i < 0 || i >= (int) Chrt->axis.size()) return 0;
    return(Chrt->axis[i]);
}


/**
 *  @return char*   title of the line i of the chart hdl (owned by the chart: valid until
 *                  APIChartFree(hdl)) or NULL
 */
char *APIChartTitle(int hdl, int i)
{
    APICHRT    *Chrt = APIChartGet(hdl);
    if(!Chrt || i < 0 || i >= (int) Chrt->title.size()) return 0;
    return(Chrt->title[i].data());
}


/**
 *  @return double*   values of the line i of the chart hdl (owned by the chart: valid until
 *                    APIChartFree(hdl)) or NULL
 */
double  *APIChartData(int hdl, int i)
{
    APICHRT    *Chrt = APIChartGet(hdl);
    if(!Chrt || i < 0 || i >= (int) Chrt->data.size() || Chrt->data[i].empty()) return 0;
    return(Chrt->data[i].data());
}


int APIPrepareChart(Table *tbl, char *gsmpl)
{
    if(tbl->nb_columns != 2)
    {
        std::string err_msg = "Only dimension 2 tables can be graphed";
        error_manager.append_error(err_msg);
        return -1;
    }

    std::vector<COL> columns;
    std::shared_ptr<Table> tbl_ptr(tbl, [](Table*) {});
    int dim = initialize_columns(tbl_ptr, gsmpl, columns);
    if(dim < 0)
        return -1;

    std::vector<COL> file_columns;
    std::shared_ptr<Sample> smpl = nullptr;
    T_prep_smpl(columns, file_columns, smpl);
    std::vector<std::string> files = extract_files_tbl(columns);
    if(files.empty())
        return -1;

    std::vector<double> x(smpl->nb_periods);
    double step = 1.0 / get_nb_periods_per_year(smpl->start_period.periodicity);
    x[0] = smpl->start_period.to_float();
    for(int i = 1; i < smpl->nb_periods; i++)
        x[i] = x[i - 1] + step;
    std::vector<double> y(smpl->nb_periods);
    int hdl = APIChartAlloc((int) tbl->lines.size());
    int w = 1;

    int begin = 1;
    std::string content;
    TableLine* line = nullptr;
    for(int i = 0; i < tbl->lines.size() && w > 0; i++)
    {
        line = &tbl->lines[i];
        switch(line->get_type())
        {
            case TABLE_LINE_CELL  :
                if(line->cells[1].get_type() != TABLE_CELL_LEC)
                    break;
                if(APIGraphLine(hdl, tbl, i, columns, smpl, x.data(), y.data(), file_columns))
                    w = -1;
                break;

            case TABLE_LINE_TITLE :
                content = line->cells[0].get_content(false);
                APIGraphTitle(hdl, (char*) content.c_str(), x.data(), smpl->nb_periods);
                break;

            case TABLE_LINE_FILES :
            default :
                break;
        }
    }

    API_CHARTS[hdl]->nb = smpl->nb_periods;
    return hdl;
}

