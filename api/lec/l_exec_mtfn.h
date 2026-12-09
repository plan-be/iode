#pragma once
#include <span>
#include "api/lec/l_exec_val.h"


constexpr int L_MTFN = L_VAL_LAST + 1;

/* LEC:MTFN (multiple LEC sub-expr possible in argument list) */
enum LecMultiTimeFunction
{
    L_CORR = L_MTFN,    // corr([from, [to,]] expr, expr)
    L_COVAR,            // covar([from, [to,]] expr, expr)
    L_COVAR0,           // covar0([from, [to,]] expr, expr)
    L_VARIANCE,         // var([from, [to,]] expr)
    L_STDDEV,           // stddev([from, [to,]] expr)
    L_INDEX,            // index([from, [to,]] expr, expr)
    L_ACF,              // acf([from, [to,]] expr, expr)
    L_INTERPOL,         // mkval(expr)
    L_APP,              // mkval(expr, app)
    L_HP,               // hp(([from, [to,]] lambda, expr)
    L_DAPP,             // hp(([from, [to,]] lambda, expr)
    L_HPSTD             // hpstd(([from, [to,]] lambda, expr)
};

// min nb of functions args {corr, covar, covar0, var, stddev, index, acf, interpol, app, hp, dapp, hpstd}
inline constexpr int L_MIN_MTARGS[] = {   2,     2,      2,   1,      1,     2,   2,        1,   2,  2,    2,     2};

// max nb of functions args {corr, covar, covar0, var, stddev, index, acf, interpol, app, hp, dapp, hpstd}
inline int L_MAX_MTARGS[] = {   4,     4,      4,   3,      3,     4,   4,        1,   2,  4,    2,     4};

inline bool is_mtfn(const int op)     
{ 
    return op >= L_MTFN; 
}

int L_calcvals(const AbstractCLEC& clec, int start, int end, int t, LECStack& stack, int* p_nargs, double* res, int nbvals);
double L_calccorr(const AbstractCLEC& clec, const int pos1, const int length1, const int pos2, const int length2, int from, int to, int t, 
    LECStack& stack, int nargs);
double L_calccovar(const AbstractCLEC& clec, const int pos1, const int length1, const int pos2, const int length2, int from, int to, int t, 
    LECStack& stack, int nargs, int center);
double L_hpall(const AbstractCLEC& clec, const int pos1, const int length1, const int pos2, const int length2, int from, int to, int t, 
    LECStack& stack, int nargs, int std);

double L_corr(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_covar(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_covar0(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_var(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_stddev(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_index(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_acf(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_interpol(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_app(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_hp(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_dapp(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);
double L_hpstd(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs);

inline double(*L_MTFN_FN[])(const AbstractCLEC& clec, const int expr_pos, std::span<const int> v_length, int from, int to, int t, LECStack& stack, int nargs) =
{ 
    L_corr,         // L_CORR      L_M
    L_covar,        // L_COVAR     L_M
    L_covar0,       // L_COVAR0    L_M
    L_var,          // L_VARIANCE  L_M
    L_stddev,       // L_STDDEV    L_M
    L_index,        // L_INDEX     L_M
    L_acf,          // L_ACF       L_M
    L_interpol,     // L_INTERPOL  L_M
    L_app,          // L_APP       L_M
    L_hp,           // L_HP        L_M
    L_dapp,         // L_DAPP      L_M
    L_hpstd         // L_HPSTD     L_M
};

inline std::vector<std::string> L_MTFN_NAMES = 
{ 
    "corr",         // L_CORR      L_M
    "covar",        // L_COVAR     L_M
    "covar0",       // L_COVAR0    L_M
    "var",          // L_VARIANCE  L_M
    "stddev",       // L_STDDEV    L_M
    "index",        // L_INDEX     L_M
    "acf",          // L_ACF       L_M
    "interpol",     // L_INTERPOL  L_M
    "app",          // L_APP       L_M
    "hp",           // L_HP        L_M
    "dapp",         // L_DAPP      L_M
    "hpstd"         // L_HPSTD     L_M
};

// maximum number of sub-expression arguments of a multi-time function (see L_MIN_MTARGS)
constexpr int LEC_MTFN_MAX_NV_ARGS = 2;
static_assert(std::ranges::max(L_MIN_MTARGS) <= LEC_MTFN_MAX_NV_ARGS,
    "LEC_MTFN: increase LEC_MTFN_MAX_NV_ARGS (size of v_length_expr and v_binary_length_args)");

// NOTE: v_length_expr and v_binary_length_args are fixed size arrays instead of std::vector
//       (24 bytes each + one heap allocation) to reduce the size of ATOMIC_LEC (see issue #1381).
//       Only their first nv_args values are used (see lengths_expr() and binary_lengths_args())
struct LEC_MTFN: public LEC_ABSTRACT_EXECUTABLE
{
    // number of sub-expression arguments (L_MIN_MTARGS of the function, set by
    // CLEC::reorder_expression() or read from the binary form). 0 before reorder_expression()
    short nv_args;

    // length (number of atomic lec elements) of each sub-expression argument of the function
    std::array<int, LEC_MTFN_MAX_NV_ARGS> v_length_expr;

    // length in bytes of each function argument (i.e. the sub-expression in the buffer).
    // -1: not calculated
    std::array<short, LEC_MTFN_MAX_NV_ARGS> v_binary_length_args;


public:
    // position of the function in the tables L_MTFN_NAMES / L_MTFN_FN / L_MIN_MTARGS
    // (computed from the type: not stored in the element, see issue #1381)
    int funct_pos() const
    {
        return type - L_MTFN;
    }

    LEC_MTFN(const int type, const int nb_args, const int nv_args)
        : LEC_ABSTRACT_EXECUTABLE(type, nb_args), nv_args((short) nv_args)
    {
        if(!is_mtfn(type))
            throw std::invalid_argument("Invalid multi-time function type for LEC MULTI-TIME FUNC: " + std::to_string(type));
        if(nv_args < 0 || nv_args > LEC_MTFN_MAX_NV_ARGS)
            throw std::invalid_argument("Invalid number of sub-expression arguments for LEC MULTI-TIME FUNC: " +
                                        std::to_string(nv_args));

#if DEBUG
        fn_name = L_MTFN_NAMES[funct_pos()];
        representation = fn_name;
#endif
        v_length_expr.fill(0);
        v_binary_length_args.fill(-1);
    }

    // lengths (number of atomic lec elements) of the nv_args sub-expression arguments
    std::span<const int> lengths_expr() const
    {
        return std::span<const int>(v_length_expr.data(), (size_t) nv_args);
    }

    // lengths in bytes of the nv_args sub-expression arguments in the binary form
    std::span<const short> binary_lengths_args() const
    {
        return std::span<const short>(v_binary_length_args.data(), (size_t) nv_args);
    }

    bool operator==(const LEC_MTFN& other) const
    {
        if(!is_same_type(other))
            return false;

        if(this->nv_args != other.nv_args)
            return false;

        if(!std::ranges::equal(this->lengths_expr(), other.lengths_expr()))
            return false;

        return true;
    }

    short get_binary_length() const
    {
        short len = 3;                      // 3 bytes for type, nb_args and nv_args
        len += sizeof(short);               // total size in bytes of arguments (see append_to_buffer() below)
        len += (short) (sizeof(short) * L_MIN_MTARGS[funct_pos()]);     // size in bytes of each argument (see append_to_buffer() below)
        return len;
    }

    void append_to_buffer(unsigned char* buffer, int& pos_buffer) const
    {
        LEC_ABSTRACT::append_to_buffer(buffer, pos_buffer);

        if(nv_args == 0 || std::ranges::any_of(binary_lengths_args(), [](const short len) { return len < 0; }))
        {
            std::string error_msg = "LEC: Cannot save LEC expression -> ";
            error_msg += "'v_binary_length_args' has not been calculated";
            throw std::runtime_error(error_msg);
        }

        buffer[pos_buffer] = nb_args;
        pos_buffer++;

        int nvargs = L_MIN_MTARGS[funct_pos()];
        buffer[pos_buffer] = nvargs;
        pos_buffer++;

        // total = bytes of all arguments + one short (length) per argument
        short tot_len_args = (short) (nvargs * sizeof(short));
        for(const short arg_len : binary_lengths_args())
            tot_len_args += arg_len;
        memcpy(buffer + pos_buffer, &tot_len_args, sizeof(short));
        pos_buffer += sizeof(short);
    }

    // executes the function with the given arguments on the stack
    // NOTE: expr_pos is the position of the first atomic lec element of the first sub expression
    double execute(LECStack& stack, int t, int& expr_pos, const AbstractCLEC& clec) const
    {
        int from = -1, to = -1;
        // NOTE: in function L_extract_time_range():
        //       - If nargs = 1, 'from' is the beginning of the KDB sample and 'to'=t
        //       - If nargs = 2, 'from' is on the stack and 'to'=t
        //       - If nargs = 3, 'from' and 'to' are on the stack
        if(type != L_INTERPOL && type != L_APP)
            L_extract_time_range(t, stack, nb_args - 1, from, to);

        double result = (L_MTFN_FN[funct_pos()])(clec, expr_pos, lengths_expr(), from, to, t, stack, nb_args);

        // update the position of the expression to the next atomic lec
        // at the end of the function's arguments
        for(const int length_expr : lengths_expr())
            expr_pos += length_expr;

        return result;
    }
};
