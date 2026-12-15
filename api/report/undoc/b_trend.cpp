/**
 *  @header4iode
 * 
 *  
 *  Implementation of the **Hodrick-Prescott** method for trend series construction. 
 *  The principle is the same as for deseasonalisation: the series read from a file are imported 
 *  and transformed simultaneously.
 *  
 *  For $WsTrend, the series are log-transformed before the calculation and re-transformed into exp after the calculation. 
 *  They must therefore be strictly positive.
 *  
 *  In $WsTrendStd, the series are not transformed before the calculation. The positivity constraint does therefore not apply.
 *  
 *  List of functions 
 *  -----------------
 *   int B_WsTrend(char* arg)     | $WsTrend VarFilename Lambda series1 series2 ...
 *   int B_WsTrendStd(char* arg)  | $WsTrendStd VarFilename Lambda series1 series2 ...
 *     
 */
#include <string.h>

#include "api/pch.h"
#include "api/b_args.h"
#include "api/b_errors.h"
#include "api/objs/objs.h"
#include "api/objs/variables.h"

#include "api/report/undoc/undoc.h"


static int HP_smpl(const std::shared_ptr<Sample> f_smpl, const std::shared_ptr<Sample> ws_smpl, 
    std::shared_ptr<Sample>& t_smpl, int& shift)
{
    int nbper = get_nb_periods_per_year(ws_smpl->start_period.periodicity);
    if(nbper <= 0) 
    {
        error_manager.append_error("Set periodicity first");
        t_smpl.reset();
        return -1;
    }

    try
    {
        t_smpl = std::make_shared<Sample>(f_smpl->intersection(*ws_smpl));
        shift = t_smpl->start_period.difference(f_smpl->start_period);
    }
    catch(const std::exception& e)
    {
        error_manager.append_error(e.what());
        t_smpl.reset();
        return -1;
    }

    return nbper;
}


static int B_WsTrendAll(const std::string& arg, int std)
{
    int     res, rc = 0, shift = 0, beg, dim = 0, nb;
    double  *t_vec = NULL, *f_vec = NULL;
    std::vector<double> v_t_vec, v_f_vec;      // memory of t_vec, f_vec
    int     file_type;
    std::shared_ptr<Sample> t_smpl = nullptr;
    KDBVariablesPtr to = nullptr;
    KDBVariablesPtr from = KDBVariables::Create(false);
    std::shared_ptr<Variable> var_ptr;

    std::string args(arg);
    std::string file = get_next_arg(args, 80);

    std::vector<std::string> v_data = expand_args(args, 0);
    double lambda = atof(v_data[0].c_str());
    if(v_data.empty()) 
        goto done;
    
    file_type = get_file_type_from_file(file, VARIABLES);
    if(file_type < 0) 
        from->load_asc(file);
    else
        from->load_binary(file, v_data);
    if(!from) 
    {
        rc = -1;
        goto done;
    }

    res = HP_smpl(from->get_sample(), global_ws_var->get_sample(), t_smpl, shift);
    if(res < 0) 
        goto done;

    if(!t_smpl) 
    {
        rc = -1;
        goto done;
    }

    to = KDBVariables::Create(false);
    nb = t_smpl->nb_periods;
    to->set_sample(*t_smpl);
    v_t_vec.resize(nb);
    v_f_vec.resize(nb);
    t_vec = v_t_vec.data();
    f_vec = v_f_vec.data();

    for(const auto& [from_name, from_var_ptr] : from->k_objs) 
    {
        memcpy(f_vec, from_var_ptr->data() + shift, nb * sizeof(double));
        HP_test(f_vec, t_vec, nb, &beg, &dim);
        HP_calc(f_vec + beg, t_vec + beg, dim, lambda, std);
        Variable var(t_vec, t_vec + nb);
        to->set(from_name, var);
    }

    KV_merge(global_ws_var, to, 1);

done:
    if(to)
    {
        to->clear();
        to.reset();
    }

    from->clear();
    from.reset();

    if(rc < 0) 
        return -1;
    else 
        return 0;
}



// $WsTrend VarFilename Lambda series1 series2 ...
int B_WsTrend(const std::string& arg, int unused)
{
    return(B_WsTrendAll(arg, 0));
}


// $WsTrendStd VarFilename Lambda series1 series2 ...
// Unlike the $WsTrend function, the series are not transformed before the calculation. 
// The positivity constraint does not apply.
int B_WsTrendStd(const std::string& arg, int unused)
{
    return(B_WsTrendAll(arg, 1));
}












