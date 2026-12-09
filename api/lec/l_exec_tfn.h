#pragma once
#include "api/lec/l_exec_ops.h"

constexpr int L_TFN = L_OP_LAST + 1;

/* LEC:TFN (time related functions) */
enum LecTimeFunction
{
    L_LAG = L_TFN,      // l([n,] expr)
    L_DIFF,             // d([n,] expr)
    L_RAPP,             // r([n,] expr)
    L_DLN,              // dln([n,] expr)
    L_GRT,              // grt([n,] expr)
    L_MAVG,             // ma([n,] expr)
    L_VMAX,             // vmax([from, [to,]] expr)
    L_VMIN,             // vmin([from, [to,]] expr)
    L_SUM,              // sum([from, [to,]] expr)
    L_PROD,             // prod([from, [to,]] expr)
    L_MEAN,             // mean([from, [to,]] expr)
    L_STDERR,           // stderr([from, [to,]] expr)
    L_DLAG,             // dlag(n, coef, expr)
    L_LASTOBS           // lastobs([from, [to,]] expr)
};

// min nb of functions args {lag, diff, rapp, dln, grt, mavg, vmax, vmin, sum, prod, mean, stderr, dlag, lastobs}
inline int L_MIN_TARGS[]  = {  1,    1,    1,   1,   1,    1,    1,    1,   1,    1,    1,      1,    0,       1};

// max nb of functions args {lag, diff, rapp, dln, grt, mavg, vmax, vmin, sum, prod, mean, stderr, dlag, lastobs}
inline int L_MAX_TARGS[]  = {  2,    2,    2,   2,   2,    2,    3,    3,   3,    3,    3,      3,    0,       3};

constexpr int L_TFN_LAST = 119;

inline bool is_tfn(const int op)      
{ 
    return op >= L_TFN && op <= L_TFN_LAST; 
}

void L_extract_time_range(int t, LECStack& stack, int nargs, int& from, int& to);

double L_lag(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_diff(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_rapp(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_dln(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_grt(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_mavg(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_vmax(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_vmin(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_sum(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_prod(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_mean(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_stderr(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);
double L_lastobs(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs);

inline double(*L_TFN_FN[])(const AbstractCLEC& clec, const int expr_pos, const int length, int from, int to, int t, LECStack& stack, int nargs) =
{ 
    L_lag,          // L_LAG       L_TFN + 0 
    L_diff,         // L_DIFF      L_TFN + 1 
    L_rapp,         // L_RAPP      L_TFN + 2 
    L_dln,          // L_DLN       L_TFN + 3 
    L_grt,          // L_GRT       L_TFN + 4 
    L_mavg,         // L_MAVG      L_TFN + 5 
    L_vmax,         // L_VMAX      L_TFN + 6 
    L_vmin,         // L_VMIN      L_TFN + 7 
    L_sum,          // L_SUM       L_TFN + 8 
    L_prod,         // L_PROD      L_TFN + 9 
    L_mean,         // L_MEAN      L_TFN + 10
    L_stderr,       // L_STDERR    L_TFN + 11
    0,              // L_DLAG      L_TFN + 12
    L_lastobs       // L_LASTOBS   L_TFN + 13 
};

inline std::vector<std::string> L_TFN_NAMES = 
{ 
    "lag",          // L_LAG       L_TFN + 0 
    "diff",         // L_DIFF      L_TFN + 1 
    "rapp",         // L_RAPP      L_TFN + 2 
    "dln",          // L_DLN       L_TFN + 3 
    "grt",          // L_GRT       L_TFN + 4 
    "mavg",         // L_MAVG      L_TFN + 5 
    "vmax",         // L_VMAX      L_TFN + 6 
    "vmin",         // L_VMIN      L_TFN + 7 
    "sum",          // L_SUM       L_TFN + 8 
    "prod",         // L_PROD      L_TFN + 9 
    "mean",         // L_MEAN      L_TFN + 10
    "stderr",       // L_STDERR    L_TFN + 11
    "dlag",         // L_DLAG      L_TFN + 12
    "lastobs"       // L_LASTOBS   L_TFN + 13 
};

struct LEC_TFN: public LEC_ABSTRACT_EXECUTABLE
{
    // length as number of atomic lec elements of the sub-expression argument of the function
    int length_expr = 0;

    // length in bytes of the function arguments (i.e. the sub-expression in the buffer)
    short binary_length_args = -1;

public:
    // position of the function in the tables L_TFN_NAMES / L_TFN_FN
    // (computed from the type: not stored in the element, see issue #1381)
    int funct_pos() const
    {
        return type - L_TFN;
    }

    LEC_TFN(const int type, const int nb_args) 
        : LEC_ABSTRACT_EXECUTABLE(type, nb_args)
    {
        if(!is_tfn(type))
            throw std::invalid_argument("Invalid time function type for LEC TIME FUNC: " + std::to_string(type));
#if DEBUG
        fn_name = L_TFN_NAMES[funct_pos()];
        representation = fn_name;
#endif
    }

    bool operator==(const LEC_TFN& other) const
    {
        if(!is_same_type(other))
            return false;
        
        if(this->length_expr != other.length_expr)
            return false;

        return true;
    }

    short get_binary_length() const
    {
        // - 2 bytes for type and nb_args 
        // - sizeof(short) for binary_length_args (see append_to_buffer() below)
        return 2 + sizeof(short);
    }

    void append_to_buffer(unsigned char* buffer, int& pos_buffer) const
    {
        LEC_ABSTRACT::append_to_buffer(buffer, pos_buffer);

        if(binary_length_args < 0)
        {
            std::string error_msg = "LEC: Cannot save LEC expression -> ";
            error_msg += "'binary_length_args' has not been calculated";
            throw std::runtime_error(error_msg);
        }

        buffer[pos_buffer] = nb_args;
        pos_buffer++;

        memcpy(buffer + pos_buffer, &binary_length_args, sizeof(short));
        pos_buffer += sizeof(short);
    }

    // executes the function with the given arguments on the stack
    // NOTE: expr_pos is the position of the first atomic lec element of the sub expression
    double execute(LECStack& stack, int t, int& expr_pos, const AbstractCLEC& clec) const
    {
        int from = -1, to = -1;
        // NOTE: for time functions:
        //       - If nargs = 1, 'from' is the beginning of the KDB sample and 'to'=t
        //       - If nargs = 2, 'from' is on the stack and 'to'=t
        //       - If nargs = 3, 'from' and 'to' are on the stack
        if(type == L_VMAX || type == L_VMIN || type == L_SUM || type == L_PROD || type == L_MEAN || 
           type == L_STDERR || type == L_LASTOBS)
            L_extract_time_range(t, stack, nb_args, from, to);

        double result = (L_TFN_FN[funct_pos()])(clec, expr_pos, length_expr, from, to, t, stack, nb_args);

        // update the position of the expression to the next atomic lec 
        // at the end of the function's argument
        expr_pos += length_expr;

        return result;
    }
};
