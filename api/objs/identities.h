#pragma once
#include "api/pch.h"
#include "api/objs/objs.h"
#include "api/objs/kdb.h"
#include "api/objs/variables.h"
#include "api/lec/lec.h"    


/*----------------------- STRUCTS ----------------------------*/

// Identity (struct with the identity LEC formula and the compiled CLEC structure)
class Identity
{
    std::string lec;                // LEC expression (may not be an equation)
    std::shared_ptr<CLEC> clec;     // Compiled version of LEC

public:
    Identity(const std::string& lec, const bool utf8=false)
    {
        if(utf8)
            set_lec_utf8(lec);
        else
            set_lec(lec);
    }

    /**
     * Identity read from a binary file (see KDBIdentities::binary_to_obj()).
     *
     * @param [in] lec      std::string&        LEC expression (OEM encoded)
     * @param [in] clec     shared_ptr<CLEC>    compiled form of lec read from the file.
     *                                          If null, lec is compiled.
     */
    Identity(const std::string& lec, const std::shared_ptr<CLEC>& clec)
    {
        if(clec)
        {
            // the compiled form is given: lec is not recompiled
            this->lec = lec;
            this->clec = clec;
        }
        else
            set_lec(lec);
    }

    Identity(const Identity& other)
    {
        set_lec(other.lec);
    }

    ~Identity() = default;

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
        try
        {
            // compile the LEC expression
            this->clec = std::make_shared<CLEC>(lec);
        }
        catch(const std::exception& e)
        {
            std::string error_msg = "Identity::set_lec(): cannot create CLEC: " + std::string(e.what());
            kwarning(error_msg.c_str());
            this->clec = nullptr;
            this->lec = "";
            return;
        }

        this->lec = lec;
    }

    void set_lec_utf8(const std::string& lec) 
    {
        this->set_lec(utf8_to_oem(lec));
    }

    std::shared_ptr<CLEC> get_compiled_lec()
    {
        try
        {
            // recompile the LEC expression
            this->clec = std::make_shared<CLEC>(lec);
        }
        catch(const std::exception& e)
        {
            std::string error_msg = "Identity::get_compiled_lec(): cannot create CLEC: " + std::string(e.what());
            kwarning(error_msg.c_str());
            this->clec = nullptr;
        }

        return this->clec;
    }

    bool to_binary(char** pack) const;

    // required to be used in std::map
    Identity& operator=(const Identity& other)
    {
        set_lec(other.lec);
        return *this;
    }

    bool operator==(const Identity& other) const
    {
        if(this->lec != other.lec)
            return false;

        // recompile the LEC expression of both identities 
        std::shared_ptr<CLEC> cl1 = nullptr;
        std::shared_ptr<CLEC> cl2 = nullptr;
        try
        {
            cl1 = std::make_shared<CLEC>(this->lec);
            cl2 = std::make_shared<CLEC>(other.lec);
        }
        catch(const std::exception&)
        {
            // compilation failed for at least one of the two LEC expressions
            return false;
        }
        
        return *cl1 == *cl2;
    }

    std::vector<std::string> get_coefficients_list(const bool create_if_not_exit=true);
    std::vector<std::string> get_variables_list(const bool create_if_not_exit=true);
};

/*----------------------- STRUCTS ----------------------------*/

struct KDBIdentities : public KDBTemplate<KDBIdentities, Identity>
{
private:
    std::set<std::string> idt_exec_loaded_vars;
    std::set<std::string> idt_exec_loaded_scls;
    std::vector<std::string> v_var_files;
    std::vector<std::string> v_scl_files;

private:
    // Constructors are private - use Create() factory method instead
    // global or standalone database
    KDBIdentities(const bool is_global) : KDBTemplate(IDENTITIES, is_global) {}

    // copy constructor
    KDBIdentities(const KDBIdentities& other) : KDBTemplate(other) 
    {
        // copying v_scl_files and v_var_files to the new instance
        this->v_scl_files = other.v_scl_files;
        this->v_var_files = other.v_var_files;
    }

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
    static std::shared_ptr<KDBIdentities> Create(const bool is_global)
    {
        return std::shared_ptr<KDBIdentities>(new KDBIdentities(is_global));
    }

    // destructor
    ~KDBIdentities() {}

    std::shared_ptr<KDBIdentities> initialize_subset(const std::shared_ptr<KDBIdentities> true_parent, const bool copy) override
    {
        std::shared_ptr<KDBIdentities> subset_ptr = KDBTemplate::initialize_subset(true_parent, copy);
        
        // copying v_scl_files and v_var_files to the subset
        subset_ptr->v_scl_files = this->v_scl_files;
        subset_ptr->v_var_files = this->v_var_files;
        
        return subset_ptr;
    }

    bool add(const std::string& name, const Identity& idt) override 
    { 
        return KDBTemplate::add(name, idt); 
    }

    void update(const std::string& name, const Identity& idt) override
    {
        KDBTemplate::update(name, idt);
    }

    bool add(const std::string& name, const std::string& lec, const bool utf8);
    void update(const std::string& name, const std::string& lec, const bool utf8);

    std::string get_lec(const std::string& name) const;

    std::string get_lec_utf8(const std::string& name) const
    {
        return oem_to_utf8(this->get_lec(name));
    }

    bool execute_identities(const Period& from, const Period& to, const std::string& identities_list ="", 
                            const std::string& var_files = "", const std::string& scalar_files = "", const bool trace = false);

    bool execute_identities(const std::string& from, const std::string& to, const std::string& identities_list = "", 
                            const std::string& var_files = "", const std::string& scalar_files = "", const bool trace = false);

    bool load_asc(const std::string& filename) override;
    bool save_asc(const std::string& filename) override;

    char* dde_create_obj_by_name(const std::string& name, int* nc, int* nl) override;

    bool print_obj_def(const std::string& name) override;

    bool scan(const std::string& list_var, const std::string& list_scal) override;

    void set_scl_files(const std::string& arg);
    void set_var_files(const std::string& arg);
    void clear_files();

    KDBVariablesPtr exec(KDBVariablesPtr dbv_ptr, KDBScalarsPtr dbs_ptr, Sample* in_smpl);

private:
    bool binary_to_obj(const std::string& name, char* pack) override;
    bool obj_to_binary(char** pack, const std::string& name) override;

    char* sub_convert_obj_version(char* npack, const std::string& name, const int vers) override;

    bool grep_obj(const std::string& name, const std::string& pattern, 
        const bool ecase, const bool forms, const bool texts, const char all) const override;
    
    void update_reference_db() override;

    // Helper methods for identity execution (moved from k_exec_idt.cpp)
    int strcmp_helper(const char *pa, const char *pb);
    int wrapper_strcmp(const void *pa, const void *pb);
    
    KDBVariablesPtr series_list() const;
    KDBScalarsPtr scalar_list() const;
    int quick_extract(KDBVariablesPtr dbv_ptr) const;
    std::vector<std::string> reorder() const;
    
    int read_vars_db(KDBVariablesPtr dbv_ptr, KDBVariablesPtr dbv_tmp, const std::string& source_name);
    int read_vars_file(KDBVariablesPtr dbv_ptr, const std::string& file);
    int read_vars(KDBVariablesPtr dbv_ptr, KDBVariablesPtr dbv_ws);
    
    int read_scls_db(KDBScalarsPtr& dbs_ptr, const KDBScalarsPtr dbs_tmp, const std::string& source_name);
    int read_scls_file(KDBScalarsPtr dbs_ptr, const std::string& file);
    int read_scls(KDBScalarsPtr& dbs_ptr, const KDBScalarsPtr dbs_ws);
    
    int execute(KDBVariablesPtr dbv_ptr, KDBScalarsPtr dbs_ptr, 
        std::vector<std::string> v_order, const std::shared_ptr<Sample> smpl) const;
};

/*----------------------- GLOBALS ----------------------------*/

using KDBIdentitiesPtr = std::shared_ptr<KDBIdentities>;

// shared_ptr -> automatic memory management
//            -> no need to delete KDB workspaces manually
inline KDBIdentitiesPtr global_ws_idt = KDBIdentities::Create(true);
inline std::array<KDBIdentitiesPtr, 5> global_ref_idt = { nullptr };

/*----------------------- FUNCTIONS ----------------------------*/

inline std::size_t hash_value(KDBIdentities const& kdb)
{
    if(kdb.size() == 0)
        return 0;

    std::string lec;
    std::size_t seed = 0;
    for(const std::string& name : kdb.get_names())
    {
        hash_combine<std::string>(seed, name);  
        std::shared_ptr<Identity> idt_ptr = kdb.get_obj_ptr(name);
        lec = idt_ptr->get_lec();
        hash_combine<std::string>(seed, lec);
    }
    return seed;
}
