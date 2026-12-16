#include "pch.h"
#include "api/io/import.h"

#include <fstream>


class ImportTest : public TestAbstract, public ::testing::Test
{
protected:
    std::string write_input(const std::string& name, const std::string& content)
    {
        std::string filename = str_output_test_dir + name;
        std::ofstream out(filename, std::ios::binary);
        out << content;
        return filename;
    }

    // calls IMP_RuleImport() (it modifies its char* arguments)
    int import(int type, const std::string& input, const std::string& output, int fmt,
               const std::string& from = "2000Y1", const std::string& to = "2002Y1", int lang = 0)
    {
        std::vector<char> c_in(input.begin(), input.end()); c_in.push_back(0);
        std::vector<char> c_out(output.begin(), output.end()); c_out.push_back(0);
        std::vector<char> c_from(from.begin(), from.end()); c_from.push_back(0);
        std::vector<char> c_to(to.begin(), to.end()); c_to.push_back(0);
        char trace[1] = "";
        char rule[1] = "";
        return IMP_RuleImport(type, trace, rule, c_out.data(), c_in.data(),
                              c_from.data(), c_to.data(), fmt, lang);
    }

    KDBVariablesPtr import_vars(const std::string& name, const std::string& content, int fmt,
                                const std::string& from = "2000Y1", const std::string& to = "2002Y1")
    {
        std::string input = write_input(name, content);
        std::string output = str_output_test_dir + name + ".var";
        std::filesystem::remove(output);
        if(import(VARIABLES, input, output, fmt, from, to) != 0)
            return nullptr;
        KDBVariablesPtr kdb = KDBVariables::Create(false);
        if(!kdb->load(output))
            return nullptr;
        return kdb;
    }

    KDBCommentsPtr import_cmts(const std::string& name, const std::string& content, int fmt,
                               int lang = 0)
    {
        std::string input = write_input(name, content);
        std::string output = str_output_test_dir + name + ".cmt";
        std::filesystem::remove(output);
        if(import(COMMENTS, input, output, fmt, "", "", lang) != 0)
            return nullptr;
        KDBCommentsPtr kdb = KDBComments::Create(false);
        if(!kdb->load(output))
            return nullptr;
        return kdb;
    }

    void expect_values(KDBVariablesPtr kdb, const std::string& name, const std::vector<double>& values)
    {
        ASSERT_TRUE(kdb->contains(name)) << name;
        for(int t = 0; t < (int) values.size(); t++)
        {
            double value = kdb->get_var(name, t);
            if(IODE_IS_A_NUMBER(values[t]))
                EXPECT_DOUBLE_EQ(value, values[t]) << name << "[" << t << "]";
            else
                EXPECT_FALSE(IODE_IS_A_NUMBER(value)) << name << "[" << t << "]";
        }
    }
};


TEST_F(ImportTest, ASCII)
{
    KDBVariablesPtr kdb = import_vars("import.av",
        "sample 2000Y1 2002Y1\nA 1 2 3\nB na 2 -3.5\nna\nC 1.5e2 - 4 /\nDATE 7 8 9 10\n", IMPORT_ASCII);
    ASSERT_NE(kdb, nullptr);
    EXPECT_EQ(kdb->size(), 4);
    expect_values(kdb, "A", { 1., 2., 3. });
    expect_values(kdb, "B", { IODE_NAN, 2., -3.5 });
    expect_values(kdb, "C", { 150., -4., IODE_NAN });
    expect_values(kdb, "DATE", { 7., 8., 9. });

    // no sample: error (crashed before)
    EXPECT_EQ(import_vars("import_nosample.av", "A 1 2 3\n", IMPORT_ASCII), nullptr);

    KDBCommentsPtr kdb_cmt = import_cmts("import.ac", "A \"comment of A\"\n\"B\" \"comment of B\"\n",
                                         IMPORT_ASCII);
    ASSERT_NE(kdb_cmt, nullptr);
    EXPECT_EQ(kdb_cmt->size(), 2);
    EXPECT_EQ(kdb_cmt->get_comment_utf8("A"), "comment of A");
    EXPECT_EQ(kdb_cmt->get_comment_utf8("B"), "comment of B");
}

TEST_F(ImportTest, RotatedASCII)
{
    // values read one by one (read_numerical_value(): failed before)
    KDBVariablesPtr kdb = import_vars("import_rot.av",
        "sample 2000Y1 2002Y1\nA B\n1 2\n4 na\n7 -8\n", IMPORT_ROT_ASCII);
    ASSERT_NE(kdb, nullptr);
    EXPECT_EQ(kdb->size(), 2);
    expect_values(kdb, "A", { 1., 4., 7. });
    expect_values(kdb, "B", { 2., IODE_NAN, -8. });
}

TEST_F(ImportTest, DIF)
{
    KDBVariablesPtr kdb = import_vars("import.dif",
        "TABLE\n0,1\n\"\"\nVECTORS\n0,2\n\"\"\nTUPLES\n0,3\n\"\"\nDATA\n0,0\n\"\"\n"
        "-1,0\nBOT\n1,0\n\"name\"\n1,0\n\"2000Y1\"\n"
        "-1,0\nBOT\n1,0\n\"A\"\n0,1.5\nV\n"
        "-1,0\nBOT\n1,0\n\"B\"\n0,-2\nV\n"
        "-1,0\nEOD\n", IMPORT_DIF);
    ASSERT_NE(kdb, nullptr);
    EXPECT_EQ(kdb->size(), 2);
    expect_values(kdb, "A", { 1.5 });
    expect_values(kdb, "B", { -2. });

    // error in the header: no crash
    kdb = import_vars("import_3.dif",
        "TABLE\n0,1\n\"\"\nVECTORS\n0,4\n\"\"\nTUPLES\n0,2\n\"\"\nDATA\n0,0\n\"\"\n"
        "-1,0\nBOT\n1,0\n\"name\"\n1,0\n\"2000Y1\"\n1,0\n\"2001Y1\"\n1,0\n\"2002Y1\"\n"
        "-1,0\nBOT\n1,0\n\"A\"\n0,1\nV\n0,2\nV\n0,3\nV\n"
        "-1,0\nEOD\n", IMPORT_DIF);
    EXPECT_EQ(kdb, nullptr);
}

TEST_F(ImportTest, Bistel)
{
    // values read one by one (read_numerical_value())
    // columns: name, nb of periods per year, year, period, value, status (< 2: NaN)
    KDBVariablesPtr kdb = import_vars("import_bst.dif",
        "TABLE\n0,1\n\"\"\nVECTORS\n0,7\n\"\"\nTUPLES\n0,3\n\"\"\nDATA\n0,0\n\"\"\n"
        "-1,0\nBOT\n1,0\n\"S1\"\n0,1\nV\n0,2001\nV\n0,1\nV\n0,123.5\nV\n0,2\nV\n"
        "-1,0\nBOT\n1,0\n\"S1\"\n0,1\nV\n0,2002\nV\n0,1\nV\n0,7\nV\n0,1\nV\n"
        "-1,0\nBOT\n1,0\n\"S2\"\n0,4\nV\n0,2000\nV\n0,1\nV\n0,5\nV\n0,2\nV\n"
        "-1,0\nBOT\n1,0\n\"S3\"\n0,1\nV\n0,2000\nV\n0,1\nV\n0,-5\nV\n0,3\nV\n"
        "-1,0\nEOD\n", IMPORT_BISTEL);
    ASSERT_NE(kdb, nullptr);
    EXPECT_EQ(kdb->size(), 2);
    expect_values(kdb, "S1", { IODE_NAN, 123.5, IODE_NAN });
    expect_values(kdb, "S3", { -5., IODE_NAN, IODE_NAN });
}

TEST_F(ImportTest, NIS)
{
    // fixed columns (looped forever before)
    KDBVariablesPtr kdb = import_vars("import.nis",
        "ABCD EFG       1.5        2.25       -3         \n"
        "WXYZ 123       4                     6.5\n", IMPORT_NIS);
    ASSERT_NE(kdb, nullptr);
    EXPECT_EQ(kdb->size(), 2);
    expect_values(kdb, "ABCDEFG", { 1.5, 2.25, -3. });
    expect_values(kdb, "WXYZ123", { 4., IODE_NAN, 6.5 });
}

TEST_F(ImportTest, GEM)
{
    KDBVariablesPtr kdb = import_vars("import.gem", "2 3 RUB other words\n1 2 3\n4 -5 6\n", IMPORT_GEM);
    ASSERT_NE(kdb, nullptr);
    EXPECT_EQ(kdb->size(), 3);
    // 2 observations: the last 2 periods of the sample
    expect_values(kdb, "RUB_01", { IODE_NAN, 1., 4. });
    expect_values(kdb, "RUB_02", { IODE_NAN, 2., -5. });
    expect_values(kdb, "RUB_03", { IODE_NAN, 3., 6. });
}

TEST_F(ImportTest, PRN)
{
    KDBVariablesPtr kdb = import_vars("import.prn",
        "\"A\" 1 2 3\n\"B b\" NA -2 3.5\nC 4 \"NA\" 6\n", IMPORT_PRN);
    ASSERT_NE(kdb, nullptr);
    EXPECT_EQ(kdb->size(), 3);
    expect_values(kdb, "A", { 1., 2., 3. });
    expect_values(kdb, "BB", { IODE_NAN, -2., 3.5 });
    expect_values(kdb, "C", { 4., IODE_NAN, 6. });

    KDBCommentsPtr kdb_cmt = import_cmts("import_cmt.prn", "\"A\" \"Comment of A\"\nB \"Comment of B\"\n",
                                         IMPORT_PRN);
    ASSERT_NE(kdb_cmt, nullptr);
    EXPECT_EQ(kdb_cmt->size(), 2);
    EXPECT_EQ(kdb_cmt->get_comment_utf8("A"), "Comment of A");
    EXPECT_EQ(kdb_cmt->get_comment_utf8("B"), "Comment of B");
}

TEST_F(ImportTest, TXT)
{
    // values read one by one (read_numerical_value()), lines read with fgets()
    // columns: -, name, nb of periods per year, date (YYYYMM), value, -
    KDBVariablesPtr kdb = import_vars("import.txt",
        "x;A;1;200012;1,5;y\nx;A;1;200112;2.5;y\nx;B;4;200003;3;y\nbad line\nx;C;1;200212;-4;y\n",
        IMPORT_TXT);
    ASSERT_NE(kdb, nullptr);
    EXPECT_EQ(kdb->size(), 2);
    expect_values(kdb, "A", { 1.5, 2.5, IODE_NAN });
    expect_values(kdb, "C", { IODE_NAN, IODE_NAN, -4. });

    // columns: name, -, -, -, text (english), col5, col6
    // (a final ';' because the '\n' at the end of the line is kept in the last column)
    KDBCommentsPtr kdb_cmt = import_cmts("import_cmt.txt",
        "A;nl;fr;en;engl text;c5 x;c6 y;\nB;nl;fr;en;other;a;b;\n", IMPORT_TXT);
    ASSERT_NE(kdb_cmt, nullptr);
    EXPECT_EQ(kdb_cmt->size(), 2);
    EXPECT_EQ(kdb_cmt->get_comment_utf8("A"), "engl text (c5x, c6y)");
    EXPECT_EQ(kdb_cmt->get_comment_utf8("B"), "other (a, b)");

    // ANSI text: e acute, o with stroke, a with tilde, pound sign (the last three were wrong with scr4)
    kdb_cmt = import_cmts("import_cmt.txt", "A;nl;fr;en;\xE9 \xF8 \xE3 \xA3;a;b;\n", IMPORT_TXT);
    ASSERT_NE(kdb_cmt, nullptr);
    EXPECT_EQ(kdb_cmt->get_comment_utf8("A"), "\xC3\xA9 \xC3\xB8 \xC3\xA3 \xC2\xA3 (a, b)");

    // the input files are closed after the import: they can be removed
    EXPECT_TRUE(std::filesystem::remove(str_output_test_dir + "import.txt"));
    EXPECT_TRUE(std::filesystem::remove(str_output_test_dir + "import_cmt.txt"));
}

TEST_F(ImportTest, MissingFile)
{
    std::string output = str_output_test_dir + "import_missing.var";
    EXPECT_EQ(import(VARIABLES, str_output_test_dir + "missing_file.av", output, IMPORT_ASCII), -1);
    output = str_output_test_dir + "import_missing.cmt";
    EXPECT_EQ(import(COMMENTS, str_output_test_dir + "missing_file.ac", output, IMPORT_ASCII), -1);
}

int EV_cc_eq(char *eveq, char *endo, char *lec);

TEST_F(ImportTest, EViewsEquation)
{
    // returns "rc|endo|lec"
    auto cc_eq = [](const std::string& eveq) -> std::string
    {
        std::string buf = eveq;
        char endo[256] = "", lec[4096] = "";
        int rc = EV_cc_eq(buf.data(), endo, lec);
        return std::to_string(rc) + "|" + endo + "|" + lec;
    };

    EXPECT_EQ(cc_eq("D(B_PQVC) = C(1)*D(PQVC) + C(2)*(D2001+D2002) + C(3)*D(B_PQVC(-3))"),
              "0|B_PQVC|d(B_PQVC) := b_pqvc_1*d(PQVC)+b_pqvc_2*(D2001+D2002)+b_pqvc_3*d(B_PQVC[-3])");
    EXPECT_EQ(cc_eq("GRO_W = W / W(-1) - 1"), "0|GRO_W|GRO_W := W/W[-1]-1");
    EXPECT_EQ(cc_eq("xyz = xyz(1) + xyz(2) * exp(abc)"), "0|XYZ|XYZ := xyz+xyz*exp(ABC)");
    EXPECT_EQ(cc_eq("c = C ( 12 ) + c(3)"), "0|C|C := c_12+c");
    EXPECT_EQ(cc_eq("A = B ( - 2 ) + @PCH(X) + @TREND"), "0|A|A := B[-2]+ 0.01 * grt(X)+ t");
    EXPECT_EQ(cc_eq("A = 1.5e-3 + 12345678901 + 42 + .5"), "0|A|A := 1.5E-3+12345678901+42+.5");
    EXPECT_EQ(cc_eq("ABC_1 = ABC_1(-1) * 2 ; X"), "0|ABC_1|ABC_1 := ABC_1[-1]*2;X");
    EXPECT_EQ(cc_eq(""), "0||");

    // syntax errors
    EXPECT_EQ(cc_eq("A = @FOO"), "-1|A|A := ");
    EXPECT_EQ(cc_eq("A = B(X)"), "-1|A|A := ");
    EXPECT_EQ(cc_eq("A = (B = C) + 'x"), "-1|A|A := (B=");
    EXPECT_EQ(cc_eq("A = 1 + C(3"), "-1|A|A := 1+a_3");
}

TEST_F(ImportTest, EViewsFile)
{
    std::string filepath = str_output_test_dir + "eviews.txt";
    {
        std::ofstream f(filepath, std::ios::binary);
        f << "' comment line\n"
             "Estimation Equation:\n"
             "=========================\n"
             "D(B_PQVC) = C(1)*D(PQVC) + C(2)*(D2001+D2002) + C(3)*D(B_PQVC(-3))\n"
             "\n"
             "Substituted Coefficients:\n"
             "=========================\n"
             "D(B_PQVC) = 0.894661573413*D(PQVC) - 0.0284533462569*(D2001+D2002) + 0.241546373731*D(B_PQVC(-3))\n"
             "\n"
             "@IDENTITY gro_w_produz_def  = w_produz_def  / w_produz_def(-1)  - 1\n"
             "KEEP COEFS:\n"
             "XYZ = xyz(1) + xyz(2) * EXP(ABC) ' trailing comment\n"
             "DROP COEFS:\n"
             "UVW = uvw(1) + @TREND\n";
    }

    // XYZ already exists: it is updated. The other equations are created
    global_ws_eqs->add("XYZ", Equation("XYZ", "XYZ := 0", "ZELLNER", "", "", "old comment", "", "", false));

    EXPECT_EQ(B_WsImportEviews(filepath), 0);
    EXPECT_EQ(global_ws_eqs->get_obj_ptr("B_PQVC")->get_lec(),
              "d(B_PQVC) := b_pqvc_1*d(PQVC)+b_pqvc_2*(D2001+D2002)+b_pqvc_3*d(B_PQVC[-3])");
    EXPECT_EQ(global_ws_eqs->get_obj_ptr("B_PQVC")->get_comment(),
              "D(B_PQVC) = C(1)*D(PQVC) + C(2)*(D2001+D2002) + C(3)*D(B_PQVC(-3))");
    EXPECT_EQ(global_ws_eqs->get_obj_ptr("GRO_W_PRODUZ_DEF")->get_lec(),
              "GRO_W_PRODUZ_DEF := W_PRODUZ_DEF/W_PRODUZ_DEF[-1]-1");
    EXPECT_EQ(global_ws_eqs->get_obj_ptr("XYZ")->get_lec(), "XYZ := xyz_1+xyz_2*exp(ABC)");
    EXPECT_EQ(global_ws_eqs->get_obj_ptr("UVW")->get_lec(), "UVW := uvw+ t");
    EXPECT_EQ(global_ws_eqs->size(), 4);
    EXPECT_EQ(global_ws_eqs->get_obj_ptr("XYZ")->get_comment(), "XYZ = XYZ(1) + XYZ(2) * EXP(ABC)");
    EXPECT_EQ(global_ws_eqs->get_obj_ptr("XYZ")->get_method(), "ZELLNER");      // unchanged
    EXPECT_EQ(global_ws_eqs->get_obj_ptr("UVW")->get_method(), "LSQ");      // new equation
    EXPECT_DOUBLE_EQ(global_ws_scl->get_obj_ptr("b_pqvc_1")->value, 0.894662);   // written with "%lf"
    EXPECT_DOUBLE_EQ(global_ws_scl->get_obj_ptr("b_pqvc_2")->value, -0.028453);
    EXPECT_DOUBLE_EQ(global_ws_scl->get_obj_ptr("b_pqvc_3")->value, 0.241546);

    global_ws_eqs->clear();
    global_ws_scl->clear();
    std::filesystem::remove(filepath);
}
