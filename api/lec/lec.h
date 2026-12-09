#pragma once

#include "api/pch.h"
#include "api/lec/l_common.h"
#include "api/lec/l_value.h"
#include "api/lec/l_exec_fns.h"
#include "api/lec/l_exec_ops.h"
#include "api/lec/l_exec_tfn.h"
#include "api/lec/l_exec_val.h"
#include "api/lec/l_exec_mtfn.h"
#include "api/lec/l_err.h"
#include "api/lec/l_token.h"


/*----------------- GLOBALS ----------------------*/

enum EQ_HAND_SIDE
{
    EQ_LHS = 0,
    EQ_RHS = 1
};

using ATOMIC_LEC = std::variant<LEC_CONST_REAL, LEC_CONST_LONG, LEC_COEF, LEC_VAR,
    LEC_PERIOD, LEC_OTHER, LEC_OP, LEC_FN, LEC_TFN, LEC_VAL_FN, LEC_MTFN>;

// The atomic LEC elements must not have a vtable pointer: it would add 8 bytes to each
// element of each compiled LEC expression (see issue #1381 and LEC_ABSTRACT in l_common.h)
template<typename... T>
constexpr bool no_polymorphic_alternative(std::variant<T...>*) { return (!std::is_polymorphic_v<T> && ...); }
static_assert(no_polymorphic_alternative(static_cast<ATOMIC_LEC*>(nullptr)),
    "the alternatives of ATOMIC_LEC must not have virtual methods");

inline int newton_debug = 0;

/*---------------- STRUCTS ------------------------*/

struct CLEC: public AbstractCLEC
{
    // duplicate endogenous variable in the LEC expression
    bool duplicated_endo = false;

#if DEBUG
    // original LEC expression as a string (for debugging purposes only).
    // NOTE: not stored in release builds to save memory (see issue #1381): the LEC text of
    //       an equation or an identity is stored in Equation::lec / Identity::lec
    std::string lec;
#endif

    // parser for the LEC expression
    LecParser parser;

    // 'executable' LEC expression as a vector of atomic expressions 
    // (for execution purposes)
    std::vector<ATOMIC_LEC> v_expression;

    std::shared_ptr<Sample> smpl_ptr;

    // Names in order of appearance within each type. Variable order is used
    // when editing a computed table cell (only the first variable is updated).
    std::vector<std::string> v_coeff_names;
    std::vector<std::string> v_var_names;
    // Names of the scalars and variables in order of first appearance (same table as in the
    // binary format of IODE 6.68). The name of a coefficient (LEC_COEF) or of a variable (LEC_VAR)
    // of v_expression is v_names[pos_in_clec_names]: the names are not stored in the elements 
    // (see issue #1381)
    std::vector<std::string> v_names;

private:
    /**
     * Adds a series or scalar name to its corresponding vector v_coeff_names or v_var_names
     * and to v_names (if not already present).
     *
     * @param [in]     name     std::string   VAR or Scalar name
     * @param [in]     is_coef  bool          true if name is a scalar name, false if it is a variable name
     * @return                  short         position of name in v_names (attribute pos_in_clec_names of
     *                                        the LEC_COEF or LEC_VAR element)
     */
    short add_coef_or_var_name(const std::string& name, const bool is_coef);

    /**
     * First step of linking CLEC to KDBs: each variable and scalar name is searched in the KDB's
     * and their positions are saved in this CLEC->objs.
     *
     * If a name is not found, an error message is added to the stack via IodeErrorManager::append_error 
     * and L_errno is set to L_NOT_FOUND_ERR.
     *
     * @param [in]      dbv     KDB*    KDB of variables
     * @param [in]      dbs     KDB*    KDB of scalars
     * @return                  int     0 on success,  L_NOT_FOUND_ERR on error
    */
    int link_names(KDBVariablesPtr dbv, KDBScalarsPtr dbs);

    /**
     * Second step of linking CLEC. Each time displacement in this CLEC struct is aligned to the dbv's Sample.
     * For example, the position of A[1970Y1] in the vector A depends on the sample of dbv.
     *
     * @param [in]      dbv     KDB*    KDB of variables
     */
    void link_sample(KDBVariablesPtr dbv, const int start, const int length);

    /**
     * Calculates the number of bytes required to save a sequence of atomic LEC items 
     * into a CLEC struct by adding the size reclaimed by each atomic LEC items.
     *
     * @param [in] expr     vector<AL>  pointer to a vector of atomic LEC items
     * @param [in] from     int         first atomic LEC item to take into account
     * @param [in] to       int         last atomic LEC item to take into account + 1
     * @return              short       size in bytes to save in the binary files
    */
    short calculate_binary_length(const std::vector<ATOMIC_LEC>& expr, const int from, const int to);

    /**
     * Tries to solve this LEC equation by the Newton-Raphson method (internal helper).
     * 
     * Subfunction used by newton() method. The convergence threshold eps is set to 1e-6 by default.
     * However, if algo is set to 1 and the absolute value of the endogenous variable before the 
     * first iteration is > 1.0, then eps is multiplied by the endogenous value.
     *
     * @param [in] int     algo         if not null, the convergence criteria eps is multiplied by the 
     *                                  value of f(x) if ||f(x)|| > 1.0.
     * @param [in] int     t            time of calculation (index in dbv Sample)
     * @param [in] KDB     dbv_ptr      Variables database.      
     * @param [in] int     var_pos      position of the endogenous variable in dbv_ptr
     * @param [in] int     eq_var_pos   position of the initial endogenous variable (i.e. equation name) in dbv_ptr
     * @return     double               approximated root or NaN if no solution found
     */
    double newton_sub(const int algo, double h, double eps, int nb_max_iter, const int t, KDBVariablesPtr dbv_ptr, 
        const int var_pos, const int eq_var_pos);

    /**
     * Computes the value of f(x) in time t where f is this LEC expression.
     * 
     * @param [in]  x         double            value for which the expression must be calculated
     * @param [in]  t         int               index in the variable for which the expression must be calculated
     * @param [in]  var       Variable&         variable to modify
     * @param [in]  shift     double            shift value (endo[t] or 0)
     * @return                double            value of f(x, t)
     */
    double fx(double x, int t, Variable& var, double shift);

    /**
     * Tries to find an interval [x1, x2] where there is a root of fx().
     * 
     * @param [in,out]  x1        double*           left bound of the segment
     * @param [out]     x2        double*           right bound of the segment
     * @param [in]      t         int               current period of execution
     * @param [in]      var       Variable&         variable to modify
     * @param [in]      shift     double            shift value (endo[t] or 0)
     * @return                    int               0 if a solution is found, -1 otherwise
     */
    int bracket(double* x1, double* x2, int t, Variable& var, double shift);

    /**
    * Saves the current variable or constant token to v_expression.
     * 
     * @return int  0 on success, -1 on error
     */
    int save_var(TOKEN& token);

    /**
     * Check if the operator op has a lower execution priority than the last operator on the stack L_OPS.
     * 
     * @param [in]  op  int     operator to compare with last operator in L_OPS
     * @return          bool    true if last entry in L_OPS is not an operator or priority(op) <= priority(last op)
     *                          false if priority(op) > priority(last op) or no op on stack
     */
    bool priority_sup(int op);

    /**
    * Adds the last "operator" on top of L_OPS to v_expression, as well as the number of parameters.
     * Checks if the number of arguments are in line with the definitions.
     * 
     * @return  int     0 on success, L_ARGS_ERR if the number of args does not follow the syntax
     */
    int save_op();

    /**
     * Adds the current operator (stored in token.type) to L_OPS, the stack of operators.
     * 
     * @param [in]      op_group  int   group the operator to be added belongs to (L_OP, L_FN, L_TFN, L_MTFN, L_OPENP, COMMA...)
     * @param [in]      func_type int   type of the function (ex. L_SIN, L_COS...).
     * @param [in,out]  L_PAR     int&  current parenthesis depth (used for checking balanced parentheses)
     * @return                    int   0 on success, L_errno on error
     */
    int add_stack(int op_group, int func_type, int& L_PAR);

    /**
    * Empties the stack of operators L_OPS by adding all operators and the number of their arguments to v_expression.
     * 
     * @return  int     0 on success, L_errno on error
     */
    int empty_ops_stack();

    /**
     * Applies a lag on each variable in the last sub expression.
     * 
     * @param [in]  lag int     lag to add to each var
     * @return          int     0 on success, L_errno if the sub expression cannot be identified
     */
    int lag_expr(int lag);

    /**
     * Applies a time expression (e.g. "1960Y1") on each variable in the last sub expression.
     * 
     * @return  int     0 on success, L_errno if the sub expression cannot be identified
     */
    int time_expr(TOKEN& token);

    /**
     * Analyses a lag expression between [], like in A[2021Y1] or VAR[-2].
     * 
     * @return  int     0 on success, L_LAG_ERR on error
     */
    int analyze_lag();

    /** 
     *  First step of LEC compilation. L_YY (see l_token.c) is the open stream containing the analyzed LEC expression.
     *  
     *  At the end of this function, v_expression, v_var_names and v_coeff_names are filled.
     *  
     *  @return int error code: 0 on success or L_PAR_ERR, L_SYNTAX_ERR...
     */
    int parse(const bool side_of_eq);

    // WARNING: to be run AFTER parse() in order to fill v_expression and the name vectors first
    void reorder_expression();

    // empty CLEC, filled by binary_to_clec()
    CLEC() : AbstractCLEC() {}

    friend std::shared_ptr<CLEC> binary_to_clec(char* pack, const long max_len);

public:
    CLEC(const std::string& lec, const bool side_of_eq = false);

    CLEC(const std::string& eq, const std::string& endo);

    // NOTE: without this overload, CLEC(eq, "ENDO") would call CLEC(lec, side_of_eq)
    //       because the conversion const char* -> bool is preferred to const char* -> std::string
    CLEC(const std::string& eq, const char* endo) : CLEC(eq, std::string(endo ? endo : "")) {}

    // LEC text to add to an error message: " '<lec>'" in DEBUG builds, empty otherwise
    // (the attribute lec only exists in DEBUG builds)
    std::string lec_in_message() const
    {
#if DEBUG
        return " '" + lec + "'";
#else
        return "";
#endif
    }

    CLEC(const CLEC& other)
    {
#if DEBUG
        this->lec = other.lec;
#endif
        this->duplicated_endo = other.duplicated_endo;
        this->v_expression = other.v_expression;
        this->smpl_ptr = other.smpl_ptr;
        this->v_var_names = other.v_var_names;
        this->v_coeff_names = other.v_coeff_names;
        this->v_names = other.v_names;
    }

    // assignment operator (deep copy)
    CLEC& operator=(const CLEC& other) 
    {
        if(this == &other)
            return *this;

#if DEBUG
        this->lec = other.lec;
#endif
        this->duplicated_endo = other.duplicated_endo;
        this->v_expression = other.v_expression;
        this->smpl_ptr = other.smpl_ptr;
        this->v_var_names = other.v_var_names;
        this->v_coeff_names = other.v_coeff_names;
        this->v_names = other.v_names;

        return *this;
    }

    // NOTE: we don't compare the lec attributes (DEBUG only) as they can be different but lead to the  
    // same executable expression (e.g. "D*2+ACAF" and "D * 2 + ACAF" are the same) 
    bool operator==(const CLEC& other) const
    {
        if(this->duplicated_endo != other.duplicated_endo)
            return false;

        if(this->v_expression.size() != other.v_expression.size())
            return false;

        // the coefficients and variables of v_expression only contain the position of their
        // name in v_names -> the tables of names must be the same to compare the elements
        if(this->v_names != other.v_names)
            return false;

        for(size_t i = 0; i < this->v_expression.size(); ++i)
        {
            if(this->v_expression[i] != other.v_expression[i])
                return false;
        }

        bool this_smpl_ok = this->smpl_ptr.get() != nullptr;
        bool other_smpl_ok = other.smpl_ptr.get() != nullptr;
        if(this_smpl_ok != other_smpl_ok)
            return false;
        if(this_smpl_ok && *(this->smpl_ptr) != *(other.smpl_ptr))
            return false;

        if(this->v_coeff_names != other.v_coeff_names)
            return false;

        if(this->v_var_names != other.v_var_names)
            return false;

        return true;
    }

    // Links this CLEC expression to KDB's of variables and of scalars.
    // If some Period's are present in CLEC, they are aligned to the Sample of dbv.
    // The CLEC, although modified by link(), can be relinked later with other KDB's.
    // @param [in]      dbv  KDB*        KDB of variables to link to CLEC
    // @param [in]      dbs  KDB*        KDB of scalars to link to CLEC
    // @return               int         0 on success, L_errno on error
    int link(KDBVariablesPtr dbv, KDBScalarsPtr dbs);

    std::vector<std::string> get_scalars() const { return v_coeff_names; }

    std::vector<std::string> get_variables() const { return v_var_names; }

    int get_nb_obs() const override
    {
        if(!smpl_ptr)
            return 0;
        return smpl_ptr->nb_periods;
    }

    /**
     * Solves numerically this LEC equation for one period of time with respect to a given variable.
     * If the Newton-Raphson method does not reach a solution, tries a bisection (secant) method.
     * 
     * @param [in] int     t            time of calculation (index in dbv Sample)
     * @param [in] KDB     dbv_ptr      Variables database.      
     * @param [in] int     var_pos      position of the endogenous variable in dbv_ptr
     * @param [in] int     eq_var_pos   position of the initial endogenous variable (i.e. equation name) in dbv_ptr
     * @return     double               root of the equation (var_name value that solves the equation)
     */
    double zero(double h, double eps, int nb_max_iter, const int t, KDBVariablesPtr dbv_ptr, 
        const int var_pos, const int eq_var_pos);

    /**
     * Tries to solve this LEC equation by the Newton-Raphson method.
     *
     * Calls first the Newton-Raphson method with convergence criterion set to 1e-6.
     * If no solution is found, calls again with a multiplied epsilon by the endogenous value.
     *
     * @param [in] int     t            time of calculation (index in dbv Sample)
     * @param [in] KDB     dbv_ptr      Variables database.      
     * @param [in] int     var_pos      position of the endogenous variable in dbv_ptr
     * @param [in] int     eq_var_pos   position of the initial endogenous variable (i.e. equation name) in dbv_ptr
     * @return     double               approximated root of the equation
     */
    double newton(double h, double eps, int nb_max_iter, const int t, KDBVariablesPtr dbv_ptr, 
        const int var_pos, const int eq_var_pos);

    /**
     * Tries to find a solution to this LEC equation by a secant (bisection) method.
     *
     * The basic secant method first requires to determine an interval [xl, xr] containing a root of
     * the equation (xl/xr stands for x-left/right). Then the size of that interval is decreased
     * until convergence.
     * 
     * Then the size of that interval is decreased until |xl - xr| becomes << eps by applying the formula below:
     *      xr = xl + (xr - xl) * f(xl) / (f(xl) -f(xh))
     *      If the sign of f(xr) has changed, switch xr and xl. 
     *      Continue until |xl - xr| is << eps
     * 
     * @param [in] int     t            time of calculation (index in dbv Sample)
     * @param [in] KDB     dbv_ptr      Variables database.      
     * @param [in] int     var_pos      position of the endogenous variable in dbv_ptr
     * @param [in] int     eq_var_pos   position of the initial endogenous variable (i.e. equation name) in dbv_ptr
     * @return     double               root of the equation (var_name value that solves the equation)
     */
    double secant(const int t, KDBVariablesPtr dbv_ptr, const int var_pos, const int eq_var_pos);

    /**
     * Prints this LEC expression. Sets the endogenous variable (name) in bold.
     *
     * @param [in] name   std::string&  endogenous name
     * @param [in] eqlec  std::string&  LEC expression
     * @param [in] coefs  int           if 1: replace scalars by their value
     *                                  if 2: replace scalars by their value and their t-test
     * @return            bool          true on success, false on failure
     */
    bool print_definition(const std::string& name, const std::string& eqlec, const int coefs);

    /**
     * Executes this compiled and linked CLEC expression.
     *
     * Assigns global variables that could be used by calculation functions and initiates 
     * the exception handling on floating point errors, then calls the expression evaluator.
     * 
     * @param [in] t      int                 time of calculation (index in dbv sample)
     * @return            double              result of the calculation, IODE_NAN on error
     */
    double execute(const int t);

    /**
     * @brief Execution of a CLEC sub expression.
     * 
     * @param pos       first position of the sub expression in the CLEC expression
     * @param length    length of the sub expression
     * @param t         time of calculation (index in dbv sample)
     * @return double 
     */
    double execute_sub_expression(const int start, const int length, const int t) const;

    bool to_binary(char** pack) const;
};


struct SLEC 
{
    // LHS equation's member as a compiled LEC object
    std::shared_ptr<CLEC> left_clec;
    
    // RHS equation's member as a compiled LEC object
    std::shared_ptr<CLEC> right_clec;

    EQ_HAND_SIDE    side_with_endo;         // side containing endo (will be inverted if possible)
    EQ_HAND_SIDE    side_without_endo;      // side not containing endo (will be left unchanged)
    int             func_index;             // last operator or function
    int             nb_args;                // number of args of the last op|fn
    std::string     endo;                   // name of the endogenous variable

private:
    /**
     * Gives left_clec and right_clec the same table of names v_names: the names of the LHS,
     * then the names of the RHS not already present (as IODE 6.68, which compiled both sides
     * with a single table of names). The attribute pos_in_clec_names of the coefficients and variables of
     * right_clec is translated to that table.
     *
     * NOTE: the elements of v_expression only contain the position of their name in v_names
     *       (see CVAR::pos_in_clec_names). split_expr(), append_member() and prepend_member() move elements
     *       between left_clec, right_clec and the CLEC of the equation: their positions remain
     *       valid because all these CLECs use the same table of names.
     *
     * WARNING: to be run once, after both sides have been compiled.
     */
    void share_names_between_sides();

    /**
     * Splits an equation side expression if it contains the endogenous variable in a non-trivial way.
     * 
     * @return                  bool    false if nothing to split, true if split or error occurred
     */
    bool split_expr();

    /**
     * Counts the number of occurrences of the endogenous variable of an equation 
     * in a vector of atomic expressions. Its purpose is to check if the endogenous 
     * variable is duplicated in the equation.
     * 
     * @param [in]  mbr     EQ_HAND_SIDE    position of the member to analyze (LHS or RHS)
     * @return              int             number of occurrences of the the endogenous variable
     */
    int count_endo(const EQ_HAND_SIDE mbr);

    /**
    * Appends the member (LHS or RHS) contained in slec to expr.
     * 
     * @param [in]  mbr     EQ_HAND_SIDE    position of the member to append
     */
    void append_member(const EQ_HAND_SIDE mbr, std::vector<ATOMIC_LEC>& expr);

    /**
    * Prepends the member (LHS or RHS) contained in slec to expr.
     * 
     * @param [in]  mbr     EQ_HAND_SIDE    member to prepend
     */
    void prepend_member(const EQ_HAND_SIDE mbr, std::vector<ATOMIC_LEC>& expr);

    /**
    * Appends an LEC_OTHER element to expr.
     * 
     * @param [in]  type    int     type of LEC_OTHER element
     */
    void append_other(int type, std::vector<ATOMIC_LEC>& expr);

    /**
    * Appends an operator to expr.
     * 
     * @param [in]  op  int     operator
     */
    void append_op(int op, std::vector<ATOMIC_LEC>& expr);

    /**
    * Appends a function and its number of arguments to expr.
     * 
     * @param [in]  op      int     function id
     * @param [in]  nargs   int     number of arguments of the function
     */
    void append_fn(int op, int nargs, std::vector<ATOMIC_LEC>& expr);

    /**
    * Appends a long constant to expr.
     * 
     * @param [in]  a   int     value of the constant
     */
    void append_const(int a, std::vector<ATOMIC_LEC>& expr);

public:
    /**   
     * Splits an equation in LHS (left hand side) and RHS (right hand side) and 
     * compiles each element separately.
     * 
     * @param [in]      lec     std::string     LEC expression of the equation
     * @param [in]      endo    std::string     Name of the endogenous variable of the equation
     */
    SLEC(const std::string& lec, const std::string& endo);

    /**
     * Tries to analytically solve an equation with respect to a specified endogenous variable.
     * The result is a LEC expression (not equation) that can be used in simulations.
     * 
    * @param [out]  duplicated_endo    bool&           false if inverted, true if endo appears multiple times
    * @param [out]  clec               CLEC&           target CLEC receiving the generated expression in v_expression
     */
    int invert_equation(bool& duplicated_endo, CLEC& clec);

    /**
     * @brief Moves the objects' names (variables and scalars) to the clec attribute of
     *        an equation.
     *
     * NOTE: clec.v_names is the table of names shared by both sides (see
     *       share_names_between_sides()): the attribute pos_in_clec_names of the coefficients and
     *       variables copied from the sides to clec.v_expression remains valid.
     *
     * @param clec
     */
    void merge_names(CLEC& clec);
};


/* ---------------------- FUNCS ---------------------- */

inline int atomic_lec_type(const ATOMIC_LEC& al)
{
    return std::visit([](auto&& arg) -> int { return arg.type; }, al);
}

inline bool is_atomic_lec_executable(const ATOMIC_LEC& al)
{
    return std::visit([](auto&& arg) -> bool { return arg.is_executable; }, al);
}

/**
 * Rebuilds a CLEC object from its binary form written by CLEC::to_binary()
 * (format of IODE 6.68, see the struct CLEC_6_68): opposite of CLEC::to_binary().
 *
 * The LEC expression is not recompiled: v_expression, v_names, v_var_names, v_coeff_names
 * and duplicated_endo are read from the binary form.
 *
 * Differences with the CLEC that was serialized:
 *   - lec (DEBUG builds only) is empty (the LEC text is not stored in the binary form)
 *   - v_expression does not contain the parentheses (LEC_OTHER L_OPENP and L_CLOSEP),
 *     which are not saved by to_binary(). The lengths of the sub-expressions of the time
 *     functions (LEC_TFN::length_expr and LEC_MTFN::v_length_expr) are therefore counted
 *     without them. The execution gives the same results
 *   - the double constants are saved as float. This changes nothing for a CLEC compiled
 *     from a LEC text: the compiler already rounds the real constants to float precision
 *   - a name of v_names not used by the expression (e.g. the endogenous variable of an
 *     inverted equation) is added to v_coeff_names if it is a valid scalar name, to
 *     v_var_names otherwise (same rule as the LEC tokenizer)
 *   - smpl_ptr is null: the CLEC must be linked (link()) before being executed
 *   - the attribute pos_in_sample of the LEC_PERIOD elements is not restored (it is set by link())
 *
 * @param [in] pack     char*                   pointer to the binary form of the CLEC, i.e.
 *                                              the pack element written by CLEC::to_binary()
 *                                              (e.g. P_get_ptr(pack, 1) for an equation)
 * @param [in] max_len  long                    number of bytes available at pack (e.g.
 *                                              P_get_len(pack, 1)). Negative: not checked
 * @return              std::shared_ptr<CLEC>   rebuilt CLEC
 * @throw  std::invalid_argument if pack is null
 * @throw  std::runtime_error if the binary form is inconsistent (wrong lengths, unknown
 *         type of element, name position out of range, longer than max_len...)
 */
std::shared_ptr<CLEC> binary_to_clec(char* pack, const long max_len);

inline std::shared_ptr<CLEC> binary_to_clec(char* pack)
{
    return binary_to_clec(pack, -1);
}

/**
 * Reads the compiled form of a LEC expression saved in a binary file of equations or
 * identities (element 1 of the object pack, written by CLEC::to_binary()), to avoid
 * recompiling the LEC text when the file is loaded.
 *
 * Returns nullptr when the saved compiled form cannot be used. The caller must then
 * compile the LEC text. That is the case when it is:
 *   - empty: files written by IODE 7.0.6 to 7.0.10
 *   - inconsistent (see binary_to_clec()), e.g. written on a platform where long has
 *     another size (Windows <-> Linux)
 *   - an expression containing a multi-time function (corr, covar, var, hp...): IODE 7.0.11
 *     did not save the length of each argument of these functions, and such a broken
 *     form could be read without error. These expressions are rare: they are recompiled
 *
 * @param [in] pack     char*                   pointer to the saved compiled form (may be null)
 * @param [in] len      long                    its length in bytes
 * @param [in] lec      std::string&            LEC text of the expression (copied to the
 *                                              attribute lec of the returned CLEC in DEBUG
 *                                              builds only, unused otherwise)
 * @return              std::shared_ptr<CLEC>   the CLEC or nullptr
 */
std::shared_ptr<CLEC> read_saved_clec(char* pack, const long len, const std::string& lec);

/* l_exec.c */
#ifdef _MSC_VER
        int matherr(struct _exception *e);
#else
        // Define the exception structure
        struct exception {
        int type;       // Type of error
        char *name;     // Name of the function where the error occurred
        double arg1;    // First argument to the function
        double arg2;    // Second argument to the function (if applicable)
        double retval;  // Return value
        };
        
        int matherr(struct exception *e);
#endif
void L_fperror(int sig);
double* L_cc_link_exec(char* lec, KDBVariablesPtr dbv, KDBScalarsPtr dbs);

/* l_hodrick.c */
int HP_calc(double *f_vec, double *t_vec, int nb, double lambda, int std);
void HP_test(double *f_vec, double *t_vec, int nb, int *beg, int *dim);

/* l_compile.cpp */

/**
 * Computes the position of the beginning of a sub-expression.
 * Browses backwards all elements of the expression until having reached a level 0 of parentheses or 
 * all arguments of an operator or function.
 * 
 * @param [in]  v_alec  std::vector<ATOMIC_LEC>&   vector of atomic LEC elements
 * @param [in]  close   int                         position where the expression is "closed" (-1 for end)
 * @return              int                         position where the expression starts, -1 on error
 */
int find_sub_expr_start(const std::vector<ATOMIC_LEC>& v_alec, int close = -1);

/* l_eqs.cpp */

/**
 * Returns the position of ":=" in an equation or -1 if not found.
 * 
 * @param [in]  eq  std::string     equation to analyze
 * @return          int             position of := in the equation or -1 if not found
 */
int split_eq(const std::string& eq);
