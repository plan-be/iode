#include "pch.h"


class KDBGlobalTest : public TestAbstract, public ::testing::Test 
{
protected:
    void SetUp() override
    {
        global_ws_eqs->load(str_input_test_dir + "fun.ae");
        global_ws_lst->load(str_input_test_dir + "fun.al");
    }

    // void TearDown() override {}
};


TEST_F(KDBGlobalTest, Filter)
{
    std::set<std::string> list_names;
    std::set<std::string> expected_list_names;

    std::set<std::string> all_names;
    for (int p = 0; p < global_ws_eqs->size(); p++) all_names.insert(global_ws_eqs->get_name(p));

    // simple patterns
    list_names = global_ws_eqs->filter_names("A*");
    expected_list_names.clear();
    for (const std::string& name : all_names) 
        if (name.front() == 'A') 
            expected_list_names.insert(name);
    EXPECT_EQ(list_names, expected_list_names);

    list_names = global_ws_eqs->filter_names("*_");
    expected_list_names.clear();
    for (const std::string& name : all_names) 
        if (name.back() == '_') 
            expected_list_names.insert(name);
    EXPECT_EQ(list_names, expected_list_names);

    // list
    std::string list = "$ENVI";
    list_names = global_ws_eqs->filter_names(list);
    expected_list_names.clear();
    std::vector<std::string> expanded_list = global_ws_lst->expand_lists(list);
    expected_list_names.insert(expanded_list.begin(), expanded_list.end());
    EXPECT_EQ(list_names, expected_list_names);

    // complex pattern
    list_names = global_ws_eqs->filter_names("A*;" + list + ";*_");
    expected_list_names.clear();
    for (const std::string& name : all_names) 
        if (name.front() == 'A') 
            expected_list_names.insert(name);
    expected_list_names.insert(expanded_list.begin(), expanded_list.end());
    for (const std::string& name : all_names)   
        if (name.back() == '_') 
            expected_list_names.insert(name);
    EXPECT_EQ(list_names, expected_list_names);

    // pattern containing a name that does not exist in the global workspace
    // -> name is skipped by default (must_exist = true)
    list_names = global_ws_eqs->filter_names("A*;DO_NOT_EXIST");
    expected_list_names.clear();
    for (const std::string& name : all_names) 
        if (name.front() == 'A') 
            expected_list_names.insert(name);
    EXPECT_EQ(list_names, expected_list_names);

    // must_exist = false
    list_names = global_ws_eqs->filter_names("A*;DO_NOT_EXIST", false);
    expected_list_names.insert("DO_NOT_EXIST");
    EXPECT_EQ(list_names, expected_list_names);
}

TEST_F(KDBGlobalTest, LowToHigh)
{
    std::string varfile = str_input_test_dir + "fun.av";

    // Set the sample for the variable WS
    global_ws_var->set_sample("2010Q1", "2020Q4");
    
    // Linear interpolation / stock
    low_to_high(LTOH_STOCK, 'L', varfile, "ACAF");
    EXPECT_TRUE(global_ws_var->contains("ACAF"));
    EXPECT_DOUBLE_EQ(round(global_ws_var->get_var("ACAF", "2014Q3") * 1e6) / 1e6, -79.729132);
    
    // Linear interpolation / flow
    low_to_high(LTOH_FLOW, 'L', varfile, "ACAG");
    EXPECT_TRUE(global_ws_var->contains("ACAG"));
    EXPECT_DOUBLE_EQ(round(global_ws_var->get_var("ACAG", "2014Q3") * 1e6) / 1e6, 8.105075);
        
    // Cubic Splines / stock
    low_to_high(LTOH_STOCK, 'C', varfile, "ACAF");
    EXPECT_DOUBLE_EQ(round(global_ws_var->get_var("ACAF", "2012Q3") * 1e6) / 1e6, -52.805666 );
    
    // Cubic splines / flow
    low_to_high(LTOH_FLOW, 'C', varfile, "ACAG");
    EXPECT_DOUBLE_EQ(round(global_ws_var->get_var("ACAG", "2012Q3") * 1e6) / 1e6, 7.613577);
    
    // Step / stock
    low_to_high(LTOH_STOCK, 'S', varfile, "ACAF");
    EXPECT_DOUBLE_EQ(round(global_ws_var->get_var("ACAF", "2014Q3") * 1e6) / 1e6, -83.340625);
    
    // Step / flow
    low_to_high(LTOH_FLOW, 'S', varfile, "ACAG");
    EXPECT_DOUBLE_EQ(round(global_ws_var->get_var("ACAG", "2014Q3") * 1e6) / 1e6, 8.105075);
}

TEST_F(KDBGlobalTest, HighToLow)
{
    std::string varfile = str_input_test_dir + "fun_q.var";

    // Set the sample for the variable WS
    global_ws_var->set_sample("2000Y1", "2020Y1");
    
    // Last Obs
    high_to_low(HTOL_LAST, varfile, "ACAF");
    EXPECT_TRUE(global_ws_var->contains("ACAF"));
    EXPECT_DOUBLE_EQ(round(global_ws_var->get_var("ACAF", "2014Y1") * 1e6) / 1e6, -83.340625);
    
    // Mean
    high_to_low(HTOL_MEAN, varfile, "ACAG");
    EXPECT_TRUE(global_ws_var->contains("ACAG"));
    EXPECT_DOUBLE_EQ(round(global_ws_var->get_var("ACAG", "2014Y1") * 1e6) / 1e6, 8.105075);
        
    // Sum
    high_to_low(HTOL_SUM, varfile, "AOUC");
    EXPECT_TRUE(global_ws_var->contains("AOUC"));
    EXPECT_DOUBLE_EQ(round(global_ws_var->get_var("AOUC", "2014Y1") * 1e6) / 1e6, 1.423714);
}

// load only some objects (KDB::load_binary(filename, objs)) from compressed binary files
TEST_F(KDBGlobalTest, LoadBinaryCompressedSubset)
{
    std::vector<std::string> all_names;
    std::vector<std::string> objs;
    std::string filename;

    // first, middle and last names (in the order of the file)
    auto pick_names = [](const std::set<std::string>& names) {
        std::vector<std::string> v(names.begin(), names.end());
        return std::vector<std::string>{ v.front(), v[v.size() / 2], v.back() };
    };

    // comments
    global_ws_cmt->load(str_input_test_dir + "fun.cmt");
    objs = pick_names(global_ws_cmt->get_names());
    std::vector<std::string> expected_cmts;
    for(const std::string& name : objs)
        expected_cmts.push_back(global_ws_cmt->get(name));
    filename = str_output_test_dir + "fun_subset_cmp.cmt";
    EXPECT_TRUE(global_ws_cmt->save(filename, true));
    global_ws_cmt->clear();
    EXPECT_TRUE(global_ws_cmt->load_binary(filename, objs));
    EXPECT_EQ(global_ws_cmt->size(), objs.size());
    for(size_t i = 0; i < objs.size(); i++)
        EXPECT_EQ(global_ws_cmt->get(objs[i]), expected_cmts[i]);

    // equations
    objs = pick_names(global_ws_eqs->get_names());
    std::vector<std::string> expected_lecs;
    for(const std::string& name : objs)
        expected_lecs.push_back(global_ws_eqs->get_and_check_obj_ptr(name)->lec);
    filename = str_output_test_dir + "fun_subset_cmp.eqs";
    EXPECT_TRUE(global_ws_eqs->save(filename, true));
    global_ws_eqs->clear();
    EXPECT_TRUE(global_ws_eqs->load_binary(filename, objs));
    EXPECT_EQ(global_ws_eqs->size(), objs.size());
    for(size_t i = 0; i < objs.size(); i++)
        EXPECT_EQ(global_ws_eqs->get_and_check_obj_ptr(objs[i])->lec, expected_lecs[i]);

    // variables
    global_ws_var->load(str_input_test_dir + "fun.var");
    objs = pick_names(global_ws_var->get_names());
    int nb_periods = global_ws_var->get_nb_periods();
    std::vector<std::vector<double>> expected_values;
    for(const std::string& name : objs)
    {
        std::vector<double> values;
        for(int t = 0; t < nb_periods; t++)
            values.push_back(global_ws_var->get_var(name, t));
        expected_values.push_back(values);
    }
    filename = str_output_test_dir + "fun_subset_cmp.var";
    EXPECT_TRUE(global_ws_var->save(filename, true));
    global_ws_var->clear();
    EXPECT_TRUE(global_ws_var->load_binary(filename, objs));
    EXPECT_EQ(global_ws_var->size(), objs.size());
    EXPECT_EQ(global_ws_var->get_nb_periods(), nb_periods);
    for(size_t i = 0; i < objs.size(); i++)
        for(int t = 0; t < nb_periods; t++)
            EXPECT_DOUBLE_EQ(global_ws_var->get_var(objs[i], t), expected_values[i][t]);

    global_ws_cmt->clear();
    global_ws_var->clear();
}
