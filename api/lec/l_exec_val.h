
#pragma once
#include "api/lec/l_exec_tfn.h"

#ifndef M_E
    #define M_E         2.71828182845904523536
    #define M_PI        3.14159265358979323846
#endif


constexpr int L_VAL = L_TFN_LAST + 1;

/* LEC: CONST VALUES */
enum LecConstValue
{
    L_PI = L_VAL,
    L_E,
    L_TIME,
    L_I,
    L_EURO
};

constexpr int L_VAL_LAST = 139;

inline bool is_val(const int op)      
{ 
    return op >= L_VAL && op <= L_VAL_LAST; 
}


double L_pi(int t, int exec_t);
double L_euro(int t, int exec_t);
double L_e(int t, int exec_t);
double L_time(int t, int exec_t);
double L_i(int t, int exec_t);

// l_exec_val.c
inline double(*L_VAL_FN[])(int t, int exec_t) = 
{ 
    L_pi,           // L_PI        L_VAL + 0
    L_e,            // L_E         L_VAL + 1
    L_time,         // L_TIME      L_VAL + 2
    L_i,            // L_I         L_VAL + 3
    L_euro          // L_EURO      L_VAL + 4
};

inline std::vector<std::string> L_VAL_FN_NAMES = 
{
    "pi",           // L_PI        L_VAL + 0
    "e",            // L_E         L_VAL + 1
    "time",         // L_TIME      L_VAL + 2
    "i",            // L_I         L_VAL + 3
    "euro"          // L_EURO      L_VAL + 4
};

struct LEC_VAL_FN: public LEC_ABSTRACT_EXECUTABLE
{
public:
    // position of the function in the tables L_VAL_FN_NAMES / L_VAL_FN
    // (computed from the type: not stored in the element, see issue #1381)
    int funct_pos() const
    {
        return type - L_VAL;
    }

    LEC_VAL_FN(const int type) : LEC_ABSTRACT_EXECUTABLE(type, 1)
    {
        if(!is_val(type))
            throw std::invalid_argument("Invalid operator type for LEC VALUE FUNCTION: " + std::to_string(type));
#if DEBUG
        fn_name = L_VAL_FN_NAMES[funct_pos()];
        representation = fn_name;
#endif
    }

    bool operator==(const LEC_VAL_FN& other) const
    {
        return is_same_type(other);
    }

    short get_binary_length() const
    {
        // 1 byte for type
        return 1;
    }

    // executes the function with the given arguments on the stack
    double execute(int t, int exec_t) const
    {
        double value = (L_VAL_FN[funct_pos()])(t, exec_t);
        return value;
    }
};
