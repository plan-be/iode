// Archived tests of the functions ini_read_text_parm(), ini_read_num_parm(), ini_read_yn_parm()
// and ini_write_parm() of archives/iode_ini/b_iodeini.cpp (formerly api/b_iodeini.cpp).
//
// The iode.ini file is no longer used: the Qt GUI (folder gui/) saves its settings with QSettings.
// These tests were the tests UtilsTest.iniReadParm and UtilsTest.iniWriteParm of
// tests/test_c_api/test_utils.cpp. This file is not compiled.

#include "pch.h"


class IodeIniTest : public TestAbstract, public ::testing::Test
{
protected:
    void SetUp() override {}
};

static std::string ini_test_read_file(const std::string& filename)
{
    // text mode: "\r\n" -> "\n" on Windows
    std::ifstream f(filename);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

static void ini_test_write_file(const std::string& filename, const std::string& content)
{
    std::ofstream f(filename);
    f << content;
}

TEST_F(IodeIniTest, readParm)
{
    std::string filename = str_output_test_dir + "test_ini_read.ini";
    std::string missing  = str_output_test_dir + "test_ini_missing.ini";
    std::filesystem::remove(missing);

    ini_test_write_file(filename,
        "; comment\n"
        "\n"
        "[a2mgnl]\n"
        "  esc = \\ \n"
        "NOEQUAL\n"
        "GW=  42xyz\n"
        "LFON= Yes\n"
        "BLON=no\n"
        "APPEND=\n"
        "[A2MGNLX]\n"
        "ESC=x\n"
        "[\x82t\x82]\n"         // [été] in CP850
        "TITLE=Title\n");

    std::string value;
    int num;

    // file not found -> value unchanged
    value = "unchanged";
    EXPECT_EQ(ini_read_text_parm(missing, "A2MGNL", "ESC", value, 80), -1);
    EXPECT_EQ(value, "unchanged");

    // section not found -> value unchanged
    EXPECT_EQ(ini_read_text_parm(filename, "NONE", "ESC", value, 80), -1);
    EXPECT_EQ(value, "unchanged");

    // section names are converted to uppercase: the section name must be given in uppercase
    EXPECT_EQ(ini_read_text_parm(filename, "a2mgnl", "ESC", value, 80), -1);
    EXPECT_EQ(value, "unchanged");

    // parameter not found in the section -> value = ""
    EXPECT_EQ(ini_read_text_parm(filename, "A2MGNLX", "SEP", value, 80), -1);
    EXPECT_EQ(value, "");

    // parameter names are converted to uppercase and their trailing spaces removed.
    // The leading spaces of the value are kept (the trailing spaces of the line are removed)
    EXPECT_EQ(ini_read_text_parm(filename, "A2MGNL", "ESC", value, 80), 0);
    EXPECT_EQ(value, " \\");
    EXPECT_EQ(ini_read_text_parm(filename, "A2MGNL", "ESC", value, 1), 0);
    EXPECT_EQ(value, " ");
    EXPECT_EQ(ini_read_text_parm(filename, "A2MGNL", "esc", value, 80), -1);
    EXPECT_EQ(value, "");

    // the first section whose name starts with the requested name is used
    EXPECT_EQ(ini_read_text_parm(filename, "A2M", "APPEND", value, 80), 0);
    EXPECT_EQ(value, "");
    EXPECT_EQ(ini_read_text_parm(filename, "A2MGNLX", "ESC", value, 80), 0);
    EXPECT_EQ(value, "x");

    // CP850 accented letters are converted to their unaccented capital
    EXPECT_EQ(ini_read_text_parm(filename, "ETE", "TITLE", value, 80), 0);
    EXPECT_EQ(value, "Title");

    // numerical values (atoi)
    num = -1;
    EXPECT_EQ(ini_read_num_parm(missing, "A2MGNL", "GW", num), -1);
    EXPECT_EQ(num, -1);
    EXPECT_EQ(ini_read_num_parm(filename, "A2MGNL", "NONE", num), -1);
    EXPECT_EQ(num, -1);
    EXPECT_EQ(ini_read_num_parm(filename, "A2MGNL", "GW", num), 0);
    EXPECT_EQ(num, 42);
    EXPECT_EQ(ini_read_num_parm(filename, "A2MGNL", "ESC", num), 0);
    EXPECT_EQ(num, 0);

    // Y/N values
    EXPECT_EQ(ini_read_yn_parm(missing, "A2MGNL", "LFON"), -1);
    EXPECT_EQ(ini_read_yn_parm(filename, "A2MGNL", "NONE"), -1);
    EXPECT_EQ(ini_read_yn_parm(filename, "A2MGNL", "LFON"), 1);
    EXPECT_EQ(ini_read_yn_parm(filename, "A2MGNL", "BLON"), 0);
    EXPECT_EQ(ini_read_yn_parm(filename, "A2MGNL", "APPEND"), 0);
    EXPECT_EQ(ini_read_yn_parm(filename, "A2MGNLX", "ESC"), 0);
}

TEST_F(IodeIniTest, writeParm)
{
    std::string filename     = str_output_test_dir + "test_ini_write.ini";
    std::string old_filename = str_output_test_dir + "test_ini_write.old";
    std::string missing      = str_output_test_dir + "test_ini_missing.ini";
    std::string content =
        "; comment\n"
        "[a2mgnl]\n"
        "  esc = \\ \n"
        "GW=10\n"
        "[A2MGNLX]\n"
        "ESC=x\n"
        "[\x82t\x82]\n"         // [été] in CP850
        "TITLE=Title\n";

    // the file must exist
    std::filesystem::remove(missing);
    EXPECT_EQ(ini_write_parm(missing, "A2MGNL", "ESC", "/"), -1);
    EXPECT_FALSE(std::filesystem::exists(missing));

    ini_test_write_file(filename, content);
    std::filesystem::remove(old_filename);

    // section and parameter names are compared case-insensitively, but the name of the
    // parameter is not stripped: "esc " != "ESC" -> parameter added at the end of the section
    EXPECT_EQ(ini_write_parm(filename, "A2MGNL", "Esc", "/"), 0);
    // the previous version is kept in the .old file
    EXPECT_EQ(ini_test_read_file(old_filename), content);
    // parameter replaced
    EXPECT_EQ(ini_write_parm(filename, "a2mgnlx", "esc", "y"), 0);
    // CP850 accented letters: "été" == "ETE"
    EXPECT_EQ(ini_write_parm(filename, "ETE", "TITLE", " New title "), 0);
    // new section added at the end of the file
    EXPECT_EQ(ini_write_parm(filename, "NEW", "P", "1"), 0);

    EXPECT_EQ(ini_test_read_file(filename),
        "; comment\n"
        "[a2mgnl]\n"
        "  esc = \\ \n"
        "GW=10\n"
        "Esc=/\n"
        "[A2MGNLX]\n"
        "esc=y\n"
        "[\x82t\x82]\n"
        "TITLE= New title \n"
        "\n"
        "[NEW]\n"
        "P=1\n");

    // the value written can be read back
    std::string value;
    EXPECT_EQ(ini_read_text_parm(filename, "ETE", "TITLE", value, 80), 0);
    EXPECT_EQ(value, " New title");
    EXPECT_EQ(ini_read_text_parm(filename, "A2MGNLX", "ESC", value, 80), 0);
    EXPECT_EQ(value, "y");

    // repeated section: when the parameter is added at the end of the first one,
    // the next one is not checked
    content = "[S]\nA=1\n[S]\nB=2\n";
    ini_test_write_file(filename, content);
    EXPECT_EQ(ini_write_parm(filename, "S", "B", "3"), 0);
    EXPECT_EQ(ini_test_read_file(filename), "[S]\nA=1\nB=3\n[S]\nB=2\n");
    // when the parameter was replaced in the first one, the next one is checked again
    // and the parameter is written again (at the end of the file)
    ini_test_write_file(filename, content);
    EXPECT_EQ(ini_write_parm(filename, "S", "A", "4"), 0);
    EXPECT_EQ(ini_test_read_file(filename), "[S]\nA=4\n[S]\nB=2\nA=4\n");
}
