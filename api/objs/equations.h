#pragma once
#include "api/iode_scr4.h"
#include "scr4/date/s_prodt.h"

#include "api/pch.h"
#include "api/k_super.h"
#include "api/time/period.h"
#include "api/time/sample.h"
#include "api/lec/lec.h"
#include "api/objs/kdb.h"
#include "api/objs/objs.h"
#include "api/objs/scalars.h"
#include "api/objs/variables.h"

/*----------------------- DEFINE ----------------------------*/

inline int B_EQS_INFOS;    // Information detail to print (for equations)
                           //    0: equation only 
                           //    1: equation + comment
                           //    2: equation + comment + estimation results
inline int B_EQS_LEC;      // Specify how to print a LEC expression 
                           //    0 : print the LEC form as is
                           //    1 : replace all scalars by their values
                           //    2 : replaced all scalars by their values + t-tests

/*----------------------- ENUMS ----------------------------*/

enum IodeEquationMethod
{
    EQ_LSQ,
    EQ_ZELLNER,
    EQ_INSTRUMENTAL,
    EQ_GLS,
    EQ_MAX_LIKELIHOOD
};

const static std::vector<std::string> v_eq_methods = 
{ "LSQ", "ZELLNER", "INSTRUMENTAL", "GLS (3SLS)", "MAX_LIKELIHOOD" };


const static int IODE_NB_EQ_METHODS = 5;

enum IodeEquationTest
{
    EQ_CORR,
    EQ_STDEV,
    EQ_MEANY,
    EQ_SSRES,
    EQ_STDERR,
    EQ_STDERRP,
    EQ_FSTAT,
    EQ_R2,
    EQ_R2ADJ,
    EQ_DW,
    EQ_LOGLIK,
};

const static std::vector<std::string> v_eq_tests_names = 
{ 
    "corr", "stdev", "meany", "ssres", "stderr", "stderrp",
    "fstat", "r2", "r2adj", "dw", "loglik"
};

const static std::vector<std::string> v_eq_tests_fullnames = 
{ 
    "Correlation",
    "St dev of residuals",
    "Mean of YOBS",
    "∑ Residuals²",
    "Standard error",
    "Standard error in %",
    "F-stat",
    "R²",
    "R² adjusted",
    "Durbin-Watson",
    "Log Likelihood"
};

const static int IODE_NB_EQ_TESTS = 11;

enum IodeEquationAscii
{
    EQ_ASCII_BLK,
    EQ_ASCII_CMT,
    EQ_ASCII_INSTR,
    EQ_ASCII_METH,
    EQ_ASCII_SMPL,
    EQ_ASCII_LSQ,
    EQ_ASCII_ZEL,
    EQ_ASCII_INF,
    EQ_ASCII_GLS,
    EQ_ASCII_DATE,
    EQ_ASCII_OPEN,
    EQ_ASCII_CLOSE,
    EQ_ASCII_STDEV,
    EQ_ASCII_MEANY,
    EQ_ASCII_SSRES,
    EQ_ASCII_STDERR,
    EQ_ASCII_FSTAT,
    EQ_ASCII_R2,
    EQ_ASCII_R2ADJ,
    EQ_ASCII_DW,
    EQ_ASCII_LOGLIK,
    EQ_ASCII_MAXLIK
};

/*----------------------- STRUCTS ----------------------------*/

// EQ = Equation (struct continaing a LEC equation, its compled form (CLEC), the estimation parameter and tests...)
//
// WARNING about the method property. 
// Before using it, check that the method property value is in the appropriate range: in the very first versions of iode,
// the allowed values for method were 'l', 'z', instead of 0, 1...
struct Equation 
{
    std::string   endo;                     // endogenous variable (= equation name)   
    std::string   lec;                      // LEC form of the equation (LHS := RHS)
    std::shared_ptr<CLEC> clec;             // Compiled equation for the simulation
    char          solved;                   // Indicates if in clec, the equation is solved with respect to its endogenous (e.g.: "ln X := RHS" => "X := exp(RHS)")
    char          method;                   // Estimation method
    Sample        sample;                   // Estimation sample
    std::string   block;                    // List of equations estimated simultaneously
    long          date;                     // Estimation date
    std::array<float, EQS_NBTESTS> tests;   // Estimation tests
    
private:
    std::string   comment;                  // Free comment
    std::string   instruments;              // List of instruments used to modify metric in the estimation process (INSTR method)

public:
    Equation(const std::string& name, const std::string& lec, const IodeEquationMethod method, const std::string& from, 
        const std::string& to, const std::string& comment, const std::string& instruments, const std::string& block, 
        const bool date, const bool utf8=false)
    {
        this->clec = nullptr;
        this->date = 0L;
        this->solved = '\0';
        this->endo = name;

        if(utf8)
        {
            // set this->lec and this->clec in the same time
            set_lec_utf8(lec);
            set_comment_utf8(comment);
            set_instruments_utf8(instruments);
        }
        else
        {
            // set this->lec and this->clec in the same time
            set_lec(lec);
            set_comment(comment);
            set_instruments(instruments); 
        }

        set_method(method);
        set_sample(from, to);
        this->block = block; 
        this->tests.fill(0.0f);
        if(date)
            update_date();
    }

    Equation(const std::string& name, const std::string& lec, const std::string& method, const std::string& from, 
        const std::string& to, const std::string& comment, const std::string& instruments, const std::string& block, 
        const bool date, const bool utf8=false)
    {
        this->clec = nullptr;
        this->date = 0L;
        this->solved = '\0';
        this->endo = name;

        if(utf8)
        {
            // set this->lec and this->clec in the same time
            set_lec_utf8(lec);
            set_comment_utf8(comment);
            set_instruments_utf8(instruments);
        }
        else
        {
            // set this->lec and this->clec in the same time
            set_lec(lec);
            set_comment(comment);
            set_instruments(instruments); 
        }

        set_method(method);
        set_sample(from, to);
        this->block = block; 
        this->tests.fill(0.0f);
        if(date)
            update_date();
    }

    /**
     * Equation read from a binary file (see binary_to_eqs()).
     *
     * @param [in] clec     shared_ptr<CLEC>    compiled form of lec read from the file.
     *                                          If null, lec is compiled.
     * The other parameters are the same as above (OEM encoded, the date is not set).
     */
    Equation(const std::string& name, const std::string& lec, const std::shared_ptr<CLEC>& clec,
        const IodeEquationMethod method, const std::string& from, const std::string& to,
        const std::string& comment, const std::string& instruments, const std::string& block)
    {
        this->clec = nullptr;
        this->date = 0L;
        this->solved = '\0';
        this->endo = name;

        if(clec && !lec.empty())
        {
            // the compiled form is given: lec is not recompiled
            this->lec = lec;
            this->clec = clec;
        }
        else
            set_lec(lec);
        set_comment(comment);
        set_instruments(instruments);

        set_method(method);
        set_sample(from, to);
        this->block = block;
        this->tests.fill(0.0f);
    }

    Equation(const Equation& other)
    {
        this->endo = other.endo;
        this->lec = other.lec;
        if(other.clec)
            this->clec = std::make_shared<CLEC>(*other.clec);
        else
            this->clec = nullptr;
        this->solved = other.solved;
        this->method = other.method;
        if(this->method < 0 || this->method >= IODE_NB_EQ_METHODS)
            this->method = EQ_LSQ;  // Default method is LSQ
        this->sample = other.sample;
        this->comment = other.comment;
        this->block = other.block;
        this->instruments = other.instruments;
        this->date = other.date;
        this->tests = other.tests;
    }

    ~Equation() = default;

    // required to be used in std::map
    Equation& operator=(const Equation& other)
    {
        this->endo = other.endo; 
        this->lec = other.lec;
        this->compile();
        this->solved = other.solved;
        this->method = other.method;
        if(this->method < 0 || this->method >= IODE_NB_EQ_METHODS)
            this->method = EQ_LSQ;  // Default method is LSQ
        this->sample = other.sample;
        this->comment = other.comment;
        this->block = other.block;
        this->instruments = other.instruments;
        this->date = other.date;
        this->tests = other.tests;
        return *this;
    }

    // -- clec --

    bool compile()
    {
        if(this->lec.empty())
        {
            kwarning("LEC expression is empty");
            return false;
        }
        
        try
        {
            std::shared_ptr<CLEC> new_clec = std::make_shared<CLEC>(this->lec, this->endo);
            // update the 'clec' attribute only if the compilation was successful
            this->clec = new_clec;
        }
        catch(const std::exception& e)
        {
            std::string error_msg = "Error compiling LEC expression: " + this->lec + "\n" + e.what();
            kwarning(error_msg.c_str());
            return false;
        }

        return true;
    }

    // -- lec --

    std::string get_lec() const
    {
        return this->lec;
    }

    std::string get_lec_oem() const
    {
        return this->lec;
    }

    std::string get_lec_utf8() const
    {
        return oem_to_utf8(this->lec);
    }

    void set_lec(const std::string& lec)
    {
        if(lec.empty())
            throw std::invalid_argument("Passed LEC expression is empty");
        
        std::string previous_lec = this->lec;
        this->lec = lec;

        // recompile the CLEC form of the equation each time the LEC form is updated
        bool success = this->compile();
        
        // if compilation failed, revert to the previous LEC expression
        if(!success)
            this->lec = previous_lec;
    }

    void set_lec_utf8(const std::string& lec)
    {
        this->set_lec(utf8_to_oem(lec));
    }

    // -- method --

    int get_method_as_int() const
    {
        int m = (int) this->method;
        return (m >= 0 && m < IODE_NB_EQ_METHODS) ? m : 0;
    }

    void set_method(const IodeEquationMethod method)
    {
        this->method = (char) method;
    }

    std::string get_method() const
    {
        int m = (int) this->method;

        if(m >= 0 && m < IODE_NB_EQ_METHODS)
            return v_eq_methods[m];
        else
            // invalid value
            return "";
    }

    void set_method(const std::string& method)
    {
        int m = -1;
        for(int i = 0; i < IODE_NB_EQ_METHODS; i++) 
            if(method == v_eq_methods[i]) m = i;

        if(m < 0)
            throw std::invalid_argument("The equation method '" + method + "' is not valid.\n" + 
                "Accepted methods are: " + join(v_eq_methods, ", "));

        this->method = (char) m;
    }

    // -- sample --

    void set_sample(std::string from = "", std::string to = "")
    {
        if(from.empty() && to.empty())
        {
            this->sample.nb_periods = 0;
            this->sample.start_period.year = 0;
            this->sample.start_period.periodicity = '\0';
            this->sample.start_period.step = 0;
            this->sample.end_period.year = 0;
            this->sample.end_period.periodicity = '\0';
            this->sample.end_period.step = 0;
            return;
        }
         
        if(from.empty() || to.empty())
        {
            std::shared_ptr<Sample> c_vars_sample = global_ws_var->get_sample();
            if(!c_vars_sample || c_vars_sample->nb_periods == 0)
            {
                this->sample.nb_periods = 0;
                this->sample.start_period.year = 0;
                this->sample.start_period.periodicity = '\0';
                this->sample.start_period.step = 0;
                this->sample.end_period.year = 0;
                this->sample.end_period.periodicity = '\0';
                this->sample.end_period.step = 0;
                kwarning("Variables sample not yet set. Set equation sample to 0.");
                return;
            }

            Sample vars_sample(*c_vars_sample);

            if(from.empty()) 
                from = vars_sample.start_period.to_string();

            if(to.empty())   
                to = vars_sample.end_period.to_string();
        }

        Sample new_sample(from, to);
        this->sample.start_period = new_sample.start_period;
        this->sample.end_period = new_sample.end_period;
        this->sample.nb_periods = new_sample.nb_periods;
    }

    // -- comment --

    std::string get_comment() const
    {
        return comment;
    }

    std::string get_comment_oem() const
    {
        return comment;
    }

    std::string get_comment_utf8() const
    {
        return oem_to_utf8(comment);
    }

    void set_comment(const std::string& comment)
    {
        this->comment = comment;
    }

    void set_comment_utf8(const std::string& comment)
    {
        this->comment = utf8_to_oem(comment);
    }

    // -- instruments --

    std::string get_instruments() const
    {
        return instruments;
    }

    std::string get_instruments_oem() const
    {
        return instruments;
    }

    std::string get_instruments_utf8() const
    {
        return oem_to_utf8(instruments);
    }

    void set_instruments(const std::string& instruments)
    {
        this->instruments = instruments;
    }

    void set_instruments_utf8(const std::string& instruments)
    {
        this->instruments = utf8_to_oem(instruments);
    }

    // -- date --

    std::string get_date_as_string(const std::string& date_format = "dd-mm-yyyy") const
    {
        // note: dates are stored as follow: yyyymmdd
        //       for example, "18-06-2024" will be stored as long value 20240618
        // a date <= 0 means no date (empty string)
        if(this->date <= 0)
            return "";
        return long_to_date(this->date, date_format);
    }

    void update_date()
    {
        this->date = current_date_to_long();
    }

    void set_date(const std::string& date, const std::string& date_format = "dd-mm-yyyy")
    {
        // note: dates are stored as follow: yyyymmdd
        // for example, "18-06-2024" will be stored as long value 20240618 
        this->date = SCR_fdate_to_long(to_char_array(date), to_char_array(date_format));
    }

    void reset_date() { date = 0L; }

    // -- tests --

    std::map<std::string, float> get_tests_as_map() const
    {
        std::map<std::string, float> m_tests;
        m_tests["corr"] = this->tests[EQ_CORR];
        m_tests["stdev"] = this->tests[EQ_STDEV];
        m_tests["meany"] = this->tests[EQ_MEANY];
        m_tests["ssres"] = this->tests[EQ_SSRES];
        m_tests["stderr"] = this->tests[EQ_STDERR];
        m_tests["stderrp"] = this->tests[EQ_STDERRP];
        m_tests["fstat"] = this->tests[EQ_FSTAT];
        m_tests["r2"] = this->tests[EQ_R2];
        m_tests["r2adj"] = this->tests[EQ_R2ADJ];
        m_tests["dw"] = this->tests[EQ_DW];
        m_tests["loglik"] = this->tests[EQ_LOGLIK];
        return m_tests;
    }

    float get_test(const IodeEquationTest t) const
    {
        if(t < 0 || t >= EQS_NBTESTS)
            throw std::invalid_argument("get_test: the passed value must be in range [0, " + 
                std::to_string(EQS_NBTESTS-1) + "]");
        return this->tests[t];
    }

    float get_test_stdev() const { return this->tests[EQ_STDEV]; }
    float get_test_meany() const { return this->tests[EQ_MEANY]; }
    float get_test_ssres() const { return this->tests[EQ_SSRES]; }
    float get_test_stderr() const { return this->tests[EQ_STDERR]; }
    float get_test_fstat() const { return this->tests[EQ_FSTAT]; }
    float get_test_r2() const { return this->tests[EQ_R2]; }
    float get_test_r2adj() const { return this->tests[EQ_R2ADJ]; }
    float get_test_dw() const { return this->tests[EQ_DW]; }
    float get_test_loglik() const { return this->tests[EQ_LOGLIK]; }

    void set_test(const IodeEquationTest t, const float value)
    {
        this->tests[t] = value;
    }

    void reset_tests() 
    { 
        this->tests.fill(0.0f); 
    }

    // -- misc --

    std::vector<std::string> get_coefficients_list(const bool create_if_not_exit=true)
    {
        if(!this->clec)
            throw std::runtime_error("Cannot return the list of coefficients.\nClec structure not defined.");

        std::vector<std::string> coeffs = this->clec->get_scalars();

        // create scalars not yet present in the Scalars Database
        if(create_if_not_exit)
        {
            for(const std::string& coeff_name: coeffs)
            {
                // adds a new scalar with values { 0.9, 1.0, IODE_NAN } 
                // to the Scalars Database
                Scalar coeff(0.9, 1.0, IODE_NAN);
                if(!global_ws_scl->contains(coeff_name)) 
                    global_ws_scl->set(coeff_name, coeff);
            }
        }

        return coeffs;
    }

    std::vector<std::string> get_variables_list(const bool create_if_not_exit=true)
    {
        if(!this->clec)
            throw std::runtime_error("Cannot return the list of variables.\nClec structure not defined.");

        std::vector<std::string> vars = this->clec->get_variables();

        // create variables not yet present in the Variables Database
        if(create_if_not_exit)
        {
            std::shared_ptr<Sample> sample = global_ws_var->get_sample();
            if(!sample || sample->nb_periods == 0)
                throw std::runtime_error("Cannot return the list of variables.\nThe global sample is not yet defined.");

            int nb_obs = sample->nb_periods;
            for(const std::string& var_name: vars)
            {
                // adds a new variable with nb_obs IODE_NAN values to the 
                // Variables database
                Variable var(nb_obs, IODE_NAN);
                if (!global_ws_var->contains(var_name)) 
                    global_ws_var->set(var_name, var);
            }
        }

        return vars;
    }

    /**
     * @brief split an equation into its left and right hand sides
     * 
     * @return left and right hand sides
     * 
     * @note It is the same as o_calc_lhs() in dos/o_gr.c but rewritten in C++
     */
    std::pair<std::string, std::string> split_equation()
    {
        std::pair<std::string, std::string> lrhs;

        // same as split_eq()
        size_t pos = this->lec.find(":=");
        // test if := not found -> return
        if(pos == std::string::npos) 
            return lrhs;
        // left hand side
        lrhs.first = this->lec.substr(0, pos);
        lrhs.first = trim(lrhs.first);
        // right hand side
        lrhs.second = this->lec.substr(pos+2);
        lrhs.second = trim(lrhs.second);

        return lrhs;
    }

    bool print_definition() const;

    bool to_binary(char** pack) const;

    // -- operators --

    bool operator==(const Equation& other) const
    {
        if(this->endo != other.endo)
            return false;

        if(this->lec != other.lec)
            return false;

        // recompile the LEC expression of both equations
        std::shared_ptr<CLEC> cl1 = nullptr;
        std::shared_ptr<CLEC> cl2 = nullptr;
        try
        {
            cl1 = std::make_shared<CLEC>(this->lec, this->endo);
            cl2 = std::make_shared<CLEC>(other.lec, this->endo);
        }
        catch(const std::exception&)
        {
            // compilation failed for at least one of the two LEC expressions
            return false;
        }

        bool clec_equal = (*cl1 == *cl2);
        
        if(!clec_equal)
            return false;

        if(this->method != other.method) 
            return false;

        if(this->sample != other.sample) 
            return false;

        if(this->block != other.block) 
            return false;

        if(this->instruments != other.instruments) 
            return false;

        return true;
    }
};

std::shared_ptr<Equation> binary_to_eqs(char* pack, const std::string& name);

// Custom specialization of std::hash can be injected in namespace std.
template<>
struct std::hash<Equation>
{
    std::size_t operator()(const Equation& eq) const noexcept
    {
		std::size_t seed = 0;

        hash_combine<std::string>(seed, eq.endo);
        hash_combine<std::string>(seed, eq.lec);
        hash_combine<char>(seed, eq.method);
        hash_combine<Sample>(seed, eq.sample);
        hash_combine<std::string>(seed, eq.get_comment());
        hash_combine<std::string>(seed, eq.block);
        hash_combine<std::string>(seed, eq.get_instruments());

        return seed;
    }
};

inline std::size_t hash_value(const Equation& equation)
{
    std::hash<Equation> eq_hash;
    return eq_hash(equation);
}


/*----------------------- STRUCTS ----------------------------*/

struct KDBEquations : public KDBTemplate<KDBEquations, Equation>
{
private:
    // Constructors are private - use Create() factory method instead
    // global or standalone database
    KDBEquations(const bool is_global) : KDBTemplate(EQUATIONS, is_global) {}

    // copy constructor
    KDBEquations(const KDBEquations& other): KDBTemplate(other) {}

public:
    /**
     * Factory method to create a managed instance with std::shared_ptr
     * 
     * Usage: auto db = KDB[...]::Create(is_global);
     * 
     * This ensures the instance is managed by shared_ptr, preventing bad_weak_ptr errors
     * when using get_subset() or other methods that rely on std::enable_shared_from_this.
     * 
     * Note: KDB[...] classes should also use KDB[...]::Create(...) for creation.
     * 
     * @param is_global Whether to create a global database (true) or standalone (false)
     * @return          std::shared_ptr<KDB[...]> pointing to the newly created instance
     */
    static std::shared_ptr<KDBEquations> Create(const bool is_global)
    {
        return std::shared_ptr<KDBEquations>(new KDBEquations(is_global));
    }

    std::string get_lec(const std::string& name) const;

    std::string get_lec_utf8(const std::string& name) const
    {
        return oem_to_utf8(this->get_lec(name));
    }

    bool add(const std::string& name, const Equation& eq) override 
    { 
        return KDBTemplate::add(name, eq); 
    }

    void update(const std::string& name, const Equation& eq) override
    {
        KDBTemplate::update(name, eq);
    }

    bool add(const std::string& name, const std::string& lec);
    void update(const std::string& name, const std::string& lec);

    bool load_asc(const std::string& filename) override;
    bool save_asc(const std::string& filename) override;

    char* dde_create_obj_by_name(const std::string& name, int* nc, int* nl) override;

    bool print_obj_def(const std::string& name) override;

    bool scan(const std::string& list_var, const std::string& list_scal) override;

private:
    bool binary_to_obj(const std::string& name, char* pack) override;
    bool obj_to_binary(char** pack, const std::string& name) override;

    char* sub_convert_obj_version(char* npack, const std::string& name, const int vers) override;

    bool grep_obj(const std::string& name, const std::string& pattern, 
        const bool ecase, const bool forms, const bool texts, const char all) const override;
    
    void update_reference_db() override;
};

/*----------------------- GLOBALS ----------------------------*/

using KDBEquationsPtr = std::shared_ptr<KDBEquations>;

// shared_ptr -> automatic memory management
//            -> no need to delete KDB workspaces manually
inline KDBEquationsPtr global_ws_eqs = KDBEquations::Create(true);
inline std::array<KDBEquationsPtr, 5> global_ref_eqs = { nullptr };

/*----------------------- FUNCS ----------------------------*/

inline std::size_t hash_value(KDBEquations const& kdb)
{
    if(kdb.size() == 0)
        return 0;

    std::size_t seed = 0;
    for(const std::string& name : kdb.get_names())
    {
        std::shared_ptr<Equation> eq_ptr = kdb.get_obj_ptr(name);
        hash_combine<std::string>(seed, name);
        hash_combine<Equation>(seed, *eq_ptr);
    }

    return seed;
}

/* k_eqs.c */
int KE_compile(KDBEquations& dbe);
int E_split_eq(char* lec, char** lhs, char** rhs);
int E_dynadj(int method, char* lec, char* c1, char* c2, char** adjlec);
int E_DynamicAdjustment(int method, char** eqs, char* c1, char* c2);
void clec_scan(const KDB& kdb, const std::shared_ptr<CLEC> clec, KDBVariablesPtr exo_ptr, KDBScalarsPtr scal_ptr);
