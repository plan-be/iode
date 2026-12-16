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

// expected values given by the scr4 function SCR_fdate_to_long() on 2026-12-14
TEST_F(UtilsTest, dateToLong)
{
    const long today = 20261214L;

    // complete dates
    EXPECT_EQ(date_to_long("18-06-2024", "dd-mm-yyyy", today), 20240618L);
    EXPECT_EQ(date_to_long("20/06/2024", "dd/mm/yyyy", today), 20240620L);
    EXPECT_EQ(date_to_long("18.06.2024", "DD.MM.YYYY", today), 20240618L);
    EXPECT_EQ(date_to_long("20240618", "yyyymmdd", today), 20240618L);
    EXPECT_EQ(date_to_long("02-21-91", "mm-dd-yy", today), 19910221L);

    // year on 2 characters: 2000-2074 if < 75, 1975-1999 otherwise (SCR_Y2K_PIVOT = 75)
    EXPECT_EQ(date_to_long("05-05-74", "dd-mm-yy", today), 20740505L);
    EXPECT_EQ(date_to_long("05-05-75", "dd-mm-yy", today), 19750505L);

    // missing parts: day 1 if there is no D in fmt, month of today, year 2000
    // (or year of today if the year has 4 characters)
    EXPECT_EQ(date_to_long("06/2024", "mm/yyyy", today), 20240601L);
    EXPECT_EQ(date_to_long("2024", "yyyy", today), 20241201L);
    EXPECT_EQ(date_to_long("24", "yy", today), 20241201L);
    EXPECT_EQ(date_to_long("15", "dd", today), 20001215L);
    EXPECT_EQ(date_to_long("03", "mm", today), 20000301L);
    EXPECT_EQ(date_to_long("999", "yyy", today), 9991201L);
    EXPECT_EQ(date_to_long("5", "y", today), 51201L);

    // zero or negative parts: day and month of today, year 2000 (less than 4 characters)
    // or year of today
    EXPECT_EQ(date_to_long("00-06-2024", "dd-mm-yyyy", today), 20240614L);
    EXPECT_EQ(date_to_long("-1-06-2024", "dd-mm-yyyy", today), 20240614L);
    EXPECT_EQ(date_to_long("15-00-2024", "dd-mm-yyyy", today), 20241215L);
    EXPECT_EQ(date_to_long("15-06-0000", "dd-mm-yyyy", today), 20260615L);
    EXPECT_EQ(date_to_long("15-06-00", "dd-mm-yy", today), 20000615L);

    // the day is limited to the number of days of the month, a month > 12 becomes 12
    EXPECT_EQ(date_to_long("31-02-2023", "dd-mm-yyyy", today), 20230228L);
    EXPECT_EQ(date_to_long("31-02-2024", "dd-mm-yyyy", today), 20240229L);
    EXPECT_EQ(date_to_long("31-04-2024", "dd-mm-yyyy", today), 20240430L);
    EXPECT_EQ(date_to_long("15-13-2024", "dd-mm-yyyy", today), 20241215L);

    // conversion as atol(): leading spaces accepted, stops at the first non digit character
    EXPECT_EQ(date_to_long(" 5- 6-2001", "dd-mm-yyyy", today), 20010605L);
    EXPECT_EQ(date_to_long("1a-0b-20c4", "dd-mm-yyyy", today), 201201L);

    // 0: empty string, different lengths, all parts zero or not numeric
    EXPECT_EQ(date_to_long("", "dd-mm-yyyy", today), 0L);
    EXPECT_EQ(date_to_long("18-06-2024", "dd-mm-yy", today), 0L);
    EXPECT_EQ(date_to_long("00-00-0000", "dd-mm-yyyy", today), 0L);
    EXPECT_EQ(date_to_long("ab-cd-efgh", "dd-mm-yyyy", today), 0L);
    // WARNING: every Y, M or D of fmt is a date letter, even inside a word
    EXPECT_EQ(date_to_long("Date: 18", "Date: dd", today), 0L);

    // more than 4 D's (buffer overflow in SCR_fdate_to_long())
    EXPECT_EQ(date_to_long("000018-06-2024", "dddddd-mm-yyyy", today), 20240618L);

    // invalid current date when the month is missing
    EXPECT_THROW(date_to_long("15", "dd", 0L), std::invalid_argument);

    // default current date: today
    long current = current_date_to_long();
    EXPECT_EQ(date_to_long("2024", "yyyy"), 20240000L + ((current % 10000L) / 100L) * 100L + 1L);
}

TEST_F(UtilsTest, currentTime)
{
    long now = current_time_to_long();

    // HHMMSS with valid hours, minutes and seconds
    EXPECT_GE(now, 0L);
    EXPECT_LE(now / 10000L, 23L);
    EXPECT_LE((now % 10000L) / 100L, 59L);
    EXPECT_LE(now % 100L, 60L);     // 60: leap second

    // can be formatted by long_to_time()
    EXPECT_EQ(long_to_time(now, "hh:mm:ss").size(), 8u);
}

// expected values given by the scr4 function SCR_long_to_ftime()
TEST_F(UtilsTest, longToTime)
{
    // default format
    EXPECT_EQ(long_to_time(235902), "23:59");

    // upper and lower case letters, any order
    EXPECT_EQ(long_to_time(235902, "hh:mm(ss)"), "23:59(02)");
    EXPECT_EQ(long_to_time(91505, "hh:mm:ss"), "09:15:05");
    EXPECT_EQ(long_to_time(91505, "HH-MM-SS"), "09-15-05");
    EXPECT_EQ(long_to_time(0, "hh:mm:ss"), "00:00:00");

    // extra letters and other characters are kept as is
    EXPECT_EQ(long_to_time(243000, "hhH.mm"), "24H.30");
    EXPECT_EQ(long_to_time(3014, "hhhh:mm"), "00hh:30");
    EXPECT_EQ(long_to_time(3014, "xxx:mm/dd"), "xxx:30/dd");
    EXPECT_EQ(long_to_time(91505, "sssmmmhhh"), "05s15m09h");
    EXPECT_EQ(long_to_time(91505, ""), "");

    // WARNING: every H, M or S of fmt is a time letter, even inside a word
    EXPECT_EQ(long_to_time(91505, "Hours: hh"), "0our0: 9h");

    // hours >= 100: only their first 2 digits
    EXPECT_EQ(long_to_time(1234500, "hh:mm:ss"), "12:45:00");

    // negative time
    EXPECT_THROW(long_to_time(-1L), std::invalid_argument);
}

// expected values given by the scr4 function DT_week_number()
TEST_F(UtilsTest, weekNumber)
{
    // January 1 on a Monday (2024), Wednesday (2020, 2025) or Thursday (2026): week 1
    EXPECT_EQ(week_number(20240101), 1);
    EXPECT_EQ(week_number(20200101), 1);
    EXPECT_EQ(week_number(20250101), 1);
    EXPECT_EQ(week_number(20260101), 1);
    EXPECT_EQ(week_number(20260104), 1);
    EXPECT_EQ(week_number(20260105), 2);

    // January 1 on a Friday (2021, 2027, 2016 leap year) or a Sunday (2023):
    // week 0 up to the first Sunday
    EXPECT_EQ(week_number(20210101), 0);
    EXPECT_EQ(week_number(20210103), 0);
    EXPECT_EQ(week_number(20210104), 1);
    EXPECT_EQ(week_number(20270101), 0);
    EXPECT_EQ(week_number(20270103), 0);
    EXPECT_EQ(week_number(20270104), 1);
    EXPECT_EQ(week_number(20160101), 0);
    EXPECT_EQ(week_number(20160103), 0);
    EXPECT_EQ(week_number(20160104), 1);
    EXPECT_EQ(week_number(20230101), 0);
    EXPECT_EQ(week_number(20230102), 1);

    // end of the year: week 52 or 53 (ISO-8601 gives week 1 of 2025 for 20241231)
    EXPECT_EQ(week_number(20241231), 53);
    EXPECT_EQ(week_number(20261231), 53);
    EXPECT_EQ(week_number(20151231), 53);
    EXPECT_EQ(week_number(20221231), 52);
    EXPECT_EQ(week_number(20271231), 52);

    // other dates
    EXPECT_EQ(week_number(20261214), 51);
    EXPECT_EQ(week_number(20000229), 9);
    EXPECT_EQ(week_number(19000101), 1);
    EXPECT_EQ(week_number(20991231), 53);
    EXPECT_EQ(week_number(21000101), 0);
    // 2100 is not a leap year: January 1, 2100 is a Friday
    // (DT_week_number() gives 1 for January 3, 2100: it counts 2100 as a leap year)
    EXPECT_EQ(week_number(21000103), 0);

    // invalid dates
    EXPECT_THROW(week_number(20261300), std::invalid_argument);
    EXPECT_THROW(week_number(20261232), std::invalid_argument);
    EXPECT_THROW(week_number(0L), std::invalid_argument);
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

TEST_F(UtilsTest, fullPath)
{
	std::string cwd = std::filesystem::current_path().string();
#ifdef _MSC_VER
	// expected: lowercase drive letter, '\' separators
	std::string base = std::string(1, (char) std::tolower((unsigned char) cwd[0])) + cwd.substr(1);
	std::filesystem::path parent = std::filesystem::path(cwd).parent_path();
	std::string base_parent = std::string(1, (char) std::tolower((unsigned char) cwd[0])) + parent.string().substr(1);
	std::string drive = base.substr(0, 3);		// e.g. "c:\"

	EXPECT_EQ(full_path("fun.var"), base + "\\fun.var");
	EXPECT_EQ(full_path("./fun.var"), base + "\\fun.var");
	EXPECT_EQ(full_path(".\\data\\.\\fun.var"), base + "\\data\\fun.var");
	EXPECT_EQ(full_path("../fun.var"), base_parent + "\\fun.var");
	EXPECT_EQ(full_path("..x\\fun.var"), base_parent + "\\fun.var");		// scr4 quirk
	EXPECT_EQ(full_path("data//sub/\\fun.var"), base + "\\data\\sub\\fun.var");
	EXPECT_EQ(full_path("\\tmp\\fun.var"), drive + "tmp\\fun.var");
	EXPECT_EQ(full_path("/tmp/../fun.var"), drive + "fun.var");
	EXPECT_EQ(full_path("\\..\\..\\fun.var"), drive + "fun.var");
	EXPECT_EQ(full_path(""), base);
	EXPECT_EQ(full_path("."), base);
	EXPECT_EQ(full_path(std::string(1, cwd[0]) + ":fun.var"), base + "\\fun.var");
	EXPECT_EQ(full_path("C:\\Usr\\A.VAR"), "c:\\Usr\\A.VAR");
	EXPECT_EQ(full_path("c:/usr/./x/../a.var"), "c:\\usr\\a.var");
	EXPECT_EQ(full_path("\\\\server\\share\\a.var"), "\\\\server\\share\\a.var");
	EXPECT_EQ(full_path("1:a.var"), "");
	if((_getdrives() & (1UL << 25)) == 0)
		EXPECT_EQ(full_path("z:a.var"), "");		// drive z: does not exist
#else
	EXPECT_EQ(full_path("fun.var"), cwd + "/fun.var");
	EXPECT_EQ(full_path("/tmp/./x/../a.var"), "/tmp/a.var");
	EXPECT_EQ(full_path("/../a.var"), "/a.var");
#endif
}

TEST_F(UtilsTest, compressBuffer)
{
	// header = original length on sizeof(long) bytes (4 on Windows, 8 on 64-bit Linux) 
	auto header = [](long n) {
		std::vector<unsigned char> h(sizeof(long));
		std::memcpy(h.data(), &n, sizeof(long));
		return h;
	};

	// expected bytes given by the scr4 function GzipEncodeStr()
	std::string text = "IODE IODE IODE IODE";
	std::vector<unsigned char> expected = header((long) text.size());
	std::vector<unsigned char> stream = {120, 218, 243, 244, 119, 113, 85, 240, 68, 33, 0, 49, 41, 4, 229};
	expected.insert(expected.end(), stream.begin(), stream.end());
	std::vector<unsigned char> compressed = compress_buffer(text.data(), text.size());
	EXPECT_EQ(compressed, expected);
	std::vector<unsigned char> res = uncompress_buffer(compressed.data(), compressed.size());
	EXPECT_EQ(std::string(res.begin(), res.end()), text);

	// empty buffer
	expected = header(0);
	stream = {120, 218, 3, 0, 0, 0, 0, 1};
	expected.insert(expected.end(), stream.begin(), stream.end());
	compressed = compress_buffer(nullptr, 0);
	EXPECT_EQ(compressed, expected);
	EXPECT_EQ(uncompress_buffer(compressed.data(), compressed.size()).size(), 0);

	// round trip on binary data (with '\0')
	std::string data(100000, '\0');
	for(size_t i = 0; i < data.size(); i++)
		data[i] = (char) ((i * 7919) % 251);
	compressed = compress_buffer(data.data(), data.size());
	EXPECT_LT(compressed.size(), data.size());
	res = uncompress_buffer(compressed.data(), compressed.size());
	EXPECT_EQ(std::string(res.begin(), res.end()), data);

	// errors
	EXPECT_THROW(compress_buffer(nullptr, 10), std::invalid_argument);
	EXPECT_THROW(uncompress_buffer(nullptr, 10), std::invalid_argument);
	compressed = compress_buffer(text.data(), text.size());
	EXPECT_THROW(uncompress_buffer(compressed.data(), sizeof(long) - 1), std::invalid_argument);
	std::vector<unsigned char> bad = compressed;
	std::vector<unsigned char> neg = header(-5);
	std::copy(neg.begin(), neg.end(), bad.begin());
	EXPECT_THROW(uncompress_buffer(bad.data(), bad.size()), std::invalid_argument);
	// truncated zlib stream
	EXPECT_THROW(uncompress_buffer(compressed.data(), compressed.size() - 3), std::runtime_error);
	// length in the header too small
	bad = compressed;
	neg = header(5);
	std::copy(neg.begin(), neg.end(), bad.begin());
	EXPECT_THROW(uncompress_buffer(bad.data(), bad.size()), std::runtime_error);
	// corrupted zlib stream
	bad = compressed;
	bad[sizeof(long)] = 0;
	EXPECT_THROW(uncompress_buffer(bad.data(), bad.size()), std::runtime_error);
}


TEST_F(UtilsTest, resizeCharArray)
{
	// expected values given by the scr4 function SW_nrealloc()
	char* ptr;
	char* res;

	// grow: old bytes kept, new bytes set to 0
	ptr = copy_string_to_char("abc");                  // 4 bytes
	res = resize_char_array(ptr, 3, 8);
	ASSERT_NE(res, nullptr);
	EXPECT_EQ(std::string(res, 8), std::string("abc\0\0\0\0\0", 8));
	strcat(res, "defg");
	EXPECT_EQ(std::string(res), "abcdefg");

	// shrink: only the first new_size bytes are kept
	ptr = resize_char_array(res, 8, 2);
	ASSERT_NE(ptr, nullptr);
	EXPECT_EQ(std::string(ptr, 2), "ab");

	// same size: ptr returned unchanged
	res = resize_char_array(ptr, 2, 2);
	EXPECT_EQ(res, ptr);
	EXPECT_EQ(std::string(res, 2), "ab");

	// new size 0: ptr freed, nullptr returned (SW_nrealloc() exits the program here)
	res = resize_char_array(res, 2, 0);
	EXPECT_EQ(res, nullptr);

	// nullptr: new buffer set to 0
	res = resize_char_array(nullptr, 0, 5);
	ASSERT_NE(res, nullptr);
	EXPECT_EQ(std::string(res, 5), std::string(5, '\0'));
	delete[] res;
	res = resize_char_array(nullptr, 10, 3);
	ASSERT_NE(res, nullptr);
	EXPECT_EQ(std::string(res, 3), std::string(3, '\0'));
	delete[] res;
	EXPECT_EQ(resize_char_array(nullptr, 0, 0), nullptr);

	// old size 0: new buffer set to 0, ptr freed (SW_nrealloc() lost it)
	ptr = copy_string_to_char("xyz");
	res = resize_char_array(ptr, 0, 4);
	ASSERT_NE(res, nullptr);
	EXPECT_EQ(std::string(res, 4), std::string(4, '\0'));
	delete[] res;

	// binary data and large buffers
	size_t old_size = 70000;
	ptr = new char[old_size];
	for(size_t i = 0; i < old_size; i++)
		ptr[i] = (char) (1 + (i * 31) % 250);
	std::string expected(ptr, old_size);
	res = resize_char_array(ptr, old_size, 2 * old_size);
	ASSERT_NE(res, nullptr);
	EXPECT_EQ(std::string(res, old_size), expected);
	EXPECT_EQ(std::string(res + old_size, old_size), std::string(old_size, '\0'));
	ptr = resize_char_array(res, 2 * old_size, 1025);
	EXPECT_EQ(std::string(ptr, 1025), expected.substr(0, 1025));
	delete[] ptr;
}


// the expected values of the tests below come from the scr4 functions
// (SCR_replace_gnl, SCR_fprintf_esc, SCR_grep_gnl, SCR_fmt_long, SCR_change_ext...)

TEST_F(UtilsTest, replaceWord)
{
	std::string str = "AB+ABC+AB_C+AB/2";
	EXPECT_EQ(replace_word(str, "AB", "X"), 2);
	EXPECT_EQ(str, "X+ABC+AB_C+X/2");

	// '\' considered as part of a word (as in CLEC::print_definition())
	str = "\\iAB\\I+AB";
	EXPECT_EQ(replace_word(str, "AB", "X", "_\\"), 1);
	EXPECT_EQ(str, "\\iAB\\I+X");

	// accented letters (CP850) are letters
	str = "\x82" "AB AB\x82 AB";
	EXPECT_EQ(replace_word(str, "AB", "X"), 1);
	EXPECT_EQ(str, "\x82" "AB AB\x82 X");

	// the inserted text is not rescanned
	str = "A";
	EXPECT_EQ(replace_word(str, "A", "A+A"), 1);
	EXPECT_EQ(str, "A+A");

	// empty replacement, no match, nothing to replace
	str = "A+B";
	EXPECT_EQ(replace_word(str, "A", ""), 1);
	EXPECT_EQ(str, "+B");
	EXPECT_EQ(replace_word(str, "C", "D"), 0);
	EXPECT_EQ(replace_word(str, "", "D"), 0);
	EXPECT_EQ(str, "+B");
}


TEST_F(UtilsTest, escapeText)
{
	EXPECT_EQ(escape_text("say \"hi\""), "\"say \\\"hi\\\"\"");
	EXPECT_EQ(escape_text("a\\b\"c", false), "a\\\\b\\\"c");
	EXPECT_EQ(escape_text("line 1\nline 2"), "\"line 1\nline 2\"");
	EXPECT_EQ(escape_text(""), "\"\"");
	EXPECT_EQ(escape_text("", false), "");
}


TEST_F(UtilsTest, wildcardMatch)
{
	// '*' and '?'
	EXPECT_TRUE(wildcard_match("*e?t*C", "test.c"));
	EXPECT_FALSE(wildcard_match("*e?t*C", "test.c", true));
	EXPECT_TRUE(wildcard_match("*", ""));
	EXPECT_TRUE(wildcard_match("", ""));
	EXPECT_FALSE(wildcard_match("", "A"));
	EXPECT_FALSE(wildcard_match("?", ""));
	EXPECT_FALSE(wildcard_match("A", "AB"));
	EXPECT_TRUE(wildcard_match("A*", "A"));
	EXPECT_FALSE(wildcard_match("A**", "A"));
	EXPECT_FALSE(wildcard_match("A*|", "A"));

	// '!' and '|': start or end of the text accepted
	EXPECT_TRUE(wildcard_match("*!A1!*", "2*A1+B"));
	EXPECT_TRUE(wildcard_match("*!A1!*", "A1"));
	EXPECT_FALSE(wildcard_match("*!A1!*", "2*CA1+B"));
	EXPECT_TRUE(wildcard_match("|A", "A"));
	EXPECT_TRUE(wildcard_match("|A", "BA"));
	EXPECT_FALSE(wildcard_match("|A", "+A"));

	// '@' and '&'
	EXPECT_TRUE(wildcard_match("A@", "A_"));
	EXPECT_FALSE(wildcard_match("A@", "A+"));
	EXPECT_TRUE(wildcard_match("A&", "A+"));
	EXPECT_FALSE(wildcard_match("A&", "AB"));
	EXPECT_FALSE(wildcard_match("A&", "A"));

	// '\' removes the special meaning of the next character
	EXPECT_TRUE(wildcard_match("A\\*B", "A*B"));
	EXPECT_FALSE(wildcard_match("A\\*B", "AXB"));

	// other character than '*'
	EXPECT_TRUE(wildcard_match("A#", "ABC", false, '#'));
	EXPECT_FALSE(wildcard_match("A*", "ABC", false, '#'));
	EXPECT_TRUE(wildcard_match("A*", "a*", false, '#'));

	// accented letters (CP850): only equal to themselves, not letters for '@' and '&'
	EXPECT_TRUE(wildcard_match("\x82", "\x82"));
	EXPECT_FALSE(wildcard_match("\x82", "E"));
	EXPECT_FALSE(wildcard_match("@", "\x82"));
	EXPECT_TRUE(wildcard_match("&", "\x82"));
}


TEST_F(UtilsTest, formatLong)
{
	EXPECT_EQ(format_long(123456, "9990-00-00"), "  12-34-56");
	EXPECT_EQ(format_long(123456, "TVA : 000-000-000"), "TVA : 000-123-456");
	EXPECT_EQ(format_long(123456, "999"), "456");
	EXPECT_EQ(format_long(5, "xX9.00"), "   .05");
	EXPECT_EQ(format_long(0, "999"), "  0");
	EXPECT_EQ(format_long(12, ""), "");
}


TEST_F(UtilsTest, changeFileExtension)
{
	EXPECT_EQ(change_file_extension("test.idx", "dat"), "test.dat");
	EXPECT_EQ(change_file_extension("test.idx", ".dat"), "test.dat");
	EXPECT_EQ(change_file_extension("test.", "dat"), "test.dat");
	EXPECT_EQ(change_file_extension("test", "dat"), "test.dat");
	EXPECT_EQ(change_file_extension("a.b.c", "dat"), "a.b.dat");
	EXPECT_EQ(change_file_extension("dir.1/test", "dat"), "dir.1/test.dat");
	EXPECT_EQ(change_file_extension("c:\\dir.1\\test", "dat"), "c:\\dir.1\\test.dat");
	EXPECT_EQ(change_file_extension("test.dat", ""), "test");
	EXPECT_EQ(change_file_extension(".rep", "a2m"), ".a2m");
	EXPECT_EQ(change_file_extension("", "dat"), ".dat");
}


TEST_F(UtilsTest, appendFile)
{
	std::filesystem::path dir = std::filesystem::temp_directory_path();
	std::string file1 = (dir / "iode_utils_append_1.txt").string();
	std::string file2 = (dir / "iode_utils_append_2.txt").string();
	std::string missing = (dir / "iode_utils_missing.txt").string();
	std::string no_dir = (dir / "iode_utils_no_dir" / "file.txt").string();
	std::filesystem::remove(file2);
	std::filesystem::remove(missing);

	std::string content1("a\r\nb\n\0\x1a\xff", 8);
	{
		std::ofstream out(file1, std::ios::binary);
		out.write(content1.data(), content1.size());
	}

	// binary copy; the output file is created
	std::string content;
	EXPECT_EQ(append_file(file1, file2), 0);
	EXPECT_EQ(read_binary_file(file2, content), 0);
	EXPECT_EQ(content, content1);
	EXPECT_EQ(append_file(file1, file2), 0);
	EXPECT_EQ(read_binary_file(file2, content), 0);
	EXPECT_EQ(content, content1 + content1);

	// same file
	EXPECT_EQ(append_file(file1, file1), 0);
	EXPECT_EQ(read_binary_file(file1, content), 0);
	EXPECT_EQ(content, content1 + content1);

	// errors: the output file is not created if the input file does not exist
	EXPECT_EQ(append_file(missing, file2), -1);
	EXPECT_EQ(append_file(missing, missing), -1);
	EXPECT_FALSE(std::filesystem::exists(missing));
	EXPECT_EQ(append_file(file1, no_dir), -2);
	EXPECT_EQ(read_binary_file(missing, content), -1);
	EXPECT_EQ(content, "");

	std::filesystem::remove(file1);
	std::filesystem::remove(file2);
}


TEST_F(UtilsTest, convertFileToUtf8)
{
	std::filesystem::path dir = std::filesystem::temp_directory_path();
	std::string filein = (dir / "iode_utils_codepage.txt").string();
	std::string fileout = (dir / "iode_utils_utf8.txt").string();
	std::string no_dir = (dir / "iode_utils_no_dir" / "file.txt").string();
	auto write = [&filein](const std::string& text)
	{
		std::ofstream out(filein, std::ios::binary);
		out.write(text.data(), text.size());
	};
	std::string content;

	// OEM
	write("\x82t\x82\r\n");
	EXPECT_EQ(convert_file_to_utf8(filein, fileout, false), 0);
	EXPECT_EQ(read_binary_file(fileout, content), 0);
	EXPECT_EQ(content, "\xEF\xBB\xBF\xC3\xA9t\xC3\xA9\r\n");

	// ANSI, without byte order mark
	write("\xE9t\xE9\r\n");
	EXPECT_EQ(convert_file_to_utf8(filein, fileout, true, false), 0);
	EXPECT_EQ(read_binary_file(fileout, content), 0);
	EXPECT_EQ(content, "\xC3\xA9t\xC3\xA9\r\n");

	// same file
	EXPECT_EQ(convert_file_to_utf8(filein, filein, true, false), 0);
	EXPECT_EQ(read_binary_file(filein, content), 0);
	EXPECT_EQ(content, "\xC3\xA9t\xC3\xA9\r\n");

	// errors
	EXPECT_EQ(convert_file_to_utf8(no_dir, fileout, true), -1);
	EXPECT_EQ(convert_file_to_utf8(filein, no_dir, true), -2);

	std::filesystem::remove(filein);
	std::filesystem::remove(fileout);
}
