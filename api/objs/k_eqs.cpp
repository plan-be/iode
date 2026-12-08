/**
 * @header4iode
 *
 *  Functions to manipulate equation expressions and objects.
 *  
 *  List of functions 
 *  -----------------
 *      void E_free(Equation* eq)                                                     Frees an EQ struct and all its elements
 *      int E_split_eq(char* lec, char** lhs, char** rhs)                       Extracts the left and right sides of a lec equation
 *      int E_dynadj(int method, char* lec, char* c1, char* c2, char** adjlec)  Transforms a LEC equation to add dynamic adjustment
 *      E_DynamicAdjustment(int method, char** eqs, char*c1, char*c2)           Transforms a LEC equation "in place" to add a dynamic adjustment
 *
 */
#include "equations.h"
#include "api/report/undoc/undoc.h"


/**
 *  Recompiles a KDB of equations. Tests and other informations saved in the equation object are left unchanged.
 *  
 *  Useful to reflect new values of lists when equations formulas contain macros ($LISTNAME). 
 *  
 *  @param [in, out] KDB*   dbe     KDB of equations to recompile
 *  @return          int            0 on success, -1 of dbe is null or empty
 */
int KE_compile(KDBEquations& dbe)
{
    if(dbe.size() == 0) 
    {
        error_manager.append_error("Empty set of equations");
        return -1;
    }

    // recompile all CLEC of the equations in the KDB
    for(const auto& [name, eq] : dbe.k_objs)
        eq->set_lec(eq->lec);
    
    return 0;
}


/**
 *  Extracts the left and right sides of a lec equation. 
 *  
 *  @param [in]     char*  lec  text of a LEC equation 
 *  @param [out]    char** lhs  allocated left member
 *  @param [out]    char** rhs  allocated right member
 *  @return         int         0 if ok, 
 *                              -1 if  ":=" is not found in lec  
 *  
 */
int E_split_eq(char* lec, char** lhs, char** rhs)
{
    int     pos = -1;

    *lhs = NULL;
    *rhs = NULL;

    if(lec == NULL) goto done;
    pos = split_eq(lec);
    if(pos < 0) goto done;

    lec[pos] = 0;
    *lhs = (char*) SCR_stracpy((unsigned char*) lec);
    *rhs = (char*) SCR_stracpy(((unsigned char*) lec) + pos + 2);

done :
    return(pos);
}


/**
 *  Transforms a LEC equation to add a dynamic adjustment.
 *  
 *  For the equation LHS := RHS:
 *  
 *      - method 0: *adjlec = "d(LHS) := c1 * (RHS - (LHS)[-1])"
 *      - method 1: *adjlec = "d(LHS) := c1 * d(RHS) + c2 * (RHS -LHS)[-1]"
 *    
 *  @param [in]  int    method    type of dyn adjust (0 or 1, see above)
 *  @param [in]  char*  lec       LEC equation
 *  @param [in]  char*  c1        name of the first coefficient
 *  @param [in]  char*  c2        name of the 2d coefficient
 *  @param [out] char** adjlec    pointer to the resulting LEC equation
 *  @return      int              0 if ok, -1 if no ":=" in lec
 *  
 */

int E_dynadj(int method, char* lec, char* c1, char* c2, char** adjlec)
{
    int     lg, rc = -1;
    char    *lhs = NULL, *rhs = NULL;

    *adjlec = NULL;
    if(E_split_eq(lec, &lhs, &rhs) < 0) goto done;
    SCR_strip((unsigned char*) lhs);
    SCR_strip((unsigned char*) rhs);

    if(method == 0) {
        if(c1 == NULL || c1[0] == 0) goto done;

        lg = 2 * (int) strlen(lhs) + (int) strlen(rhs) + 100;
        *adjlec = SCR_malloc(lg);
        sprintf(*adjlec,
                "d(%s) := %s * (%s -(%s)[-1])",
                lhs, c1, rhs, lhs);
    }
    else {
        if(c1 == NULL || c1[0] == 0
                || c2 == NULL || c2[0] == 0) goto done;

        lg = 2 * (int)strlen(lhs) + 2 * (int)strlen(rhs) + 100;
        *adjlec = SCR_malloc(lg);
        sprintf(*adjlec,
                "d(%s) := %s * d(%s) + %s * (%s -%s)[-1]",
                lhs, c1, rhs, c2, rhs, lhs);
    }

    rc = 0;

done :
    SCR_free(lhs);
    SCR_free(rhs);
    return rc;
}


/**
 *  Transforms a LEC equation "in place" to add a dynamic adjustment. See E_dynadj for details.
 *  
 *    
 *  @param [in]      int    method    type of dyn adjust (0 or 1, see above)
 *  @param [in, out] char** lec       LEC equation before and after transform
 *  @param [in]      char*  c1        name of the first coefficient
 *  @param [in]      char*  c2        name of the 2d coefficient
 *  @return          int              0 if ok, -1 if no ":=" in lec
 *  
 */

int E_DynamicAdjustment(int method, char** eqs, char*c1, char*c2)
{
    char    *ae;

    SCR_strip((unsigned char*) *eqs);
    SCR_strip((unsigned char*) c1);
    SCR_strip((unsigned char*) c2);

    E_dynadj(method, *eqs, c1, c2, &ae);

    SCR_strfacpy((unsigned char**) eqs, (unsigned char*) ae);
    SCR_free(ae);

    return 0;
}

/**
 *  Print an equation and optionally its statistical tests.
 *  
 *  if B_EQS_INFOS == 0, print only the equation
 *  if B_EQS_INFOS == 1, print the equation and its (optional) comment
 *  if B_EQS_INFOS == 2, print the equation, its (optional) comment and the estimation 
 *                       tests (if the equation was estimated)
 */
bool Equation::print_definition() const
{
    std::string warn_msg = "Cannot print definition of equation '" + endo + "'";

    if(B_EQS_INFOS > 1) 
        B_PrintRtfTopic((char*) endo.c_str());
    W_printf((char*) ".par1 enum_1\n");

    // W_Print(...) functions expect OEM encoding
    std::string lec_oem = this->get_lec_oem();
    bool success = clec->print_definition(endo, lec_oem, B_EQS_LEC);
    if(B_EQS_INFOS < 1) 
        return true;
    
    if(!success)
    {
        warn_msg += ": failed to print its LEC expression";
        kwarning(warn_msg.c_str());
        return false;
    }
    
    // W_Print(...) functions expect OEM encoding
    char buf[256];
    std::string comment_oem = this->get_comment_oem();
    if(B_isdef((char*) comment_oem.c_str())) 
    {
        sprintf(buf, ".par1 par_1\n%ci ", A2M_ESCCH);
        dump_string(buf, (char*) comment_oem.c_str());
    }    

    if(B_EQS_INFOS < 2) 
        return true;
    
    success = true;

    if(method >= 0 && method < 4 && sample.nb_periods != 0 && tests[3]) 
    {
        std::string from = sample.start_period.to_string();
        std::string to = sample.end_period.to_string();
        W_printf((char*) ".par enum_2\nEstimation : %ci%c%cI on %s-%s\n\n", A2M_ESCCH, "LZIG"[method], A2M_ESCCH, 
                 (char*) from.c_str(), (char*) to.c_str());
        if(B_isdef((char*) block.c_str()))   
            dump_string((char*) "Block : ", (char*) block.c_str());
        std::string instruments_oem = this->get_instruments_oem();
        if(B_isdef((char*) instruments_oem.c_str()))
            dump_string((char*) "Instruments : ", (char*) instruments_oem.c_str());
        
        W_printf((char*) "\nTests :\n");
        W_printf((char*) ".par enum_3\n");
        W_printf((char*) "St dev of residuals         : %f\n\n", tests[EQ_STDEV]);
        W_printf((char*) "Mean of YOBS                : %f\n\n", tests[EQ_MEANY]);
        W_printf((char*) "Sum of Squares of Residuals : %f\n\n", tests[EQ_SSRES]);
        W_printf((char*) "Standard error (%%)          : %f (%ci%f%cI)\n\n", tests[EQ_STDERR], A2M_ESCCH, tests[EQ_STDERRP], A2M_ESCCH);
        W_printf((char*) "F-stat                      : %f\n\n", tests[EQ_FSTAT]);
        W_printf((char*) "R2 (R2 adjusted)            : %f (%ci%f%cI)\n\n", tests[EQ_R2], A2M_ESCCH, tests[EQ_R2ADJ], A2M_ESCCH);
        W_printf((char*) "Durbin-Watson               : %f\n\n", tests[EQ_DW]);
        W_printf((char*) "Log Likelihood              : %f\n\n", tests[EQ_LOGLIK]);
        W_printf((char*) ".par1 enum_2\nCoefficient values %ci(relax, stderr, t-stat)%cI :\n\n", A2M_ESCCH, A2M_ESCCH);
        
        CLEC* copy_clec = new CLEC(*clec);
        for(const auto& sname : copy_clec->v_coeff_names)
        {
                if(!global_ws_scl->contains(sname))
                {
                    W_printfReplEsc((char*) ".par1 enum_%d\n~b%s~B : ", 3, (char*) sname.c_str());
                    W_printf((char*) "?\n");
                }
                else
                {
                    W_printfReplEsc((char*) ".par1 enum_%d\n~b%s~B : ", 3, (char*) sname.c_str());
                    
                    std::shared_ptr<Scalar> scl = global_ws_scl->get_obj_ptr(sname);
                    if(!scl) 
                    {
                        W_printf((char*) "?\n");
                        success = false;
                    }
                    success = scl->print_definition();
                }
        }
        delete copy_clec;
    }

    W_printf((char*) "\n");

    if(!success)
        kwarning(warn_msg.c_str());
    
    return success;
}

bool Equation::to_binary(char** pack) const
{
    if(this->lec.empty()) 
        return false;

    std::string _lec_ = this->lec;
    std::string _comment_ = this->comment;
    std::string _instruments_ = this->instruments;
    
    std::shared_ptr<CLEC> clec = std::make_shared<CLEC>(_lec_, this->endo);
    if(!clec)  
        return false;

    *pack = (char*) P_create();

    char* c_lec = (char*) _lec_.c_str();
    *pack = (char*) P_add(*pack, c_lec, (int) this->lec.size() + 1);
    // for backward compatibility with old binary files
    clec->to_binary(pack);
    *pack = (char*) P_add(*pack, (char*) &(this->solved), 1);
    *pack = (char*) P_add(*pack, (char*) &(this->method), 1);
    *pack = (char*) P_add(*pack, (char*) &(this->sample), sizeof(Sample));

    if(_comment_.empty()) 
        *pack = (char*) P_add(*pack, NULL, 1);
    else 
        *pack = (char*) P_add(*pack, (char*) _comment_.c_str(), (int) _comment_.size() + 1);          /* cmt */

    if(this->block.empty()) 
        *pack = (char*) P_add(*pack, NULL, 1);
    else 
        *pack = (char*) P_add(*pack, (char*) this->block.c_str(), (int) this->block.size() + 1);              /* blk */

    if(_instruments_.empty()) 
        *pack = (char*) P_add(*pack, NULL, 1);
    else 
        *pack = (char*) P_add(*pack, (char*) _instruments_.c_str(), (int) _instruments_.size() + 1);  /* instr */

    *pack = (char*) P_add(*pack, (char*)&(this->date), sizeof(long));                     /* date */
    *pack = (char*) P_add(*pack, (char*)&(this->tests), EQS_NBTESTS * sizeof(float));     /* tests*/ /* FLOAT 12-04-98 */

    return true;
}

std::shared_ptr<Equation> binary_to_eqs(char* pack, const std::string& name)
{
    std::string endo(name);

    std::string lec = P_get_string(pack, 0);

    char char_method = *(char*)(P_get_ptr(pack, 3));
    int i_method = (int) char_method;
    IodeEquationMethod method = EQ_LSQ;
    if(i_method >= 0 && i_method < IODE_NB_EQ_METHODS)
        method = (IodeEquationMethod) i_method;

    std::string comment = P_get_string(pack, 5);
    std::string block = P_get_string(pack, 6);
    std::string instruments = P_get_string(pack, 7);

    // The sample is stored as the raw bytes of a Sample struct (see Equation::to_binary()).
    // Sample is not trivially copyable (user-defined copy constructor): its bytes must not be
    // copied into a Sample object. Its two Period members are read instead.
    static_assert(std::is_trivially_copyable_v<Period>, "Period must be trivially copyable");
    static_assert(std::is_standard_layout_v<Sample>, "Sample must be a standard-layout type");
    Period from_period;
    Period to_period;
    char* c_smpl = (char*) P_get_ptr(pack, 4);
    if(c_smpl != NULL && P_get_len(pack, 4) >= (OSIZE) sizeof(Sample))
    {
        memcpy(&from_period, c_smpl + offsetof(Sample, start_period), sizeof(Period));
        memcpy(&to_period, c_smpl + offsetof(Sample, end_period), sizeof(Period));
        // no sample (stored as 0 bytes): keep the default (empty) periods
        if(from_period.year == 0)
        {
            from_period = Period();
            to_period = Period();
        }
    }

    // compiled form of the equation saved in the file: read instead of recompiling lec
    // (null if it cannot be used, e.g. files written by IODE 7.0.6 to 7.0.10: lec is then compiled)
    std::shared_ptr<CLEC> clec = read_saved_clec((char*) P_get_ptr(pack, 1),
                                                 (long) P_get_len(pack, 1), lec);

    std::shared_ptr<Equation> eq_ptr = std::make_shared<Equation>(endo, lec, clec,
        method, from_period.to_string(), to_period.to_string(), comment, instruments, block);
    eq_ptr->solved = *((char*) (P_get_ptr(pack, 2)));
    eq_ptr->date = *((long*) (P_get_ptr(pack, 8)));    
    memcpy(eq_ptr->tests.data(), P_get_ptr(pack, 9), EQS_NBTESTS * sizeof(float));

    return eq_ptr;
}


std::string KDBEquations::get_lec(const std::string& name) const
{
    if(!this->contains(name))
    {
        std::string error_msg = "Cannot get LEC of equation '" + name + "': ";
        error_msg += "equation not found";
        throw std::runtime_error(error_msg);
    }
    std::shared_ptr<Equation> c_eq = this->get_obj_ptr(name);
    std::string lec = c_eq->lec;
    return lec; 
}

bool KDBEquations::add(const std::string& name, const std::string& lec)
{
    IodeEquationMethod method = EQ_GLS;
    std::string from = "";
    std::string to = "";
    std::string comment = "";
    std::string instruments = "";
    std::string block = ""; 
    bool date = true;
    
    Equation eq(name, lec, method, from, to, comment, instruments, block, date);
    bool success = KDBTemplate::add(name, eq);
    return success;
}

void KDBEquations::update(const std::string& name, const std::string& lec)
{
    IodeEquationMethod method = EQ_GLS;
    std::string from = "";
    std::string to = "";
    std::string comment = "";
    std::string instruments = "";
    std::string block = ""; 
    bool date = true;

    Equation eq(name, lec, method, from, to, comment, instruments, block, date);
    KDBTemplate::update(name, eq);
}

bool KDBEquations::binary_to_obj(const std::string& name, char* pack)
{
    std::shared_ptr<Equation> eq_ptr = binary_to_eqs(pack, name);
    if(!eq_ptr) 
        return false;
    this->add_obj_ptr(name, eq_ptr);
    return true;
}

/**
 * Serializes an equation object.
 *
 * @param [out] pack    (char **)   placeholder for the pointer to the serialized object
 * @param [in]  name    string      equation name
 * @return                          true if the serialization succeeded, false otherwise
 *                                  -> false if the equation does not contain a LEC formula 
 *                                  -> false if the LEC formula cannot be compiled
 */
bool KDBEquations::obj_to_binary(char** pack, const std::string& name)
{
    std::shared_ptr<Equation> eq = this->get_obj_ptr(name);
    bool success = eq->to_binary(pack);
    return success;
}

bool KDBEquations::grep_obj(const std::string& name, const std::string& pattern, 
    const bool ecase, const bool forms, const bool texts, const char all) const
{
    bool found = false;
    std::shared_ptr<Equation> eq = this->get_obj_ptr(name);
    if(forms) 
        found = wrap_grep_gnl(pattern, eq->lec, ecase, all);
    if(!found && texts)
        found = wrap_grep_gnl(pattern, eq->get_comment(), ecase, all);
    return found;
}

char* KDBEquations::dde_create_obj_by_name(const std::string& name, int* nc, int* nl)
{
    std::string lec = this->get_obj_ptr(name)->lec;
    char* obj = new char[lec.size() + 1];
    strncpy(obj, lec.c_str(), lec.size() + 1);
    return obj;
}

bool KDBEquations::print_obj_def(const std::string& name)
{
    std::shared_ptr<Equation> eq = this->get_obj_ptr(name);
    if(!eq) 
        return false;
    
    bool success = eq->print_definition();
    return success;
}

void KDBEquations::update_reference_db()
{
    global_ref_eqs[0] = this->shared_from_this();
}

bool KDBEquations::scan(const std::string& list_var, const std::string& list_scal)
{
    if(this->size() == 0) 
        return true;

    KDBVariablesPtr exo_ptr = KDBVariables::Create(false);
    KDBScalarsPtr scal_ptr = KDBScalars::Create(false);

    for(const auto& [_, eq_ptr] : this->k_objs)
    {
        std::shared_ptr<CLEC> clec = eq_ptr->clec;
        clec_scan(*this, clec, exo_ptr, scal_ptr);
    }

    std::vector<std::string> lst;
    try
    {
        lst = scal_ptr->grep("*", true, true, false, false, '*');
        global_ws_lst->set_list(list_scal, lst, 200);

        lst = exo_ptr->grep("*", true, true, false, false, '*');
        global_ws_lst->set_list(list_var, lst, 200);
    }
    catch(const std::exception& e)
    {
        kwarning(e.what());
        return false;
    }

    return true;
}
