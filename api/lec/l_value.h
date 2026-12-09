#pragma once
#include <climits>
#include "api/lec/l_common.h"


// Compact form of a Period (year and step as short): 6 bytes instead of sizeof(Period)
// (12 bytes on Windows, 24 bytes on Linux where long takes 8 bytes). Stored in the LEC_VAR
// elements to reduce the memory used by the compiled LEC expressions (see issue #1381).
// The binary form of a compiled LEC expression still contains a full Period (see CVAR).
struct CompactPeriod
{
    short year = 0;             // 0 if no period (variable not fixed in time)
    short step = 0;             // position in the year (according to the periodicity)
    char  periodicity = 0;      // periodicity (Y S Q M W D)

    CompactPeriod() = default;

    // returns true if the year and the step of period fit in a short
    static bool fits(const Period& period)
    {
        return period.year >= SHRT_MIN && period.year <= SHRT_MAX &&
               period.step >= SHRT_MIN && period.step <= SHRT_MAX;
    }

    // throws std::out_of_range if the year or the step of period does not fit in a short
    explicit CompactPeriod(const Period& period)
    {
        if(!fits(period))
            throw std::out_of_range("Period with year " + std::to_string(period.year) + " and step " +
                                    std::to_string(period.step) + ": out of the range [" +
                                    std::to_string(SHRT_MIN) + ", " + std::to_string(SHRT_MAX) +
                                    "] allowed in a LEC expression");
        year = (short) period.year;
        step = (short) period.step;
        periodicity = period.periodicity;
    }

    Period to_period() const
    {
        Period period;
        period.year = year;
        period.step = step;
        period.periodicity = periodicity;
        return period;
    }

    bool operator==(const CompactPeriod& other) const = default;
};
static_assert(sizeof(CompactPeriod) == 6, "unexpected size of CompactPeriod");


// for backward compatibility with IODE 6.68
struct CVAR
{
    // position of the name of the scalar or variable in the vector
    // CLEC::v_names of the CLEC containing the element (not in the KDB)
    // ('v_names' is the equivalent of L_EXEC_NAMES in IODE 6).
    // The name itself is not stored in the element (see issue #1381):
    // it is CLEC::v_names[pos_in_clec_names]
    short pos_in_clec_names = 0;

    // lag of the variable (0 if current value, 1 if t-1...)
	short lag = 0;
    
	short ref = 0;

    // NOTE: the binary form (IODE 6.68) contains a 4th short (pad) before the period.
    //       It is never used: it is not stored here and 0 is written in its place

    // period of the variable (if any), in compact form (see CompactPeriod).
    // NOTE: written as a full Period in the binary form
    CompactPeriod per;

    // length in bytes of a CVAR in the binary form: pos_in_clec_names, lag, ref, pad (4 short)
    // and per (Period). Equal to sizeof(CVAR) in IODE 6.68 (and in the IODE versions before
    // the removal of pad)
    static constexpr short BINARY_LENGTH = (short) (4 * sizeof(short) + sizeof(Period));

    // writes an element (scalar or variable) in the binary format of a CVAR
    static void append_to_buffer(unsigned char* buffer, int& pos_buffer, const short pos_in_clec_names,
                                 const short lag, const short ref, const Period& per)
    {
        const short pad = 0;
        memcpy(buffer + pos_buffer, &pos_in_clec_names, sizeof(short));
        pos_buffer += sizeof(short);
        memcpy(buffer + pos_buffer, &lag, sizeof(short));
        pos_buffer += sizeof(short);
        memcpy(buffer + pos_buffer, &ref, sizeof(short));
        pos_buffer += sizeof(short);
        memcpy(buffer + pos_buffer, &pad, sizeof(short));
        pos_buffer += sizeof(short);
        memcpy(buffer + pos_buffer, &per, sizeof(Period));
        pos_buffer += sizeof(Period);
    }

    short get_binary_length() const
    {
        return BINARY_LENGTH;
    }

    void append_to_buffer(unsigned char* buffer, int& pos_buffer) const
    {
        append_to_buffer(buffer, pos_buffer, pos_in_clec_names, lag, ref, per.to_period());
    }
};

class LEC_CONST_REAL: public LEC_ABSTRACT_VALUE
{
    double value;

public:
    LEC_CONST_REAL(const double value) : LEC_ABSTRACT_VALUE(L_DCONST), value(value)
    {
#if DEBUG
        representation = std::to_string(value);
#endif
    }

    bool operator==(const LEC_CONST_REAL& other) const
    {
        return is_same_type(other) && this->value == other.value;
    }

    double get_value() const
    {
        return value;
    }

    short get_binary_length() const
    {
        // 1 byte for type
        return 1 + sizeof(float);
    }

    void append_to_buffer(unsigned char* buffer, int& pos_buffer) const
    {
        // float for backward compatibility with IODE 6.68
        float f_value = (float) value;
        LEC_ABSTRACT::append_to_buffer(buffer, pos_buffer);
        memcpy(buffer + pos_buffer, &f_value, sizeof(float));
        pos_buffer += sizeof(float);
    }
};

class LEC_CONST_LONG: public LEC_ABSTRACT_VALUE
{
    double value; 

public:
    LEC_CONST_LONG(const long value) : LEC_ABSTRACT_VALUE(L_LCONST)
    {
        this->value = (double) value;
#if DEBUG
        representation = std::to_string(value);
#endif
    }

    bool operator==(const LEC_CONST_LONG& other) const
    {
        return is_same_type(other) && this->value == other.value;
    }

    double get_value() const
    {
        return value;
    }

    short get_binary_length() const
    {
        // 1 byte for type
        return 1 + sizeof(long);
    }

    void append_to_buffer(unsigned char* buffer, int& pos_buffer) const
    {
        // long for backward compatibility with IODE 6.68
        long l_value = (long) value;
        LEC_ABSTRACT::append_to_buffer(buffer, pos_buffer);
        memcpy(buffer + pos_buffer, &l_value, sizeof(long));
        pos_buffer += sizeof(long);
    }
};

// Coefficient (IODE Scalar). Its name is CLEC::v_names[pos_in_clec_names] (see CVAR::pos_in_clec_names).
//
// NOTE: does not inherit from CVAR to save memory (see issue #1381): the lag, the ref and the
//       period of a CVAR are meaningless for a scalar. The binary form is still a full CVAR,
//       with lag = 0, ref = 0 and a default Period
class LEC_COEF: public LEC_ABSTRACT_VALUE
{
public:
    // position of the name of the coefficient in CLEC::v_names
    // NOTE: declared before scl_ptr so that it fits in the padding after the type (24 bytes)
    short pos_in_clec_names = 0;

private:
    std::shared_ptr<Scalar> scl_ptr;

public:
    // pos_in_clec_names: position of the name of the coefficient in CLEC::v_names
    LEC_COEF(const short pos_in_clec_names)
        : LEC_ABSTRACT_VALUE(L_COEF), pos_in_clec_names(pos_in_clec_names)
    {
#if DEBUG
        representation = "coef #" + std::to_string(pos_in_clec_names);
#endif
    }

    // NOTE: two elements are equal only if they belong to CLECs with the same
    //       vector v_names (see CLEC::operator==)
    bool operator==(const LEC_COEF& other) const
    {
        if(!is_same_type(other))
            return false;

        if(this->pos_in_clec_names != other.pos_in_clec_names)
            return false;

        bool this_null = this->scl_ptr.get() == nullptr;
        bool other_null = other.scl_ptr.get() == nullptr;
        if(this_null && other_null)
            return true;
        if(this_null != other_null)
            return false;
        return this->scl_ptr->value == other.scl_ptr->value;
    }

    // NOTE: the warning about a null scl_ptr is given by the caller (CLEC::link()),
    //       which knows the name of the coefficient
    void link(std::shared_ptr<Scalar> scl_ptr)
    {
        this->scl_ptr = scl_ptr;
    }

    bool is_linked() const
    {
        return scl_ptr != nullptr;
    }

    // WARNING: the element must be linked (see is_linked()). CLEC::execute_sub_expression()
    //          checks it and gives a warning with the name of the coefficient otherwise
    double get_value() const
    {
        return scl_ptr->value;
    }

    short get_binary_length() const
    {
        // 1 byte for the type
        return 1 + CVAR::BINARY_LENGTH;
    }

    void append_to_buffer(unsigned char* buffer, int& pos_buffer) const
    {
        LEC_ABSTRACT::append_to_buffer(buffer, pos_buffer);
        CVAR::append_to_buffer(buffer, pos_buffer, pos_in_clec_names, 0, 0, Period());
    }
};

// Variable (IODE Variable). Its name is CLEC::v_names[pos_in_clec_names] (see CVAR::pos_in_clec_names).
class LEC_VAR: public LEC_ABSTRACT_VALUE, public CVAR
{
    std::shared_ptr<Variable> var_ptr;

public:
    // type = L_VAR or L_VART (variable with time)
    // pos_in_clec_names = position of the name of the variable in CLEC::v_names
    // throws std::out_of_range if the year or the step of per does not fit in a short (see CompactPeriod)
    LEC_VAR(const int type, const short pos_in_clec_names, const short lag, const Period& per)
        : LEC_ABSTRACT_VALUE(type)
    {
        if(type != L_VAR && type != L_VART)
            throw std::invalid_argument("Invalid type for LEC_VAR: " + std::to_string(type));
        this->pos_in_clec_names = pos_in_clec_names;
        this->lag = lag;
        this->per = CompactPeriod(per);
#if DEBUG
        representation = "var #" + std::to_string(pos_in_clec_names);
#endif
    }

    // NOTE: two elements are equal only if they belong to CLECs with the same
    //       vector v_names (see CLEC::operator==)
    bool operator==(const LEC_VAR& other) const
    {
        if(!is_same_type(other))
            return false;

        if(this->pos_in_clec_names != other.pos_in_clec_names)
            return false;
        
        if(this->lag != other.lag)
            return false;

        if(this->ref != other.ref) 
            return false;
        
        return this->per == other.per;
    }

    // NOTE: the warning about a null var_ptr is given by the caller (CLEC::link()),
    //       which knows the name of the variable
    void link(std::shared_ptr<Variable>& var_ptr)
    {
        this->var_ptr = var_ptr;
    }

    bool is_linked() const
    {
        return var_ptr != nullptr;
    }

    void check_nb_periods(const int nb_periods)
    {
        if(nb_periods != var_ptr->size())
        {
            std::string msg = "Linking CLEC: size of linked sample ";
            msg += "(" + std::to_string(nb_periods) + ") is different from the size of ";
            msg += "the passed variable (" + std::to_string(var_ptr->size()) + ")";
            kwarning((char*) msg.c_str());
            var_ptr->clear();
        }
    }

    void calculate_ref(const Sample& sample)
    {
        ref = lag;
        if(per.step != 0)
            ref += per.to_period().difference(sample.start_period);
    }

    // WARNING: the element must be linked (see is_linked()). CLEC::execute_sub_expression()
    //          checks it and gives a warning with the name of the variable otherwise
    double get_value(const int t) const
    {
        const Variable& var = *var_ptr;

        int len = (int) ref;
        if(per.year == 0)  
            len += t;
        
        double value = IODE_NAN;
        if(len >= 0 && len < var.size()) 
            value = var[len];

        return value;
    }

    short get_binary_length() const
    {
        // 1 byte for type
        return 1 + CVAR::get_binary_length();
    }

    void append_to_buffer(unsigned char* buffer, int& pos_buffer) const
    {
        LEC_ABSTRACT::append_to_buffer(buffer, pos_buffer);
        CVAR::append_to_buffer(buffer, pos_buffer);
    }
};

class LEC_PERIOD: public LEC_ABSTRACT_VALUE
{
    Period period;
    double value = IODE_NAN;
    short pos_in_sample = 0;    // position of the period in the sample of the linked Variables (set by link())

public:
    LEC_PERIOD(const Period& period) : LEC_ABSTRACT_VALUE(L_PERIOD), period(period)
    {
#if DEBUG
        representation = period.to_string();
#endif
    }

    bool operator==(const LEC_PERIOD& other) const
    {
        if(!is_same_type(other))
            return false;
        
        if(this->period != other.period)
            return false;
        
        return this->value == other.value;
    }

    void link(const Sample& sample)
    {
        pos_in_sample = period.difference(sample.start_period);
        value = (double) pos_in_sample;
    }

    double get_value() const
    {
        return value;
    }

    short get_binary_length() const
    {
        // 1 byte for type + sizeof(period) + sizeof(pos_in_sample)
        return 1 + sizeof(Period) + sizeof(short);
    }

    void append_to_buffer(unsigned char* buffer, int& pos_buffer) const
    {
        LEC_ABSTRACT::append_to_buffer(buffer, pos_buffer);
        memcpy(buffer + pos_buffer, &period, sizeof(Period));
        pos_buffer += sizeof(Period);
        memcpy(buffer + pos_buffer, &pos_in_sample, sizeof(short));
        pos_buffer += sizeof(short);
    }
};
