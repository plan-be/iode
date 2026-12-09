#pragma once
#include "api/pch.h"
#include "api/lec/lec.h"
#include "api/objs/objs.h"
#include "api/objs/lists.h"
#include "api/objs/scalars.h"
#include "api/objs/variables.h"
#include "api/objs/old_structs.h"
#include "api/print/print.h"


/**
 *  Implementation of L_expand()
 *  
 *  @param [in] name 
 *  @return 
 *  
 */
char* L_expand(char* list_name)
{
    if(L_expand_super) 
        return((*L_expand_super)(list_name));
    else 
    {
        if(!global_ws_lst->contains(list_name)) 
            return NULL;
        std::shared_ptr<List> lst_ptr = global_ws_lst->get_obj_ptr(list_name);
        if(!lst_ptr) 
            return NULL;
        return (char*) lst_ptr->c_str();
    }    
}

/**
 *  Prints this LEC expression. Sets the endogenous variable (name) in bold.
 *  
 *  @param [in] name   std::string&  endogenous name   
 *  @param [in] eqlec  std::string&  LEC expression 
 *  @param [in] coefs  int           if 1: replace scalars by their value   
 *                                   if 2: replace scalars by their value and their t-test   
 *  @return            bool          true on success, false on failure
 */
bool CLEC::print_definition(const std::string& name, const std::string& eqlec, const int coefs)
{
    // create a char* array containing a copy of the string eqlec
    int lg = (int) eqlec.size();
    lg = std::max(512, 4 * lg);
    char* c_lec = new char[lg];
    strcpy(c_lec, eqlec.c_str());
    
    // create a copy of this CLEC
    std::shared_ptr<CLEC> clec = std::make_shared<CLEC>(*this);

    char buf[80];
    sprintf(buf, "%cb%s%cB", A2M_ESCCH, name.c_str(), A2M_ESCCH);
    SCR_replace_gnl((unsigned char*) c_lec, (unsigned char*) name.c_str(), 
                    (unsigned char*) buf, (unsigned char*) "_\\");
    
    std::string sname;
    std::string tcoef, ttest;
    std::shared_ptr<Scalar> scl = nullptr;
    for(const auto& sname : clec->v_coeff_names)
    {
        buf[0] = 0;
        if(coefs)
        {
            if(global_ws_scl->contains(sname)) 
            {
                scl = global_ws_scl->get_obj_ptr(sname);
                tcoef = format_double_value(scl->value, 15, tbl_nb_decimals);
                ttest = format_double_value(scl->calculate_t_test(), 15, tbl_nb_decimals);
                if(coefs == 1) 
                    sprintf(buf, "%ci%s%cI", A2M_ESCCH, tcoef.c_str(), A2M_ESCCH);
                if(coefs == 2) 
                    sprintf(buf, "%ci%s(%s)%cI", A2M_ESCCH, tcoef.c_str(), ttest.c_str(), A2M_ESCCH);
            }
        }

        if(buf[0] == 0) 
            sprintf(buf, "%ci%s%cI", A2M_ESCCH, sname.c_str(), A2M_ESCCH);
        SCR_replace_gnl((unsigned char*) c_lec, (unsigned char*) sname.c_str(), 
                        (unsigned char*) buf, (unsigned char*) "_\\");
    };

    for(const auto& sname : clec->v_var_names)
    {
        buf[0] = 0;
        sprintf(buf, "%ci%s%cI", A2M_ESCCH, sname.c_str(), A2M_ESCCH);
        SCR_replace_gnl((unsigned char*) c_lec, (unsigned char*) sname.c_str(), 
                        (unsigned char*) buf, (unsigned char*) "_\\");
    }

    dump_string((char*) " ", c_lec);

    delete[] c_lec;
    return true;
}

short CLEC::calculate_binary_length(const std::vector<ATOMIC_LEC>& expr, const int from, const int to)
{
    if(expr.empty())
        return 0;

    short len = 0;
    for(int i = from; i < to; i++)
    {
        const ATOMIC_LEC& al = expr[i];
        len += std::visit([](auto& arg) { return arg.get_binary_length(); }, al);
    }

    return len;
}

void CLEC::reorder_expression()
{
    // nothing to reorder
    if(this->v_expression.empty())
        return;

    // create a copy of the expression vector to reorder
    std::vector<ATOMIC_LEC> expr;
    expr.swap(this->v_expression);

    // reorder the expression vector to ensure that the arguments of each function 
    // are placed after the function in the vector of atomic LEC elements
    for(ATOMIC_LEC& al : expr)
    {
        if(std::holds_alternative<LEC_OTHER>(al))
        {
            LEC_OTHER& al_other = std::get<LEC_OTHER>(al);
            // end of expression -> stop
            if(al_other.type == L_EOE)
                break;
        }
        
        this->v_expression.push_back(al);

        if(std::holds_alternative<LEC_TFN>(al))
        {
            LEC_TFN& al_tfn = std::get<LEC_TFN>(al);
            al_tfn.binary_length_args = -1;

            // compute the start and end positions of the arguments of the function 
            // NOTE: - 2 because the last element of v_expression is always (should be) 
            //       of type L_EOE (End Of Expression)
            int args_end = (int) this->v_expression.size() - 2;  
            int args_start = find_sub_expr_start(this->v_expression, args_end);
            if(args_start < 0 || args_end < args_start) 
            {
                std::string error_msg = "CLEC constructor: Could not determine the start and end ";
                error_msg += "positions of the arguments of function '" + L_TFN_NAMES[al_tfn.funct_pos()] + "'.";
                throw std::runtime_error(error_msg);
            }
            al_tfn.length_expr = args_end - args_start + 1;
            al_tfn.binary_length_args = this->calculate_binary_length(expr, args_start, args_end + 1);

            // insert current LEC_TFN element before its arguments in the vector
            this->v_expression.pop_back();
            this->v_expression.insert(this->v_expression.begin() + args_start, al);
        }

        if(std::holds_alternative<LEC_MTFN>(al))
        {
            LEC_MTFN& al_mtfn = std::get<LEC_MTFN>(al);

            int nv_args = L_MIN_MTARGS[al_mtfn.funct_pos()];
            al_mtfn.nv_args = (short) nv_args;
            al_mtfn.v_length_expr.fill(0);
            al_mtfn.v_binary_length_args.fill(-1);

            short arg_binary_length;

            // compute the start and end positions of the arguments of the function
            int args_start;
            // NOTE: - 2 because the last element of v_expression is always (should be) 
            //       of type L_EOE (End Of Expression)
            int args_end = (int) this->v_expression.size() - 2;
            // NOTE: the arguments are processed in reverse order (from the last one)
            for(int j = nv_args - 1; j >= 0; j--)
            {
                // compute the start and end positions of the nth sub-expression of the function  
                args_start = find_sub_expr_start(this->v_expression, args_end);
                if(args_start < 0 || args_end < args_start) 
                {
                    std::string error_msg = "CLEC constructor: Could not determine the start and end ";
                    error_msg += "positions of the arguments of function '" + L_MTFN_NAMES[al_mtfn.funct_pos()] + "'.";
                    throw std::runtime_error(error_msg);
                }
                int length_expr = args_end - args_start + 1;
                al_mtfn.v_length_expr[j] = length_expr;
                arg_binary_length = this->calculate_binary_length(expr, args_start, args_end + 1);
                al_mtfn.v_binary_length_args[j] = arg_binary_length;

                args_end = args_start - 1;
            }

            // insert current LEC_MTFN element before its arguments in the vector
            this->v_expression.pop_back();
            this->v_expression.insert(this->v_expression.begin() + args_start, al);
        }
    }
}

/**
 * Serializes a CLEC object.
 *
 * @param [out] pack    (char **)   placeholder for the pointer to the serialized object
 * @return                          true if the serialization succeeded, false otherwise
 */
bool CLEC::to_binary(char** pack) const
{
    int pos_buffer = 0;             // position (in number of bytes) in the buffer
    int pos_expr = 0;               // position in the vector of atomic lec elements
    int allocated_len = 0;          // current allocated size of the buffer (in bytes)
    unsigned char* buffer = NULL;   // buffer to save the "executable" expression (will be copied in the CLEC struct at the end)
    CLEC_6_68* fake_clec = nullptr; // CLEC struct (IODE version 6.68 -> for backward compatibility)

    // In IODE 6.68, each argument of a multi-time function (LEC_MTFN) is preceded by its
    // length in bytes (short): [type | nb_args | nvargs | total length (short) |
    // length arg 1 (short) | arg 1 | length arg 2 (short) | arg 2 ...].
    // args_lengths[i] = lengths to write before the element i of v_expression
    std::map<int, std::vector<short>> args_lengths;

    for(const ATOMIC_LEC& al : this->v_expression)
    {
        // end of expression -> stop
        if(std::holds_alternative<LEC_OTHER>(al) && std::get<LEC_OTHER>(al).type == L_EOE)
            break;

        // lengths of the arguments of a multi-time function starting at this element
        std::vector<short> lengths_to_write;
        auto it_lengths = args_lengths.find(pos_expr);
        if(it_lengths != args_lengths.end())
            lengths_to_write = it_lengths->second;

        // if the current size of the buffer is not sufficient to save the next element,
        // reallocate it by chunks of 512 bytes
        int needed_len = (int) (lengths_to_write.size() * sizeof(short));
        needed_len += std::visit([](auto& arg) { return (int) arg.get_binary_length(); }, al);
        while(pos_buffer + needed_len + 30 >= allocated_len)
        {
            // NOTE: realloc(nullptr, size) behaves like malloc(size)
            unsigned char* new_buffer = (unsigned char*) realloc(buffer, allocated_len + 512);
            if(new_buffer == nullptr)
            {
                free(buffer);
                std::string error_msg = "CLEC::to_binary(): could not allocate memory to serialize ";
                error_msg += "the LEC expression" + lec_in_message() + ".";
                kwarning((char*) error_msg.c_str());
                return false;
            }
            buffer = new_buffer;
            // fill the newly allocated bytes with nulls (as SW_nrealloc did)
            memset(buffer + allocated_len, 0, 512);
            allocated_len += 512;
        }

        for(const short arg_len : lengths_to_write)
        {
            memcpy(buffer + pos_buffer, &arg_len, sizeof(short));
            pos_buffer += sizeof(short);
        }

        // for each variant type -> save the executable representation of the atomic lec in the buffer
        // and update the position in the buffer
        std::visit([&buffer, &pos_buffer](auto& arg) { arg.append_to_buffer(buffer, pos_buffer); }, al);

        // multi-time function: its arguments follow it in v_expression
        // -> the length of each argument will be written before its first element
        if(std::holds_alternative<LEC_MTFN>(al))
        {
            const LEC_MTFN& al_mtfn = std::get<LEC_MTFN>(al);
            int arg_start = pos_expr + 1;
            for(int j = 0; j < al_mtfn.nv_args; j++)
            {
                args_lengths[arg_start].push_back(al_mtfn.v_binary_length_args[j]);
                arg_start += al_mtfn.v_length_expr[j];
            }
        }

        pos_expr++;
    }

    long exec_lg = (long) pos_buffer;
    if(exec_lg == 0)
    {
        free(buffer);
        std::string error_msg = "CLEC constructor: Could not compile the LEC expression";
        error_msg += lec_in_message() + ".";
        kwarning((char*) error_msg.c_str());
        return false;
    }
    
    // NOTE: In binary files, compiled LEC are stored as a single memory block. 
    //       This is the old C idiom called the "struct hack". 
    //       C99 later made it official as the flexible array member ( LNAME lnames[]; ).
    //       In binary files, a CLEC_6_68 object will be saved as as:
    //       [ tot_lg | exec_lg | nb_names | dupendo | pad | lnames[0] ... lnames[nb_names-1] | exec bytecode (exec_lg bytes) ]
    //       <------------------------------------------- tot_lg bytes ------------------------------------------------------->

    int nb_names = (int) v_names.size();
    long tot_lg = sizeof(CLEC_6_68) + (nb_names - 1) * sizeof(LNAME) + exec_lg;
    // Allocates tot_lg bytes and fills them with nulls.
    // NOTE: the memory returned by operator new[] is suitably aligned
    //       for any fundamental type, hence for CLEC_6_68.
    char* fake_clec_bytes = new char[tot_lg];
    memset(fake_clec_bytes, 0, tot_lg);
    fake_clec = reinterpret_cast<CLEC_6_68*>(fake_clec_bytes);
    fake_clec->dupendo = this->duplicated_endo ? 1 : 0;
    fake_clec->tot_lg  = tot_lg;
    fake_clec->exec_lg  = exec_lg;
    // copy the coefficients and variables names
    fake_clec->nb_names = nb_names;
    LNAME* _names_ = fake_clec->lnames;
    for(int i = 0; i < nb_names; i++)
        strcpy(_names_[i].name, v_names[i].c_str());
    // copy the buffer
    char* tmp = (char*) fake_clec;
    memcpy(tmp + tot_lg - exec_lg, buffer, exec_lg);
    free(buffer);

    // Serializing
    *pack = (char*) P_add(*pack, (char*) fake_clec_bytes, fake_clec->tot_lg);

    delete[] fake_clec_bytes;
    return true;
}

/**
 * Reads the atomic LEC elements stored in the bytes [from, to) of the executable part
 * of a serialized CLEC (see CLEC::to_binary()) and appends them to v_expression.
 * The arguments of the time functions are read recursively.
 *
 * @param [in]      exec            const unsigned char*        executable part of the serialized CLEC
 * @param [in]      from            int                         first byte to read
 * @param [in]      to              int                         last byte to read + 1
 * @param [in]      names           const vector<string>&       names of the scalars and variables
 * @param [in, out] v_expression    vector<ATOMIC_LEC>&         vector receiving the elements
 * @return                          int                         number of elements appended
 * @throw  std::runtime_error if the bytes are inconsistent
 */
static int binary_to_atomic_lecs(const unsigned char* exec, const int from, const int to,
    const std::vector<std::string>& names, std::vector<ATOMIC_LEC>& v_expression)
{
    auto throw_error = [](const std::string& msg)
    {
        throw std::runtime_error("binary_to_clec(): invalid compiled LEC expression: " + msg);
    };

    int pos = from;
    // copies size bytes at the current position to dest and moves the current position
    auto read_bytes = [&](void* dest, const int size)
    {
        if(pos + size > to)
            throw_error("unexpected end of the expression at byte " + std::to_string(pos));
        memcpy(dest, exec + pos, size);
        pos += size;
    };
    auto read_byte = [&]() -> int
    {
        unsigned char c;
        read_bytes(&c, 1);
        return (int) c;
    };
    auto read_short = [&]() -> short
    {
        short s;
        read_bytes(&s, sizeof(short));
        return s;
    };

    int nb_elements = 0;
    while(pos < to)
    {
        int type = read_byte();
        nb_elements++;

        // scalars and variables
        if(type == L_COEF || type == L_VAR || type == L_VART)
        {
            CVAR cvar;
            cvar.pos_in_clec_names = read_short();
            cvar.lag = read_short();
            cvar.ref = read_short();
            read_short();       // pad: unused (see CVAR)
            Period per;
            read_bytes(&per, sizeof(Period));
            // NOTE: the period of a variable is stored in compact form in the element (see CompactPeriod).
            //       The period of a scalar is ignored (see LEC_COEF)
            if(type != L_COEF)
            {
                if(!CompactPeriod::fits(per))
                    throw_error("year " + std::to_string(per.year) + " or step " + std::to_string(per.step) +
                                " of the period of a variable out of range");
                cvar.per = CompactPeriod(per);
            }
            // NOTE: the element only keeps the position of its name in names (CLEC::v_names)
            if(cvar.pos_in_clec_names < 0 || cvar.pos_in_clec_names >= (short) names.size())
                throw_error("position " + std::to_string(cvar.pos_in_clec_names) + " of a scalar or variable " +
                            "name out of range (" + std::to_string(names.size()) + " names)");

            if(type == L_COEF)
            {
                // NOTE: lag, ref and per are meaningless for a scalar (see LEC_COEF)
                v_expression.push_back(LEC_COEF(cvar.pos_in_clec_names));
            }
            else
            {
                LEC_VAR al_var(type, cvar.pos_in_clec_names, cvar.lag, per);
                static_cast<CVAR&>(al_var) = cvar;
                v_expression.push_back(std::move(al_var));
            }
            continue;
        }

        switch(type)
        {
            case L_PERIOD:
            {
                Period period;
                read_bytes(&period, sizeof(Period));
                // position of the period in the sample (pos_in_sample): set by link()
                read_short();
                v_expression.push_back(LEC_PERIOD(period));
                continue;
            }
            case L_DCONST:
            {
                float f_value;
                read_bytes(&f_value, sizeof(float));
                // NOTE: the LEC compiler also rounds the real constants to float precision:
                //       the value is the same as in the compiled CLEC
                v_expression.push_back(LEC_CONST_REAL((double) f_value));
                continue;
            }
            case L_LCONST:
            {
                long l_value;
                read_bytes(&l_value, sizeof(long));
                v_expression.push_back(LEC_CONST_LONG(l_value));
                continue;
            }
            // other elements saved in the binary form (the parentheses L_OPENP
            // and L_CLOSEP and the end of expression L_EOE are not saved)
            case L_OPENB:
            case L_CLOSEB:
            case L_COMMA:
            case L_OCPAR:
            case L_COLON:
                v_expression.push_back(LEC_OTHER(type));
                continue;
            default:
                break;
        }

        if(is_op(type))
        {
            v_expression.push_back(LEC_OP(type));
            continue;
        }

        if(is_val(type))
        {
            v_expression.push_back(LEC_VAL_FN(type));
            continue;
        }

        if(is_fn(type))
        {
            int nb_args = read_byte();
            v_expression.push_back(LEC_FN(type, nb_args));
            continue;
        }

        // time function: [type | nb_args | length of the argument (short) | argument]
        if(is_tfn(type))
        {
            int nb_args = read_byte();
            short binary_length_args = read_short();
            if(binary_length_args <= 0 || pos + binary_length_args > to)
                throw_error("invalid length " + std::to_string(binary_length_args) +
                            " of the argument of the function '" + L_TFN_NAMES[type - L_TFN] + "'");

            // the argument follows the function in v_expression
            size_t index = v_expression.size();
            v_expression.push_back(LEC_TFN(type, nb_args));
            int length_expr = binary_to_atomic_lecs(exec, pos, pos + binary_length_args, names, v_expression);
            pos += binary_length_args;
            nb_elements += length_expr;

            LEC_TFN& al_tfn = std::get<LEC_TFN>(v_expression[index]);
            al_tfn.length_expr = length_expr;
            al_tfn.binary_length_args = binary_length_args;
            continue;
        }

        // multi-time function: [type | nb_args | nvargs | total length (short) |
        //                       length arg 1 (short) | arg 1 | length arg 2 (short) | arg 2 ...]
        // NOTE: is_mtfn() has no upper bound
        if(is_mtfn(type) && type - L_MTFN < (int) L_MTFN_NAMES.size())
        {
            const std::string& fn_name = L_MTFN_NAMES[type - L_MTFN];
            int nb_args = read_byte();
            int nv_args = read_byte();
            short tot_len_args = read_short();
            if(nv_args != L_MIN_MTARGS[type - L_MTFN])
                throw_error("invalid number of arguments " + std::to_string(nv_args) +
                            " of the function '" + fn_name + "'");
            if(tot_len_args <= 0 || pos + tot_len_args > to)
                throw_error("invalid length " + std::to_string(tot_len_args) +
                            " of the arguments of the function '" + fn_name + "'");
            int end_args = pos + tot_len_args;

            // the arguments follow the function in v_expression
            size_t index = v_expression.size();
            v_expression.push_back(LEC_MTFN(type, nb_args, nv_args));
            // NOTE: v_expression may be reallocated by the recursive calls below: the lengths
            //       are stored in the element after reading the arguments
            std::array<int, LEC_MTFN_MAX_NV_ARGS> v_length_expr;
            std::array<short, LEC_MTFN_MAX_NV_ARGS> v_binary_length_args;
            for(int j = 0; j < nv_args; j++)
            {
                short arg_len = read_short();
                if(arg_len <= 0 || pos + arg_len > end_args)
                    throw_error("invalid length " + std::to_string(arg_len) + " of the argument " +
                                std::to_string(j + 1) + " of the function '" + fn_name + "'");
                int length_expr = binary_to_atomic_lecs(exec, pos, pos + arg_len, names, v_expression);
                pos += arg_len;
                nb_elements += length_expr;
                v_length_expr[j] = length_expr;
                v_binary_length_args[j] = arg_len;
            }
            if(pos != end_args)
                throw_error("the lengths of the arguments of the function '" + fn_name +
                            "' do not match their total length");

            LEC_MTFN& al_mtfn = std::get<LEC_MTFN>(v_expression[index]);
            for(int j = 0; j < nv_args; j++)
            {
                al_mtfn.v_length_expr[j] = v_length_expr[j];
                al_mtfn.v_binary_length_args[j] = v_binary_length_args[j];
            }
            continue;
        }

        throw_error("unknown type " + std::to_string(type) + " of element at byte " + std::to_string(pos - 1));
    }

    return nb_elements;
}

std::shared_ptr<CLEC> binary_to_clec(char* pack, const long max_len)
{
    if(pack == nullptr)
        throw std::invalid_argument("binary_to_clec(): the compiled LEC expression is null");

    // NOTE: sizeof(CLEC_6_68) includes one LNAME: an expression without any name
    //       (e.g. "1") is shorter
    if(max_len >= 0 && max_len < (long) offsetof(CLEC_6_68, lnames))
        throw std::runtime_error("binary_to_clec(): invalid compiled LEC expression: only " +
                                 std::to_string(max_len) + " bytes");

    // NOTE: the header is read with memcpy because pack may not be aligned for CLEC_6_68
    //       [ tot_lg | exec_lg | nb_names | dupendo | pad | lnames[0] ... lnames[nb_names-1] | exec bytecode (exec_lg bytes) ]
    long tot_lg;
    long exec_lg;
    short nb_names;
    char dupendo;
    memcpy(&tot_lg, pack + offsetof(CLEC_6_68, tot_lg), sizeof(long));
    memcpy(&exec_lg, pack + offsetof(CLEC_6_68, exec_lg), sizeof(long));
    memcpy(&nb_names, pack + offsetof(CLEC_6_68, nb_names), sizeof(short));
    memcpy(&dupendo, pack + offsetof(CLEC_6_68, dupendo), sizeof(char));

    // same formula as in CLEC::to_binary()
    long expected_tot_lg = (long) sizeof(CLEC_6_68) + (nb_names - 1) * (long) sizeof(LNAME) + exec_lg;
    if(nb_names < 0 || exec_lg <= 0 || tot_lg != expected_tot_lg || (max_len >= 0 && tot_lg > max_len))
    {
        std::string error_msg = "binary_to_clec(): invalid compiled LEC expression: total length ";
        error_msg += std::to_string(tot_lg) + ", length of the executable expression " + std::to_string(exec_lg);
        error_msg += ", number of names " + std::to_string(nb_names);
        if(max_len >= 0)
            error_msg += ", available bytes " + std::to_string(max_len);
        throw std::runtime_error(error_msg);
    }

    std::shared_ptr<CLEC> clec(new CLEC());
    clec->duplicated_endo = dupendo != 0;

    // names of the scalars and variables
    clec->v_names.reserve(nb_names);
    for(int i = 0; i < nb_names; i++)
    {
        const char* name = pack + offsetof(CLEC_6_68, lnames) + i * sizeof(LNAME) + offsetof(LNAME, name);
        clec->v_names.push_back(std::string(name, strnlen(name, sizeof(LNAME::name))));
    }

    // executable expression
    const unsigned char* exec = (const unsigned char*) pack + tot_lg - exec_lg;
    binary_to_atomic_lecs(exec, 0, (int) exec_lg, clec->v_names, clec->v_expression);

    // names of the scalars and of the variables in order of appearance
    // NOTE: v_names contains the names in order of first appearance
    //       (see add_coef_or_var_name() and SLEC::merge_names())
    //       The kind of each name is flagged at its position in v_names: the attribute pos_in_clec_names
    //       of the LEC_COEF and LEC_VAR elements (checked by binary_to_atomic_lecs())
    std::vector<char> used_as_coeff(nb_names, 0);
    std::vector<char> used_as_var(nb_names, 0);
    for(const ATOMIC_LEC& al : clec->v_expression)
    {
        if(std::holds_alternative<LEC_COEF>(al))
            used_as_coeff[std::get<LEC_COEF>(al).pos_in_clec_names] = 1;
        else if(std::holds_alternative<LEC_VAR>(al))
            used_as_var[std::get<LEC_VAR>(al).pos_in_clec_names] = 1;
    }
    for(int i = 0; i < nb_names; i++)
    {
        const std::string& name = clec->v_names[i];
        bool is_coeff = used_as_coeff[i] != 0;
        bool is_var = used_as_var[i] != 0;
        // a name not used by the expression, e.g. the endogenous variable of an equation
        // which has been inverted ("ln A := B" -> "exp(B)"): same rule as the tokenizer
        if(!is_coeff && !is_var)
        {
            if(is_coefficient(name))
                is_coeff = true;
            else
                is_var = true;
        }
        if(is_coeff)
            clec->v_coeff_names.push_back(name);
        if(is_var)
            clec->v_var_names.push_back(name);
    }

    return clec;
}

std::shared_ptr<CLEC> read_saved_clec(char* pack, const long len, const std::string& lec)
{
    // IODE 7.0.6 to 7.0.10 saved an empty element
    if(pack == nullptr || len <= 0)
        return nullptr;

    std::shared_ptr<CLEC> clec;
    try
    {
        clec = binary_to_clec(pack, len);
    }
    catch(const std::exception&)
    {
        return nullptr;
    }

    // IODE 7.0.11 saved the multi-time functions without the length of each argument
    for(const ATOMIC_LEC& al : clec->v_expression)
        if(std::holds_alternative<LEC_MTFN>(al))
            return nullptr;

#if DEBUG
    clec->lec = lec;
#else
    (void) lec;
#endif
    return clec;
}


/**
 * @brief Construct a new CLEC object
 *
 * @param lec           std::string&  LEC expression to compile
 * @param side_of_eq    bool          if true, the LEC expression is the left or right side of an equation
 */
CLEC::CLEC(const std::string& lec, const bool side_of_eq) : AbstractCLEC()
{
#if DEBUG
    this->lec = lec;
#endif

    // rough upper estimate of the number of atomic elements to limit reallocations
    // (without over-allocating: the CLEC objects are kept in memory).
    // NOTE: parse() clears v_expression, which keeps its capacity
    this->v_expression.reserve(lec.size() / 3 + 4);

    if(parser.open_string((char*) lec.c_str()) != 0) 
        throw std::runtime_error("Error opening LEC string");

    // NOTE: the parser stream (L_YY) is global -> it must be closed even if the
    //       compilation fails, otherwise it is leaked and left open
    try
    {
        if(parse(side_of_eq) != 0)
            throw std::runtime_error("Error computing LEC expression " + lec);

        // NOTE: the attribute pos_in_clec_names of the coefficients and variables (position of their
        //       name in v_names) has been set by parse() (see add_coef_or_var_name())
        if(!side_of_eq)
            reorder_expression();
    }
    catch(...)
    {
        parser.close();
        throw;
    }

    parser.close();
}

/**
 * Compiles a LEC equation and tries to analytically solve the equation with respect to endo.
 * 
 * Generates a CLEC form with the result and set clec->duplicated_endo to 1 if the
 * generated form is of the form "0 := LHS - RHS")
*/
CLEC::CLEC(const std::string& eq, const std::string& endo) : AbstractCLEC()
{
#if DEBUG
    this->lec = eq;
#endif
    this->duplicated_endo = false;
    
    SLEC slec(eq, endo);
    slec.invert_equation(this->duplicated_endo, *this);
    slec.merge_names(*this);
    if(L_errno != 0) 
    {
        this->v_expression.clear();
        std::string error_msg = "Equation: cannot invert LEC expression '" + eq + "'\n";
        error_msg += "with respect to endogenous variable '" + endo + "' -> " + L_error();
        throw std::runtime_error(error_msg);
    }

    // NOTE: the attribute pos_in_clec_names of the coefficients and variables refers to the table of
    //       names shared by both sides of the equation (see SLEC::share_names_between_sides()),
    //       which merge_names() has copied to this->v_names
    reorder_expression();
}
