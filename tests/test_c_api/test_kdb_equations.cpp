#include "pch.h"


class KDBEquationsTest : public TestAbstract, public ::testing::Test
{
protected:
    std::array<float, EQS_NBTESTS> tests = { 1.0f, 0.0042699f, 0.00818467f, 5.19945e-05f, 0.0019271461f, 
                                             23.545813f, 32.2732f, 0.82176137f, 0.79629868f, 2.3293459f, 83.8075f };

    void SetUp() override
    {
        global_ws_eqs->load(str_input_test_dir + "fun.ae");
    }

    void TearDown() override 
    {
        global_ws_eqs->clear();
    }
};


TEST_F(KDBEquationsTest, Load)
{
    auto kdb_ptr = KDBEquations::KDBEquations::Create(false);
    kdb_ptr->load(str_input_test_dir + prefix_filename + "fun.eqs");
    EXPECT_EQ(kdb_ptr->size(), 274);
}

static std::string remove_newlines(std::string text)
{
    std::erase(text, '\n');
    return text;
}

// Checks that the equations of kdb_loaded (loaded from a binary file) have the same LEC
// and give the same results as the equations of global_ws_eqs (compiled from the LEC text).
// Returns the number of equations whose compiled form was read from the file
// (no parentheses in v_expression, see binary_to_clec()).
static int check_loaded_equations(KDBEquationsPtr kdb_loaded)
{
    int nb_read = 0;
    int nb_periods = global_ws_var->get_sample()->nb_periods;
    for(const std::string& name : global_ws_eqs->get_names())
    {
        SCOPED_TRACE("Equation " + name);
        std::shared_ptr<Equation> expected = global_ws_eqs->get_obj_ptr(name);
        std::shared_ptr<Equation> loaded = kdb_loaded->get_obj_ptr(name);
        // NOTE: the LEC texts of the test data files may differ by their line breaks
        EXPECT_EQ(remove_newlines(loaded->lec), remove_newlines(expected->lec));
        if(!loaded->clec || !expected->clec)
        {
            ADD_FAILURE() << "no compiled form";
            continue;
        }
#if DEBUG
        EXPECT_EQ(loaded->clec->lec, loaded->lec);
#endif
        EXPECT_EQ(loaded->clec->duplicated_endo, expected->clec->duplicated_endo);
        EXPECT_EQ(loaded->clec->get_variables(), expected->clec->get_variables());
        EXPECT_EQ(loaded->clec->get_scalars(), expected->clec->get_scalars());
        if(loaded->clec->v_expression.size() < expected->clec->v_expression.size())
            nb_read++;

        CLEC cl_loaded(*loaded->clec);
        CLEC cl_expected(*expected->clec);
        if(cl_loaded.link(global_ws_var, global_ws_scl) != 0 || cl_expected.link(global_ws_var, global_ws_scl) != 0)
        {
            ADD_FAILURE() << "cannot link";
            continue;
        }
        for(int t = 0; t < nb_periods; t++)
        {
            double expected_value = cl_expected.execute(t);
            double value = cl_loaded.execute(t);
            if(IODE_IS_A_NUMBER(expected_value))
                EXPECT_DOUBLE_EQ(value, expected_value) << "t = " << t;
            else
                EXPECT_FALSE(IODE_IS_A_NUMBER(value)) << "t = " << t;
        }
    }
    return nb_read;
}

TEST_F(KDBEquationsTest, LoadCompiledForm)
{
    global_ws_var->load(str_input_test_dir + "fun.av");
    global_ws_scl->load(str_input_test_dir + "fun.as");

    // the compiled form saved in the binary file is read instead of compiling the LEC text
    std::string filename = str_output_test_dir + "fun_compiled_form.eqs";
    global_ws_eqs->save(filename);
    auto kdb_ptr = KDBEquations::Create(false);
    kdb_ptr->load(filename);
    ASSERT_EQ(kdb_ptr->size(), global_ws_eqs->size());
    int nb_read = check_loaded_equations(kdb_ptr);
    EXPECT_GT(nb_read, 0);

    // binary file of the test data (written by an older version of IODE)
    auto kdb_data = KDBEquations::Create(false);
    kdb_data->load(str_input_test_dir + prefix_filename + "fun.eqs");
    ASSERT_EQ(kdb_data->size(), global_ws_eqs->size());
    check_loaded_equations(kdb_data);

    global_ws_var->clear();
    global_ws_scl->clear();
}

TEST_F(KDBEquationsTest, LoadAsciiMissingString)
{
    std::string filename = str_output_test_dir + "missing_string.ae";
    auto kdb_ptr = KDBEquations::Create(false);

    // a keyword BLOCK, COMMENT or INSTRUMENTS without string (crashed before)
    for(const std::string& keyword : { "BLOCK", "COMMENT", "INSTRUMENTS" })
    {
        {
            std::ofstream out(filename);
            out << "ACAF {\n  \"ACAF := 1\"\n  " << keyword << "\n}\n";
        }
        EXPECT_FALSE(kdb_ptr->load_asc(filename)) << keyword;
    }

    // missing LEC string
    {
        std::ofstream out(filename);
        out << "ACAF { BLOCK \"ACAF\" }\n";
    }
    EXPECT_FALSE(kdb_ptr->load_asc(filename));

    // valid file
    {
        std::ofstream out(filename);
        out << "ACAF {\n  \"ACAF := 1\"\n  BLOCK \"ACAF\"\n  COMMENT \"comment\"\n}\n";
    }
    EXPECT_TRUE(kdb_ptr->load_asc(filename));
    EXPECT_EQ(kdb_ptr->size(), 1);
    EXPECT_EQ(kdb_ptr->get_lec_utf8("ACAF"), "ACAF := 1");
}

TEST_F(KDBEquationsTest, Subset)
{
    std::string pattern = "A*";
    std::string lec = global_ws_eqs->get_lec_utf8("ACAF");
    std::string new_lec = "(ACAF/VAF[-1]) :=acaf2*GOSF[-1]+\nacaf4*(TIME=1995)";

    // GLOBAL KDB
    EXPECT_EQ(global_ws_eqs->size(), 274);
    EXPECT_TRUE(global_ws_eqs->is_global_database());
    std::set<std::string> names = global_ws_eqs->filter_names(pattern);

    // DEEP COPY SUBSET
    KDBEquationsPtr kdb_subset_deep_copy = global_ws_eqs->get_subset(pattern, true);
    EXPECT_EQ(kdb_subset_deep_copy->size(), names.size());
    EXPECT_TRUE(kdb_subset_deep_copy->is_detached_database());
    kdb_subset_deep_copy->update("ACAF", new_lec);
    EXPECT_EQ(global_ws_eqs->get_lec_utf8("ACAF"), lec);
    EXPECT_EQ(kdb_subset_deep_copy->get_lec_utf8("ACAF"), new_lec);

    // SHALLOW COPY SUBSET
    KDBEquationsPtr kdb_subset_shallow_copy = global_ws_eqs->get_subset(pattern, false);
    EXPECT_EQ(kdb_subset_shallow_copy->size(), names.size());
    EXPECT_TRUE(kdb_subset_shallow_copy->is_subset_database());
    kdb_subset_shallow_copy->update("ACAF", new_lec);
    EXPECT_EQ(global_ws_eqs->get_lec_utf8("ACAF"), new_lec);
    EXPECT_EQ(kdb_subset_shallow_copy->get_lec_utf8("ACAF"), new_lec);
}

TEST_F(KDBEquationsTest, Save)
{
    // save in binary format
    global_ws_eqs->save(str_output_test_dir + "fun.eqs");

    // save in ascii format
    global_ws_eqs->save(str_output_test_dir + "fun.ae");
    compare_files(str_output_test_dir + "fun.ae", str_input_test_dir + "fun.ae");
}

TEST_F(KDBEquationsTest, GetLec)
{
    std::string expected_lec = "(ACAF/VAF[-1]) :=acaf1+acaf2*GOSF[-1]+\nacaf4*(TIME=1995)";
    EXPECT_EQ(global_ws_eqs->get_lec_utf8("ACAF"), expected_lec);
}

TEST_F(KDBEquationsTest, Get)
{
    std::shared_ptr<Equation> eq_ptr;
    std::string expected_lec;

    eq_ptr = global_ws_eqs->get_and_check_obj_ptr("ACAF");
    EXPECT_EQ(eq_ptr->lec, "(ACAF/VAF[-1]) :=acaf1+acaf2*GOSF[-1]+\nacaf4*(TIME=1995)");
    EXPECT_EQ(eq_ptr->get_date_as_string(), "12-06-1998");
    EXPECT_EQ(eq_ptr->sample.to_string(), "1980Y1:1996Y1");
    EXPECT_EQ(eq_ptr->get_method(), "LSQ");

    eq_ptr = global_ws_eqs->get_and_check_obj_ptr("BVY");
    EXPECT_EQ(eq_ptr->lec, "BVY:=YN+YK");
    EXPECT_EQ(eq_ptr->get_date_as_string(), "");
    EXPECT_EQ(eq_ptr->sample.to_string(), ":");
    EXPECT_EQ(eq_ptr->get_method(), "LSQ");

    eq_ptr = global_ws_eqs->get_and_check_obj_ptr("W");
    expected_lec = "dln (W/WO) := dln ZJ +gamma1*dln PROD + gamma_ *ln ((NATY-UY)/NATY)[-1]+gamma2\n";
    expected_lec += "+gamma3*(- ln(WCF/(PAF_*WO))[-1]+gamma4*ln (WMIN/ZJ)\n";
    expected_lec += "+gamma5*ln PROD[-1])+(XW)+XWC";
    EXPECT_EQ(eq_ptr->lec, expected_lec);
    EXPECT_EQ(eq_ptr->get_method(), "LSQ");
    EXPECT_EQ(eq_ptr->sample.to_string(), "1975Y1:1997Y1");
    EXPECT_EQ(eq_ptr->get_comment_utf8(), "");
    EXPECT_EQ(eq_ptr->get_instruments_utf8(), "");
    EXPECT_EQ(eq_ptr->block, "W");
    EXPECT_EQ(eq_ptr->get_date_as_string(), "");

    // other
    eq_ptr = global_ws_eqs->get_and_check_obj_ptr("DTH1");
    EXPECT_EQ(eq_ptr->endo, "DTH1");
    EXPECT_EQ(eq_ptr->lec, "DTH1:=DTH1C");
    EXPECT_EQ(eq_ptr->solved, 0);
    EXPECT_EQ(eq_ptr->method, EQ_LSQ);
    EXPECT_EQ(eq_ptr->sample.to_string(), ":");
    EXPECT_EQ(eq_ptr->get_comment_utf8(), "");
    EXPECT_EQ(eq_ptr->block, "DTH1");
    EXPECT_EQ(eq_ptr->get_instruments_utf8(), "");

    // with non-ASCII characters
    eq_ptr = global_ws_eqs->get_and_check_obj_ptr("COEFON");
    expected_lec = "COEFON :=(ITON/(VBBP_P-VAG-VAH))[1990Y1]\n";
    expected_lec += "/* Coëfficiënt voor berekening indirecte\n"; 
    expected_lec += "belastingen in constante prijzen */";
    EXPECT_EQ(eq_ptr->get_lec_utf8(), expected_lec);
}

TEST_F(KDBEquationsTest, GetNames)
{
    std::set<std::string> expected_names;
    for (int i=0; i < global_ws_eqs->size(); i++) 
        expected_names.insert(global_ws_eqs->get_name(i));
    std::set<std::string> names = global_ws_eqs->get_names();
    EXPECT_EQ(names, expected_names);
}

TEST_F(KDBEquationsTest, CreateRemove)
{
// disable this test function in case AddressSanitizer is activated because 
// it crashes on Windows Server 2019 (Github container)
#if !(defined _MSC_VER && defined __SANITIZE_ADDRESS__)
    std::string name = "ACAF";
    global_ws_eqs->remove(name);
    EXPECT_THROW(global_ws_eqs->get(name), std::invalid_argument);

    std::string lec = "(ACAF/VAF[-1]) :=acaf1+acaf2*GOSF[-1]+\nacaf4*(TIME=1995)";
    std::string method = "LSQ";
    std::string from = "1980Y1";
    std::string to = "1996Y1";
    std::string comment = "Equation comment";
    std::string block = "ACAF";
    std::string instruments = "Equation instruments";
    bool date = true;

    Equation eq(name, lec, method, from, to, comment, instruments, block, date);
    global_ws_eqs->add(name, eq);
#endif
}

TEST_F(KDBEquationsTest, Update)
{
    std::string name = "ACAF";
    std::string new_lec = "(ACAF/VAF[-1]) :=acaf2*GOSF[-1]+\nacaf4*(TIME=1995)";

    global_ws_eqs->update(name, new_lec);
    EXPECT_EQ(global_ws_eqs->get_lec_utf8(name), new_lec);
}

TEST_F(KDBEquationsTest, Filter)
{
    std::string pattern = "A*;$ENVI;*_";
    std::set<std::string> expected_names;
    KDBEquationsPtr kdb_subset;

    global_ws_lst->load(str_input_test_dir + "fun.al");
    EXPECT_TRUE(global_ws_lst->contains("ENVI"));
    EXPECT_EQ(global_ws_lst->get("ENVI"), "EX;PWMAB;PWMS;PWXAB;PWXS;QWXAB;QWXS;POIL;NATY;TFPFHP_");

    std::set<std::string> all_names;
    for (int p = 0; p < global_ws_eqs->size(); p++) 
        all_names.insert(global_ws_eqs->get_name(p));

    int nb_total_equations = global_ws_eqs->size();
    // A*
    for (const std::string& name : all_names) 
        if (name.front() == 'A') 
            expected_names.insert(name);
    // $ENVI
    std::vector<std::string> expanded_list = global_ws_lst->expand_lists("$ENVI");
    expected_names.insert(expanded_list.begin(), expanded_list.end());
    // *_
    for (const std::string& name : all_names) 
        if (name.back() == '_') 
            expected_names.insert(name);

    // create a subset (shallow copy)
    kdb_subset = global_ws_eqs->get_subset(pattern, false);
    EXPECT_EQ(kdb_subset->size(), expected_names.size());
    EXPECT_EQ(kdb_subset->get_names(), expected_names);

    // modify an element of the subset and check if the 
    // corresponding element of the global KDB also changes
    std::string name = "ACAF";
    std::string modified_lec = "(ACAF/VAF[-1]) :=acaf2*GOSF[-1]+\nacaf4*(TIME=1995)";
    kdb_subset->update(name, modified_lec);
    EXPECT_EQ(kdb_subset->get_lec_utf8(name), modified_lec);
    EXPECT_EQ(global_ws_eqs->get_lec_utf8(name), modified_lec);

    // delete an element from the subset and check if it has also 
    // been deleted from the global KDB
    kdb_subset->remove(name);
    EXPECT_FALSE(kdb_subset->contains(name));
    EXPECT_FALSE(global_ws_eqs->contains(name));

    // modify an element of the subset and check if it has also 
    // been added to the global KDB
    std::string lec = "(ACAF/VAF[-1]) :=acaf1+acaf2*GOSF[-1]+\nacaf4*(TIME=1995)";
    std::string method = "LSQ";
    std::string from = "1980Y1";
    std::string to = "1996Y1";
    std::string comment = "Equation comment";
    std::string block = "ACAF";
    std::string instruments = "Equation instruments";
    bool date = true;
    Equation eq(name, lec, method, from, to, comment, instruments, block, date);
    kdb_subset->add(name, eq);
    EXPECT_EQ(kdb_subset->get_lec_utf8(name), lec);
    EXPECT_EQ(global_ws_eqs->get_lec_utf8(name), lec);

    // try to add an element to the subset which is already present 
    // in the global KDB
    EXPECT_THROW(kdb_subset->add("BQY", eq), std::invalid_argument);

    // delete subset
    kdb_subset->clear();
    EXPECT_EQ(global_ws_eqs->size(), nb_total_equations);
    EXPECT_EQ(global_ws_eqs->get_lec_utf8(name), lec);

    // wrong pattern
    pattern = "anjfks";
    EXPECT_THROW(global_ws_eqs->get_subset(pattern, false), std::runtime_error);

    // pattern with wrong upper/lower case
    pattern = "a*;gosh_;Paf_;PC_";
    expected_names.clear();
    expected_names = {"ACAF", "ACAG", "AOUC", "GOSH_", "PAF_", "PC_"};
    kdb_subset = global_ws_eqs->get_subset(pattern, false);
    EXPECT_EQ(kdb_subset->size(), expected_names.size());
    EXPECT_EQ(kdb_subset->get_names(), expected_names);
    kdb_subset->clear();
}

TEST_F(KDBEquationsTest, DeepCopy)
{
    std::string pattern = "A*;$ENVI;*_";
    std::set<std::string> expected_names;
    KDBEquationsPtr kdb_subset;

    global_ws_lst->load(str_input_test_dir + "fun.al");
    EXPECT_TRUE(global_ws_lst->contains("ENVI"));
    EXPECT_EQ(global_ws_lst->get("ENVI"), "EX;PWMAB;PWMS;PWXAB;PWXS;QWXAB;QWXS;POIL;NATY;TFPFHP_");

    std::set<std::string> all_names;
    for (int p = 0; p < global_ws_eqs->size(); p++) 
        all_names.insert(global_ws_eqs->get_name(p));

    int nb_total_equations = global_ws_eqs->size();
    // A*
    for (const std::string& name : all_names) 
        if (name.front() == 'A') expected_names.insert(name);
    // $ENVI
    std::vector<std::string> expanded_list = global_ws_lst->expand_lists("$ENVI");
    expected_names.insert(expanded_list.begin(), expanded_list.end());
    // *_
    for (const std::string& name : all_names) 
        if (name.back() == '_') 
            expected_names.insert(name);

    // create a subset (deep copy)
    kdb_subset = global_ws_eqs->get_subset(pattern, true);
    EXPECT_EQ(kdb_subset->size(), expected_names.size());
    EXPECT_EQ(kdb_subset->get_names(), expected_names);

    // modify an element of the subset and check if the 
    // corresponding element of the global KDB didn't changed
    std::string name = "ACAF";
    std::string lec = global_ws_eqs->get_lec_utf8(name);
    std::string modified_lec = "(ACAF/VAF[-1]) :=acaf2*GOSF[-1]+\nacaf4*(TIME=1995)";
    kdb_subset->update(name, modified_lec);
    EXPECT_EQ(kdb_subset->get_lec_utf8(name), modified_lec);
    EXPECT_EQ(global_ws_eqs->get_lec_utf8(name), lec);

    // delete an element from the subset and check if it has not 
    // been deleted from the global KDB
    name = "ACAG";
    kdb_subset->remove(name);
    EXPECT_FALSE(kdb_subset->contains(name));
    EXPECT_TRUE(global_ws_eqs->contains(name));

    // delete subset
    kdb_subset->clear();
    EXPECT_EQ(global_ws_eqs->size(), nb_total_equations);
}

TEST_F(KDBEquationsTest, CopyFrom)
{
    std::string pattern = "A* *_";
    std::string filename = str_input_test_dir + prefix_filename + "fun.eqs";
    int expected_nb_comments = global_ws_eqs->size();
    std::set<std::string> v_expected_names;

    // Copy entire file
    global_ws_eqs->clear();
    global_ws_eqs->copy_from(filename, "*");
    EXPECT_EQ(global_ws_eqs->size(), expected_nb_comments); 

    // copy subset
    v_expected_names = global_ws_eqs->filter_names(pattern);
    global_ws_eqs->clear();
    global_ws_eqs->copy_from(filename, pattern);
    EXPECT_EQ(global_ws_eqs->size(), v_expected_names.size());  
    EXPECT_EQ(global_ws_eqs->get_names(), v_expected_names);  
}

TEST_F(KDBEquationsTest, Merge)
{
    std::string pattern = "A*";

    // create deep copies kdb
    KDBEquationsPtr kdb0 = global_ws_eqs->get_subset(pattern, true);
    KDBEquationsPtr kdb1 = global_ws_eqs->get_subset(pattern, true);
    KDBEquationsPtr kdb_to_merge = global_ws_eqs->get_subset(pattern, true);

    // add an element to the KDB to be merged
    std::string new_name = "ACAF2";
    std::string new_lec = "(ACAF2/VAF[-1]) :=acaf1+acaf2*GOSF[-1]+\nacaf4*(TIME=1995)";
    std::string method = "LSQ";
    std::string from = "1980Y1";
    std::string to = "1996Y1";
    std::string comment = "Equation comment";
    std::string block = "ACAF";
    std::string instruments = "Equation instruments";
    bool date = true;
    Equation new_eq(new_name, new_lec, method, from, to, comment, instruments, block, date);
    kdb_to_merge->add(new_name, new_eq);

    // modify an existing element of the KDB to be merge
    std::string name = "ACAF";
    std::string unmodified_lec = kdb_to_merge->get_lec_utf8(name);
    std::string modified_lec = "(ACAF/VAF[-1]) :=acaf2*GOSF[-1]+\nacaf4*(TIME=1995)";
    kdb_to_merge->update(name, modified_lec);

    // merge (overwrite)
    kdb0->merge(kdb_to_merge, true, false);
    // a) check kdb0 contains new item of KDB to be merged
    EXPECT_TRUE(kdb0->contains(new_name));
    EXPECT_EQ(kdb0->get_lec_utf8(new_name), new_lec);
    // b) check already existing item has been overwritten
    EXPECT_EQ(kdb0->get_lec_utf8(name), modified_lec); 

    // merge (NOT overwrite)
    kdb1->merge(kdb_to_merge, false, false);
    // b) check already existing item has NOT been overwritten
    EXPECT_EQ(kdb1->get_lec_utf8(name), unmodified_lec);
}

TEST_F(KDBEquationsTest, Search)
{
    std::string eqs_name = "ACAG";
    std::vector<std::string> objs_list;

    global_ws_cmt->load(str_input_test_dir + "fun.ac");
    global_ws_idt->load(str_input_test_dir + "fun.ai");
    global_ws_lst->load(str_input_test_dir + "fun.al");
    global_ws_scl->load(str_input_test_dir + "fun.as");
    global_ws_tbl->load(str_input_test_dir + "fun.at");
    global_ws_var->load(str_input_test_dir + "fun.av");

    std::vector<std::string> expected_cmts = { eqs_name };
    objs_list = global_ws_cmt->search(eqs_name);
    EXPECT_EQ(objs_list, expected_cmts);

    std::vector<std::string> expected_eqs = { eqs_name, "FLG" };
    objs_list = global_ws_eqs->search(eqs_name);
    EXPECT_EQ(objs_list, expected_eqs);

    objs_list = global_ws_idt->search(eqs_name);
    EXPECT_EQ(objs_list.size(), 0);

    std::vector<std::string> expected_lts = { "COPY0", "ENDO0", "TOTAL0", "_RES" };
    objs_list = global_ws_lst->search(eqs_name);
    EXPECT_EQ(objs_list, expected_lts);

    objs_list = global_ws_scl->search(eqs_name);
    EXPECT_EQ(objs_list.size(), 0);

    std::vector<std::string> expected_tbl = { "GFR", "GFRLEVEL" };
    objs_list = global_ws_tbl->search(eqs_name);
    EXPECT_EQ(objs_list, expected_tbl);

    std::vector<std::string> expected_vars = { eqs_name };
    objs_list = global_ws_var->search(eqs_name);
    EXPECT_EQ(objs_list, expected_vars);
}

TEST_F(KDBEquationsTest, Hash)
{
    std::size_t hash_val = hash_value(*global_ws_eqs);

    // modify an entry
    Equation eq = global_ws_eqs->get("ACAF");
    std::string lec = eq.lec;
    eq.set_lec_utf8("(ACAF/VAF[-1]) :=acaf2*GOSF[-1]+\nacaf4*(TIME=1995)");
    global_ws_eqs->update("ACAF", eq);
    std::size_t hash_val_modified = hash_value(*global_ws_eqs);
    EXPECT_NE(hash_val, hash_val_modified);
    // restore original entry
    eq.set_lec_utf8(lec);
    global_ws_eqs->update("ACAF", eq);
    Equation eq_restored = global_ws_eqs->get("ACAF");
    EXPECT_EQ(eq_restored, eq);
    std::size_t hash_val_restored = hash_value(*global_ws_eqs);
    EXPECT_EQ(hash_val, hash_val_restored);

    // remove an entry
    Equation eq_removed = global_ws_eqs->get("ACAG");
    global_ws_eqs->remove("ACAG");
    hash_val_modified = hash_value(*global_ws_eqs);
    EXPECT_NE(hash_val, hash_val_modified);
    // restore original entry
    global_ws_eqs->add("ACAG", eq_removed);
    hash_val_restored = hash_value(*global_ws_eqs);
    EXPECT_EQ(hash_val, hash_val_restored);

    // add an entry
    lec = "TEST := 0";
    std::string method = "LSQ";
    std::string from = "1980Y1";
    std::string to = "1996Y1";
    std::string comment = "Equation comment";
    std::string block = "TEST";
    std::string instruments = "Equation instruments";
    bool date = true;
    Equation new_eq("TEST", lec, method, from, to, comment, instruments, block, date);
    global_ws_eqs->add("TEST", new_eq);
    hash_val_modified = hash_value(*global_ws_eqs);
    EXPECT_NE(hash_val, hash_val_modified);  
     
    // remove the entry
    global_ws_eqs->remove("TEST");
    hash_val_restored = hash_value(*global_ws_eqs);
    EXPECT_EQ(hash_val, hash_val_restored);
}
