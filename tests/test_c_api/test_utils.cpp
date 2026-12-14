#include "pch.h"


class UtilsTest : public TestAbstract, public ::testing::Test
{
protected:

	void SetUp() override {}

	// void TearDown() override {}
};


TEST_F(UtilsTest, convertBetweenCodepages)
{
	std::string str_utf8 = "aA!@^$jndq256µ&ï";

	std::string str_oem = convert_between_codepages(str_utf8, false);
	std::string str_res = convert_between_codepages(str_oem, true);

	EXPECT_EQ(str_res, str_utf8);
}


TEST_F(UtilsTest, replaceLineBreak)
{
    std::string text = "unchanged";
    W_replace_line_break(text);
    EXPECT_EQ(text, "unchanged");

    text = "first\nsecond\r\nthird\rfourth\n\nlast";
    W_replace_line_break(text);
    EXPECT_EQ(text, "first\\psecond\\pthird\\pfourth\\p\\plast");
}

TEST_F(UtilsTest, splitMultiQuoted)
{
    EXPECT_EQ(split_multi_quoted("", ",", '"'),
              std::vector<std::string>({}));
    EXPECT_EQ(split_multi_quoted(",,,", ",", '"'),
              std::vector<std::string>({}));

    EXPECT_EQ(split_multi_quoted("abc,def,ghi", ",", '"'),
              std::vector<std::string>({"abc", "def", "ghi"}));
    EXPECT_EQ(split_multi_quoted("  abc,,def;\tghi", " ,;\t", '"'),
              std::vector<std::string>({"abc", "def", "ghi"}));

    EXPECT_EQ(split_multi_quoted("abc,def,\"hij,klm\",z", ",", '"'),
              std::vector<std::string>({"abc", "def", "hij,klm", "z"}));
    EXPECT_EQ(split_multi_quoted("abc,\"\",def", ",", '"'),
              std::vector<std::string>({"abc", "", "def"}));
    EXPECT_EQ(split_multi_quoted("abc,\"def,ghi", ",", '"'),
              std::vector<std::string>({"abc", "def,ghi"}));
}

TEST_F(UtilsTest, splitSkipEmpty)
{
    EXPECT_EQ(split_skip_empty("", ","), std::vector<std::string>({}));
    EXPECT_EQ(split_skip_empty(",,,", ","), std::vector<std::string>({}));

    // single separator (= SCR_vtom)
    EXPECT_EQ(split_skip_empty("abc", ","), std::vector<std::string>({"abc"}));
    EXPECT_EQ(split_skip_empty("abc,def,ghi", ","),
              std::vector<std::string>({"abc", "def", "ghi"}));
    EXPECT_EQ(split_skip_empty(",abc,,def,", ","),
              std::vector<std::string>({"abc", "def"}));

    // several separators (= SCR_vtoms)
    EXPECT_EQ(split_skip_empty("Jean    Marc;,,Pierre", " ,;"),
              std::vector<std::string>({"Jean", "Marc", "Pierre"}));
    EXPECT_EQ(split_skip_empty("line1\n\nline2\n", "\n"),
              std::vector<std::string>({"line1", "line2"}));

    // no separator
    EXPECT_EQ(split_skip_empty("a b", ""), std::vector<std::string>({"a b"}));
}

TEST_F(UtilsTest, textToLines)
{
    // example of SCR_text() (the lines keep their trailing separator, even a space)
    EXPECT_EQ(text_to_lines("Jean, Marc, Pierre, Louis, Marie-Christine-Petit", ", ;", 15),
              std::vector<std::string>({"Jean, Marc, ", "Pierre, Louis, ", "Marie-Christine", "-Petit"}));

    // empty text, only white spaces, lg <= 0
    EXPECT_EQ(text_to_lines("", ",", 10), std::vector<std::string>({}));
    EXPECT_EQ(text_to_lines(" \t\n ", ",", 10), std::vector<std::string>({}));
    EXPECT_EQ(text_to_lines("abc", ",", 0), std::vector<std::string>({}));

    // short text: one line, leading spaces skipped, trailing spaces kept
    EXPECT_EQ(text_to_lines("  abc  ", ",", 10), std::vector<std::string>({"abc  "}));

    // '\n' ends a line
    EXPECT_EQ(text_to_lines("ab\ncd\n\nef", ",", 10), std::vector<std::string>({"ab", "cd", "ef"}));

    // no separator: words are cut after lg chars
    EXPECT_EQ(text_to_lines("abcdefgh", ",", 3), std::vector<std::string>({"abc", "def", "gh"}));

    // separator at index 0 is ignored
    EXPECT_EQ(text_to_lines(",abcdef", ",", 3), std::vector<std::string>({",ab", "cde", "f"}));

    // wrap_text() separators
    EXPECT_EQ(text_to_lines("A+B*ln(C)-D", ";,*+-/) ", 5),
              std::vector<std::string>({"A+B*", "ln(C)", "-D"}));
}

TEST_F(UtilsTest, wrapText)
{
    EXPECT_EQ(wrap_text("A+B+C", 60), "A+B+C");
    EXPECT_EQ(wrap_text("AAAA+BBBB+CCCC", 6), "AAAA+\nBBBB+\nCCCC");
    // a text containing \n is not modified
    EXPECT_EQ(wrap_text("AAAA+BBBB\n+CCCC", 6), "AAAA+BBBB\n+CCCC");
    // empty text
    EXPECT_EQ(wrap_text("", 6), "");
}

TEST_F(UtilsTest, currentDate)
{
    long today = current_date_to_long();

    // YYYYMMDD with a plausible year, a valid month and a valid day
    long year = today / 10000L;
    long month = (today % 10000L) / 100L;
    long day = today % 100L;
    EXPECT_GE(year, 2024L);
    EXPECT_LE(year, 9999L);
    EXPECT_GE(month, 1L);
    EXPECT_LE(month, 12L);
    EXPECT_GE(day, 1L);
    EXPECT_LE(day, 31L);

    // same year as the year of the UTC date (they can only differ around New Year's Eve)
    std::time_t now = std::time(nullptr);
    std::tm tm_utc{};
#ifdef _MSC_VER
    gmtime_s(&tm_utc, &now);
#else
    gmtime_r(&now, &tm_utc);
#endif
    EXPECT_LE(std::abs(year - (1900L + tm_utc.tm_year)), 1L);

    // can be formatted by long_to_date()
    EXPECT_EQ(long_to_date(today, "YYYYMMDD"), std::to_string(today));
}

TEST_F(UtilsTest, longToDate)
{
    // default format
    EXPECT_EQ(long_to_date(19901231), "31/12/1990");

    // upper and lower case letters, any order
    EXPECT_EQ(long_to_date(19901231, "dd/mm/yy"), "31/12/90");
    EXPECT_EQ(long_to_date(19901231, "mm-dd-yy"), "12-31-90");
    EXPECT_EQ(long_to_date(19901231, "YYYY-MM-DD"), "1990-12-31");
    EXPECT_EQ(long_to_date(20260105, "yyyymmdd"), "20260105");

    // n Y's => last n digits of the year
    EXPECT_EQ(long_to_date(19901231, "Y"), "0");
    EXPECT_EQ(long_to_date(19901231, "YYY"), "990");

    // extra letters and other characters are kept as is
    EXPECT_EQ(long_to_date(19901231, "YYYYY"), "1990Y");
    EXPECT_EQ(long_to_date(19901231, "DDD MMM"), "31D 12M");
    EXPECT_EQ(long_to_date(19901231, "on dd.mm"), "on 31.12");
    EXPECT_EQ(long_to_date(19901231, ""), "");

    // WARNING: every Y, M or D of fmt is a date letter, even inside a word
    EXPECT_EQ(long_to_date(19901231, "Date: dd.mm"), "3ate: 1d.12");

    // year on less than 4 digits
    EXPECT_EQ(long_to_date(50501, "DD/MM/YYYY"), "01/05/0005");

    // zero or negative date
    EXPECT_THROW(long_to_date(0L), std::invalid_argument);
    EXPECT_THROW(long_to_date(-19901231L, "dd/mm/yy"), std::invalid_argument);

    // smallest date: year 0, month 0, day 1
    EXPECT_EQ(long_to_date(1L), "01/00/0000");
    EXPECT_EQ(long_to_date(99991231L, "YYYY-MM-DD"), "9999-12-31");

    // year on 5 digits (12345): the Y's take the digits from the start of the year
    // (as SCR_long_to_fdate() which assumes a year on 4 digits)
    EXPECT_EQ(long_to_date(123456789L, "DD/MM/YYYY"), "89/67/1234");
    EXPECT_EQ(long_to_date(123456789L, "dd/mm/yy"), "89/67/34");

    // no date letter
    EXPECT_EQ(long_to_date(19901231L, "abc"), "abc");
}

TEST_F(UtilsTest, formatDoubleValue)
{
    // NOTE: the expected results below were checked against the scr4 function SCR_fmt_dbl()

    // fixed width: padded with spaces to size characters
    EXPECT_EQ(format_double_fixed_width(12.3456789, 6, 2), " 12.35");
    EXPECT_EQ(format_double_fixed_width(2.0 / 3.0, 12, -1), "  0.66666667");
    // too long with nb_decimals -> trailing '0' removed
    EXPECT_EQ(format_double_fixed_width(100.0, 6, 3), "100.00");
    // too long -> "%lg" -> still too long -> "%<size>.<size - 8>le"
    EXPECT_EQ(format_double_fixed_width(-12.3456789E10, 8, 2), "  -1e+11");
    // too long and size < 8 -> '*'
    EXPECT_EQ(format_double_fixed_width(123456.789, 5, 2), "*****");
    EXPECT_EQ(format_double_fixed_width(1234.4, 3, 0), "***");
    // missing value
    EXPECT_EQ(format_double_fixed_width(IODE_NAN, 6, 2), "--    ");
    // size 0 or negative
    EXPECT_EQ(format_double_fixed_width(1.0, 0, 2), "");
    EXPECT_EQ(format_double_fixed_width(1.0, -5, 2), "");

    // without spaces
    EXPECT_EQ(format_double_value(12.3456789, 6, 2), "12.35");
    EXPECT_EQ(format_double_value(2.0 / 3.0, 20, -1), "0.66666667");
    EXPECT_EQ(format_double_value(-12.3456789E10, 8, 2), "-1e+11");
    EXPECT_EQ(format_double_value(1e30, 20, -1), "1e+30");
    EXPECT_EQ(format_double_value(1e-5, 7, -1), "1e-05");
    EXPECT_EQ(format_double_value(123456.789, 15, 2), "123456.79");
    EXPECT_EQ(format_double_value(123456.789, 5, 2), "*****");
    EXPECT_EQ(format_double_value(IODE_NAN, 15, 2), "-.-");
}

TEST_F(UtilsTest, replaceAll)
{
    std::string str = "AAAA";
    EXPECT_EQ(replace_all(str, "AA", "B"), 2);
    EXPECT_EQ(str, "BB");

    // no rescan of the inserted text
    str = "AAAA";
    EXPECT_EQ(replace_all(str, "AA", "A"), 2);
    EXPECT_EQ(str, "AA");

    str = "a_b_c";
    EXPECT_EQ(replace_all(str, "_", "__"), 2);
    EXPECT_EQ(str, "a__b__c");

    str = "x\ty\tz";
    EXPECT_EQ(replace_all(str, "\t", " "), 2);
    EXPECT_EQ(str, "x y z");

    str = "unchanged";
    EXPECT_EQ(replace_all(str, "zz", "y"), 0);
    EXPECT_EQ(str, "unchanged");

    // empty pattern: nothing is done
    EXPECT_EQ(replace_all(str, "", "y"), 0);
    EXPECT_EQ(str, "unchanged");

    // empty replacement: removes the pattern
    str = "a, b, c";
    EXPECT_EQ(replace_all(str, ", ", ""), 2);
    EXPECT_EQ(str, "abc");
}


TEST_F(UtilsTest, getIodeFileType)
{
	std::string filename = "";
	EXPECT_EQ(get_iode_file_type(filename), FILE_ANY);

	filename = "ws";
	EXPECT_EQ(get_iode_file_type(filename), FILE_ANY);

	EXPECT_EQ(get_iode_file_type(str_input_test_dir), DIRECTORY);

	filename = str_input_test_dir + prefix_filename + "fun.cmt";
	EXPECT_EQ(get_iode_file_type(filename), FILE_COMMENTS);
	filename = str_input_test_dir + "fun.ac";
	EXPECT_EQ(get_iode_file_type(filename), FILE_COMMENTS);

	filename = str_input_test_dir + prefix_filename + "fun.eqs";
	EXPECT_EQ(get_iode_file_type(filename), FILE_EQUATIONS);
	filename = str_input_test_dir + "fun.ae";
	EXPECT_EQ(get_iode_file_type(filename), FILE_EQUATIONS);

	filename = str_input_test_dir + prefix_filename + "fun.idt";
	EXPECT_EQ(get_iode_file_type(filename), FILE_IDENTITIES);
	filename = str_input_test_dir + "fun.ai";
	EXPECT_EQ(get_iode_file_type(filename), FILE_IDENTITIES);

	filename = str_input_test_dir + prefix_filename + "fun.lst";
	EXPECT_EQ(get_iode_file_type(filename), FILE_LISTS);
	filename = str_input_test_dir + "fun.al";
	EXPECT_EQ(get_iode_file_type(filename), FILE_LISTS);

	filename = str_input_test_dir + prefix_filename + "fun.scl";
	EXPECT_EQ(get_iode_file_type(filename), FILE_SCALARS);
	filename = str_input_test_dir + "fun.as";
	EXPECT_EQ(get_iode_file_type(filename), FILE_SCALARS);

	filename = str_input_test_dir + prefix_filename + "fun.tbl";
	EXPECT_EQ(get_iode_file_type(filename), FILE_TABLES);
	filename = str_input_test_dir + "fun.at";
	EXPECT_EQ(get_iode_file_type(filename), FILE_TABLES);

	filename = str_input_test_dir + prefix_filename + "fun.var";
	EXPECT_EQ(get_iode_file_type(filename), FILE_VARIABLES);
	filename = str_input_test_dir + "fun.av";
	EXPECT_EQ(get_iode_file_type(filename), FILE_VARIABLES);

	filename = str_input_test_dir + "fun.rep";
	EXPECT_EQ(get_iode_file_type(filename), FILE_REP);

	filename = str_input_test_dir + "fun.log";
	EXPECT_EQ(get_iode_file_type(filename), FILE_LOG);

	filename = str_input_test_dir + "fun.ini";
	EXPECT_EQ(get_iode_file_type(filename), FILE_SETTINGS);

	filename = str_input_test_dir + "fun.txt";
	EXPECT_EQ(get_iode_file_type(filename), FILE_TXT);

	filename = str_input_test_dir + "fun.a2m";
	EXPECT_EQ(get_iode_file_type(filename), FILE_A2M);

	filename = str_input_test_dir + "fun.agl";
	EXPECT_EQ(get_iode_file_type(filename), FILE_AGL);

	filename = str_input_test_dir + "fun.prf";
	EXPECT_EQ(get_iode_file_type(filename), FILE_PRF);

	filename = str_input_test_dir + "fun.dif";
	EXPECT_EQ(get_iode_file_type(filename), FILE_DIF);

	filename = str_input_test_dir + "fun.mif";
	EXPECT_EQ(get_iode_file_type(filename), FILE_MIF);

	filename = str_input_test_dir + "fun.rtf";
	EXPECT_EQ(get_iode_file_type(filename), FILE_RTF);

	filename = str_input_test_dir + "fun.asc";
	EXPECT_EQ(get_iode_file_type(filename), FILE_AAS);

	filename = str_input_test_dir + "fun.ref";
	EXPECT_EQ(get_iode_file_type(filename), FILE_REF);
}


TEST_F(UtilsTest, checkFilepath)
{
	std::string filepath;

	// fake directory
	std::filesystem::path cwd = std::filesystem::current_path();
    std::filesystem::path fake_dir = cwd.parent_path() / "fake_dir";
	filepath = (fake_dir / "fun.cmt").string();
	EXPECT_THROW(check_filepath(filepath, FILE_COMMENTS, "save", false), std::invalid_argument);

	// wrong extension
	filepath = str_output_test_dir + "fun.eqs";
	EXPECT_THROW(check_filepath(filepath, FILE_COMMENTS, "save", false), std::invalid_argument);

	filepath = str_output_test_dir + "fun.docx";
	EXPECT_THROW(check_filepath(filepath, FILE_TXT, "save", false), std::invalid_argument);

	// file does not exist
	filepath = str_input_test_dir + "funxxx.cmt";
	EXPECT_THROW(check_filepath(filepath, FILE_COMMENTS, "load", true), std::invalid_argument);

	// file does not exist (no extension given)
	filepath = str_input_test_dir + "funxxx";
	EXPECT_THROW(check_filepath(filepath, FILE_COMMENTS, "load", true), std::invalid_argument);

	// No extension but not an IODE objects file
	filepath = str_input_test_dir + "fun";
	EXPECT_THROW(check_filepath(filepath, FILE_TXT, "load", true), std::invalid_argument);

	// extension added automatically
	filepath = str_input_test_dir + prefix_filename + "fun";
	filepath = check_filepath(filepath, FILE_COMMENTS, "load", true);
	EXPECT_EQ(filepath, str_input_test_dir + prefix_filename + "fun.cmt");
}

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

TEST_F(UtilsTest, iniReadParm)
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

TEST_F(UtilsTest, iniWriteParm)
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
