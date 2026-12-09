#pragma once
#include "api/iode_scr4.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include "api/utils/tokenizer.h"

#include "api/pch.h"
#include "api/time/period.h"
#include "api/time/sample.h"
#include "api/objs/kdb.h"
#include "api/objs/scalars.h"
#include "api/objs/variables.h"
#include "api/utils/utils.h"
#include "api/lec/l_err.h"


/*----------------- GLOBALS ----------------------*/

inline int KEXEC_TRACE = 0;

constexpr int L_SPECIAL = 10;

/* LEC:SPECIAL */
enum LecSpecial
{
    L_EOE = L_SPECIAL,  // end of expression
    L_OPENP,            // open parenthesis
    L_CLOSEP,           // close parenthesis
    L_VAR,              // IODE Variable
    L_COEF,             // coefficient (IODE Scalar)
    L_OPENB,            // open bracket
    L_CLOSEB,           // close bracket
    L_COMMA,            // comma
    L_OCPAR,            // open-close parentheses
    L_PERIOD,           // period
    L_VART,             // IODE Variable with time expression (ex. A[1960Y1])
    L_COLON,            // colon (for equations)
    L_LCONST,           // long constant
    L_DCONST,           // double constant
    L_SQUARE            // - not used -
};

constexpr int L_SPECIAL_LAST = 29;

inline bool is_special_lec_elem(const int type) 
{
    return type >= L_SPECIAL && type < L_SPECIAL_LAST;
}

constexpr int L_FN = L_SPECIAL_LAST + 1;

class LECStack
{
    static constexpr std::size_t capacity = 1000;

    std::size_t last;
    std::array<double, capacity> values;

public:
    LECStack() : last(-1)
    { 
        values.fill(IODE_NAN);
    }

    LECStack(const LECStack& other) : last(other.last)
    {
        if(last >= 0)
            std::copy_n(other.values.begin(), last + 1, values.begin());
        else
            values.fill(IODE_NAN);
    }

    LECStack& operator=(const LECStack& other)
    {
        if(this != &other)
        {
            last = other.last;
            if(last >= 0)
                std::copy_n(other.values.begin(), last + 1, values.begin());
            else
                values.fill(IODE_NAN);
        }
        return *this;
    }

    void push_back(double value)
    {
        last++;
        if(last == capacity)
        {
            last--;
            throw std::overflow_error("LEC execution stack exceeded 1000 values");
        }
        values[last] = value;
    }

    void pop_back()
    {
        if(last < 0)
            throw std::underflow_error("LEC execution stack is empty");
        values[last] = 0.0;
        last--;
    }

    double back() const
    {
        if(last < 0)
            throw std::underflow_error("LEC execution stack is empty");
        return values[last];
    }

    bool is_nan(int shift) const
    { 
        std::size_t index = last - shift;
        if(index < 0)
        {
            std::string msg = "Cannot check if LEC execution stack is NaN: ";
            msg += "negative index";
            throw std::underflow_error(msg);
        }
        return !IODE_IS_A_NUMBER(values[index]);
    }

    auto begin() const 
    { 
        return values.begin(); 
    }

    auto end() const 
    { 
        return values.begin() + last + 1; 
    }
};

/* ---------------------- FUNCS ---------------------- */

/* l_exec.cpp */
int L_intlag(double lag);

/* l_debug.cpp */
void L_debug(char*, ...);

/* k_lec.cpp */
char* L_expand(char* list_name);
inline char *(*L_expand_super)(char* list_name) = nullptr;


/*----------------- STRUCTS ----------------------*/

// Abstract class to be passed ot the execute() method of the sub-classes of LEC_ABSTRACT_EXECUTABLE
struct AbstractCLEC
{
    // current time of execution (t) of the LEC
    int exec_t = 0;

public:
    AbstractCLEC() {}

    virtual int get_nb_obs() const = 0;
    virtual void link_sample(KDBVariablesPtr dbv, const int start, const int length) = 0;
    virtual double execute_sub_expression(const int start, const int length, const int t) const = 0;
};

// Base class of the atomic LEC elements (alternatives of the std::variant ATOMIC_LEC, see lec.h).
//
// NOTE: no virtual method (no vtable pointer in each element) to reduce the memory used by
//       the compiled LEC expressions (see issue #1381). The elements are always used through
//       std::visit / std::get on ATOMIC_LEC, i.e. with their concrete type: each sub-class
//       must define its own get_binary_length() and, if needed, append_to_buffer().
//       Never delete or copy an element through a pointer or a reference to a base class.
//
//       Each sub-class (LEC_ABSTRACT_VALUE, LEC_ABSTRACT_EXECUTABLE and LEC_OTHER) defines
//       a static constexpr bool is_executable: it depends only on the class, not on the instance.
struct LEC_ABSTRACT
{
    uint8_t type;                   // type of the atomic lec (L_VAR, L_COEF, L_PERIOD, etc.)
                                    // NOTE: saved on 1 byte in the binary form (all types < 256)
#if DEBUG
    std::string representation;     // string representation of the atomic lec (for debugging purposes)
#endif

protected:
    LEC_ABSTRACT(const int type) : type((uint8_t) type) {}

    LEC_ABSTRACT(const LEC_ABSTRACT& other) = default;
    LEC_ABSTRACT(LEC_ABSTRACT&& other) noexcept = default;
    LEC_ABSTRACT& operator=(const LEC_ABSTRACT& other) = default;
    LEC_ABSTRACT& operator=(LEC_ABSTRACT&& other) noexcept = default;

    // non-virtual and protected: an element cannot be destroyed through a base class
    ~LEC_ABSTRACT() = default;

public:
    // NOTE: each sub-class defines:
    //       short get_binary_length() const
    //       -> length in bytes of the executable representation of the atomic lec

    // copies the executable representation of the atomic lec to the buffer
    // at the given position and updates the position in the buffer
    void append_to_buffer(unsigned char* buffer, int& pos_buffer) const
    {
        // save the type of the expression element (1 byte)
        buffer[pos_buffer] = type;
        pos_buffer++;
    }

    bool is_same_type(const LEC_ABSTRACT& other) const
    {
        return this->type == other.type;
    }
};

struct LEC_ABSTRACT_VALUE: public LEC_ABSTRACT
{
    static constexpr bool is_executable = false;

protected:
    LEC_ABSTRACT_VALUE(const int type) : LEC_ABSTRACT(type) {}
};

struct LEC_ABSTRACT_EXECUTABLE: public LEC_ABSTRACT
{
    static constexpr bool is_executable = true;

    uint8_t nb_args;        // number of arguments of the function (saved on 1 byte in the binary form)
    // NOTE: each sub-class defines int funct_pos() const, the position of the function in
    //       the corresponding table (L_OP, L_FN, L_TFN, L_MTFN or L_VAL), computed from type
#if DEBUG
    std::string fn_name;    // name of the function (for debugging purposes)
#endif

protected:
    LEC_ABSTRACT_EXECUTABLE(const int type, const int nb_args) 
        : LEC_ABSTRACT(type), nb_args((uint8_t) nb_args) {}
};

struct LEC_OTHER: public LEC_ABSTRACT
{
    static constexpr bool is_executable = false;

public:
    LEC_OTHER(const int type) : LEC_ABSTRACT(type)
    {
        switch(type)
        {
            case L_EOE: 
#if DEBUG
                representation = "EOE"; 
#endif
                break;
            case L_OPENP: 
#if DEBUG
                representation = "("; 
#endif
                break;
            case L_CLOSEP: 
#if DEBUG
                representation = ")"; 
#endif
                break;
            case L_COMMA: 
#if DEBUG
                representation = ","; 
#endif
                break;
            case L_OPENB: 
#if DEBUG
                representation = "["; 
#endif
                break;
            case L_CLOSEB: 
#if DEBUG
                representation = "]"; 
#endif
                break;
            case L_OCPAR: 
#if DEBUG
                representation = "()"; 
#endif
                break;
            case L_COLON: 
#if DEBUG
                representation = ":"; 
#endif
                break;
            default: 
                throw std::invalid_argument("Invalid type for LEC_OTHER: " + std::to_string(type));
                break;
        }
    }

    bool operator==(const LEC_OTHER& other) const
    {
        return is_same_type(other);
    }

    short get_binary_length() const
    {
        // we don't save open and close parentheses in the executable expression
        return (type == L_OPENP || type == L_CLOSEP) ? 0 : 1;
    }

    void append_to_buffer(unsigned char* buffer, int& pos_buffer) const
    {
        // we don't save open and close parentheses in the executable expression
        if(type != L_OPENP && type != L_CLOSEP)
            LEC_ABSTRACT::append_to_buffer(buffer, pos_buffer);
    }
};
