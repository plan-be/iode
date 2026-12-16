#include "pch.h"

extern std::string A2M_IMGPATH;
extern std::string A2M_IGNORECHARS;
extern std::vector<double> A2M_TWIDTHS;

/**
 *  Conversion of the A2M files of tests/data/a2m (read by the A2M engine, see legacy/a2m) to RTF, HTML,
 *  MIF, CSV and Markdown. The results are compared to the files tests/data/a2m/<name>.ref.<format>.
 */
class A2mTest : public TestAbstract, public ::testing::Test
{
protected:
    std::filesystem::path old_path;
    std::filesystem::path a2m_dir;

public:
    void SetUp() override
    {
        a2m_dir = std::filesystem::path(str_input_test_dir) / "a2m";
        // the names of the files included by the A2M files are relative
        old_path = std::filesystem::current_path();
        std::filesystem::current_path(a2m_dir);

        A2mMessage_toggle(0);
        set_default_settings();
    }

    void TearDown() override
    {
        A2mMessage_toggle(1);
        set_default_settings();
        std::filesystem::current_path(old_path);
    }

protected:
    // resets the settings changed by the A2M files or by the other tests
    void set_default_settings()
    {
        A2M_ESCCH = '\\';
        A2M_CMDCH = '.';
        A2M_SEPCH = '&';
        A2M_DEFCH = '&';
        A2M_LFON = A2M_BLON = 0;
        A2M_CURTAG = "par_0";
        A2M_IMGPATH.clear();
        A2M_IGNORECHARS.clear();
        A2M_TWIDTHS.clear();
        A2M_PGHEAD.reset();
        A2M_PGFOOT.reset();

        A2M_FONTSIZE = 10;
        A2M_FONTINCR = 2;
        A2M_FONTFAMILY = 'H';
        A2M_TFONTSIZE = 8;
        A2M_TFONTFAMILY = 'H';
        A2M_NUMBERS = 1;
        A2M_MAXPARLEVEL = 7;
        A2M_TBREAK = 1;
        A2M_TPAGE = A2M_GPAGE = 0;
        A2M_GR_MULTIBAR = 0;
        A2M_TSHADING_COL[0] = A2M_TSHADING_COL[1] = 4;
        A2M_TSHADING_BRUSH[0] = 7;
        A2M_TSHADING_BRUSH[1] = 5;

        A2M_TOPS_AUTO = A2M_TOPS_CASE = 1;
        A2M_TOPS_PARTIAL = A2M_TOPS_TITLE = 0;

        A2M_RTF_TITLE.clear();
        A2M_RTF_COPYRIGHT.clear();
        A2M_RTF_TCOLOR = A2M_RTF_TBORDER = A2M_RTF_TSPLIT = A2M_RTF_COMPRESS = 1;
        A2M_RTF_TOC = A2M_RTF_HLINES = A2M_RTF_VLINES = 0;
        A2M_RTF_TWIDTH = 165;
        A2M_RTF_TCOL1 = 60;
        A2M_RTF_TCOLN = 15;

        A2M_FRM_TCOLOR = A2M_FRM_TSPLIT = 1;
        A2M_FRM_TBORDER = 2;
        A2M_FRM_HLINES = A2M_FRM_VLINES = 0;
        A2M_FRM_TWIDTH = 165;
        A2M_FRM_TCOL1 = 60;
        A2M_FRM_TCOLN = 15;

        A2M_HTML_TITLE.clear();
        A2M_HTML_STYLE.clear();
        A2M_HTML_RELSTYLE.clear();
        A2M_HTML_BODY.reset();
        A2M_HTML_TABLECLASS.reset();
        A2M_HTML_TRCLASS.reset();
        A2M_HTML_THCLASS.reset();
        A2M_HTML_TDCLASS.reset();
        A2M_HTML_TBORDER = 1;
        A2M_HTML_TCOLOR = A2M_HTML_TOC = A2M_HTML_STRIP = 0;
    }

    // converts <name>.a2m and compares the result to <name>.ref.<format>
    void check(const std::string& name, const std::string& format)
    {
        std::string a2mfile = name + ".a2m";
        std::string outfile = str_output_test_dir + name + "." + format;
        std::string reffile = (a2m_dir / (name + ".ref." + format)).string();

        int dest = 0;
        if(format == "rtf")       dest = A2M_DESTRTF;
        else if(format == "html") dest = A2M_DESTHTML;
        else if(format == "mif")  dest = A2M_DESTFRM;
        else if(format == "csv")  dest = A2M_DESTCSV;

        int rc;
        if(format == "md")
            rc = A2mToMD(a2mfile, outfile);
        else
        {
            std::unique_ptr<A2MOUTPUT> output = A2mNewOutput(dest);
            ASSERT_NE(output, nullptr);
            rc = A2mConvert(a2mfile, *output, outfile, 0);
        }
        ASSERT_EQ(rc, 0);
        compare_files(reffile, outfile);
    }
};


// paragraphs, text attributes, accented characters, commands that change the reading of the file
TEST_F(A2mTest, Text)
{
    for(const std::string format : {"rtf", "html", "mif", "csv", "md"})
    {
        set_default_settings();
        check("a2m_text", format);
    }
}

TEST_F(A2mTest, Tables)
{
    for(const std::string format : {"rtf", "html", "mif", "csv", "md"})
    {
        set_default_settings();
        check("a2m_tables", format);
    }
}

TEST_F(A2mTest, Graphs)
{
    for(const std::string format : {"html", "csv", "md"})
    {
        set_default_settings();
        check("a2m_graphs", format);
    }
}

// macros (.define), conditions (.ifdef) and included files (.include)
TEST_F(A2mTest, Macros)
{
    for(const std::string format : {"rtf", "html", "csv", "md"})
    {
        set_default_settings();
        check("a2m_macros", format);
    }
}

// topics and automatic links to the topics
TEST_F(A2mTest, Topics)
{
    for(const std::string format : {"rtf", "html", "csv", "md"})
    {
        set_default_settings();
        check("a2m_topics", format);
    }
}

// A2M text recorded in memory: a macro name and a line are recorded in two parts
TEST_F(A2mTest, Memory)
{
    std::string outfile = str_output_test_dir + "a2m_memory.csv";
    {
        A2MFILE af("", 2);
        ASSERT_TRUE(af.is_open());
        ASSERT_EQ(af.mem_begin(A2M_DESTCSV, outfile, 0), 0);
        af.mem_record(".define NAME value\n.define NAME2 other\nBefore ");
        af.mem_record("the table: &NA");
        af.mem_record("ME2; &NAME\n\n");
        af.mem_flush();
        af.mem_record(".tb 2\n&1Lcell&1R");
        af.mem_record("12.5\n.te\n");
        af.mem_flush();
        af.mem_record("After the table");
        af.mem_end();
    }

    std::ifstream file(outfile);
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    EXPECT_EQ(content, "\"Before the table: other value\"\n\"cell\",\"12.5\",\n\"After the table\"\n");
}

// position of an error in the file
TEST_F(A2mTest, ErrorPosition)
{
    A2MFILE af("a2m_include.inc", 0);
    ASSERT_TRUE(af.is_open());
    std::unique_ptr<A2MOBJ> ao = af.read_obj();
    ASSERT_NE(ao, nullptr);
    EXPECT_EQ(ao->ao_type, A2M_PAR);
    EXPECT_EQ(af.error_msg(), "a2m_include.inc[3;6]");
    ao = af.read_obj();
    ASSERT_NE(ao, nullptr);
    EXPECT_EQ(ao->ao_type, A2M_TBL);
    EXPECT_EQ(af.error_msg(), "a2m_include.inc[6;2]");
}

// characters and texts encoded in CP850
TEST(OemTextTest, Characters)
{
    std::string oem = "\x82t\x82 \x80\x97";      // été ÇÙ in CP850 (97 = ù)
    std::string ansi = "\xe9t\xe9 \xc7\xf9";

    EXPECT_EQ(oem_to_ansi(oem), ansi);
    EXPECT_EQ(ansi_to_oem(ansi), oem);
    EXPECT_EQ(oem_upper("\x82t\x82_1"), "ETE_1");
    EXPECT_EQ(ascii_lower("AbC\x90"), "abc\x90");
    EXPECT_EQ(strip_end("text \t\n"), "text");
    EXPECT_EQ(strip_end(" \n"), "");

    EXPECT_TRUE(is_oem_alnum(0x82));
    EXPECT_TRUE(is_oem_alnum('9'));
    EXPECT_FALSE(is_oem_alnum('_'));
    EXPECT_FALSE(is_oem_alnum(EOF));
    EXPECT_TRUE(is_char_in('b', "abc"));
    EXPECT_FALSE(is_char_in(0, "abc"));
    EXPECT_FALSE(is_char_in(EOF, "abc\xff"));

    // the ASCII characters, EOF and the negative codes are not changed
    for(int ch = -128; ch < 128; ch++)
    {
        EXPECT_EQ(oem_to_ansi_char(ch), ch);
        EXPECT_EQ(ansi_to_oem_char(ch), ch);
    }
}

// conversions between CP850, CP1252 and UTF-8
TEST(OemTextTest, CodePages)
{
    // all the characters from 160 to 255 exist in both CP850 and CP1252
    for(int ch = 160; ch < 256; ch++)
    {
        EXPECT_GE(ansi_to_oem_char(ch), 128) << ch;
        EXPECT_EQ(oem_to_ansi_char(ansi_to_oem_char(ch)), ch) << ch;
    }

    // o with stroke, O with stroke, a, A, o and O with tilde, eth, thorn, copyright, registered, pilcrow
    // (wrong in scr4)
    const std::string oem = "\x9b\x9d\xc6\xc7\xe4\xe5\xd0\xe7\xb8\xa9\xf4";
    const std::string ansi = "\xf8\xd8\xe3\xc3\xf5\xd5\xf0\xfe\xa9\xae\xb6";
    const std::string utf8 = "\xC3\xB8\xC3\x98\xC3\xA3\xC3\x83\xC3\xB5\xC3\x95\xC3\xB0\xC3\xBE\xC2\xA9\xC2\xAE\xC2\xB6";
    EXPECT_EQ(oem_to_ansi(oem), ansi);
    EXPECT_EQ(ansi_to_oem(ansi), oem);
    EXPECT_EQ(convert_codepage(oem, CODEPAGE_OEM, CODEPAGE_ANSI), ansi);
    EXPECT_EQ(convert_codepage(oem, CODEPAGE_OEM, CODEPAGE_UTF8), utf8);
    EXPECT_EQ(convert_codepage(utf8, CODEPAGE_UTF8, CODEPAGE_OEM), oem);
    EXPECT_EQ(convert_codepage(utf8, CODEPAGE_UTF8, CODEPAGE_ANSI), ansi);
    EXPECT_EQ(convert_codepage(oem, CODEPAGE_OEM, CODEPAGE_OEM), oem);

    // characters that do not exist in the other code page: a similar one or '?'
    EXPECT_EQ(oem_to_ansi("\xc4"), "-");                                                    // horizontal line
    EXPECT_EQ(convert_codepage("\xE2\x80\x99", CODEPAGE_UTF8, CODEPAGE_OEM), "'");          // right quote
    EXPECT_EQ(convert_codepage("a\xE4\xB8\xAD" "b", CODEPAGE_UTF8, CODEPAGE_OEM), "a?b");   // Chinese
    EXPECT_EQ(oem_to_ansi(std::string(1, '\xdb')).size(), 1u);

    // null characters and long texts
    std::string text("\x82\0\x82", 3);
    EXPECT_EQ(convert_codepage(text, CODEPAGE_OEM, CODEPAGE_UTF8), std::string("\xC3\xA9\0\xC3\xA9", 5));
    EXPECT_EQ(convert_codepage("", CODEPAGE_OEM, CODEPAGE_UTF8), "");
    std::string expected;
    for(int i = 0; i < 5000; i++) expected += "\xC3\xA9";
    EXPECT_EQ(convert_codepage(std::string(5000, '\x82'), CODEPAGE_OEM, CODEPAGE_UTF8), expected);
    EXPECT_EQ(convert_codepage(expected, CODEPAGE_UTF8, CODEPAGE_OEM), std::string(5000, '\x82'));
}

// expected values: SCR_is_alpha(), SCR_is_lower(), SCR_lower_char()
TEST(OemTextTest, Letters)
{
    EXPECT_TRUE(is_oem_alpha('a'));
    EXPECT_TRUE(is_oem_alpha('Z'));
    EXPECT_TRUE(is_oem_alpha(0x82));            // e acute
    EXPECT_FALSE(is_oem_alpha('1'));
    EXPECT_FALSE(is_oem_alpha('_'));
    EXPECT_FALSE(is_oem_alpha(0x82 - 256));     // negative code (signed char): not a letter
    EXPECT_FALSE(is_oem_alpha(0));

    EXPECT_TRUE(is_oem_lower('a'));
    EXPECT_FALSE(is_oem_lower('A'));
    EXPECT_FALSE(is_oem_lower('1'));
    EXPECT_TRUE(is_oem_lower(0x82));            // e acute
    EXPECT_TRUE(is_oem_lower(0x90));            // E acute: changed by oem_upper_char() too

    EXPECT_EQ(ascii_lower_char('A'), 'a');
    EXPECT_EQ(ascii_lower_char('z'), 'z');
    EXPECT_EQ(ascii_lower_char(0x90), 0x90);
}

TEST(OemTextTest, Utf8)
{
    EXPECT_EQ(oem_ansi_to_utf8("", false), "");
    EXPECT_EQ(oem_ansi_to_utf8("abc\r\n", false), "abc\r\n");
    EXPECT_EQ(oem_ansi_to_utf8("\x82t\x82 \x80\x97", false), "\xC3\xA9t\xC3\xA9 \xC3\x87\xC3\xB9");
    EXPECT_EQ(oem_ansi_to_utf8("\xe9t\xe9 \xc7\xf9", true), "\xC3\xA9t\xC3\xA9 \xC3\x87\xC3\xB9");
    // sharp s, micro sign, not sign, box drawing (wrong or removed in scr4)
    EXPECT_EQ(oem_ansi_to_utf8("\xe1\xe6\xaa\xc4", false), "\xC3\x9F\xC2\xB5\xC2\xAC\xE2\x94\x80");
    // pound sign, euro sign, right quote, bullet (wrong in scr4)
    EXPECT_EQ(oem_ansi_to_utf8("\xa3\x80\x92\x95", true), "\xC2\xA3\xE2\x82\xAC\xE2\x80\x99\xE2\x80\xA2");
}

TEST(A2mReaderTest, Values)
{
    A2MREADER reader("", true);
    ASSERT_TRUE(reader.is_open());

    reader.append("  word_1;  -12 3.5e2 a,b \"not read\"");
    reader.skip_spaces();
    EXPECT_EQ(reader.read_word(50), "word_1");
    EXPECT_EQ(reader.get_char(), ';');
    EXPECT_EQ(reader.read_long(), -12);
    EXPECT_EQ(reader.read_double(), 350.0);
    EXPECT_EQ(reader.read_long(), 0);           // not a number: nothing is read
    EXPECT_EQ(reader.read_string(255), "a,b");
    reader.push_front("end of the line\nnext: ");
    EXPECT_EQ(reader.read_line(), "end of the line");
    EXPECT_EQ(reader.read_to_chars("\""), "next:  ");
    reader.skip_to_eol();
    EXPECT_EQ(reader.get_char(), EOF);

    // "quoted ""string""" with the escape char '#' (the first '"' is already read)
    reader.append("a #\"title#\" ##1\" b");
    EXPECT_EQ(reader.read_quoted_string(), "a \"title\" #1");
    EXPECT_EQ(reader.get_char(), ' ');
    EXPECT_EQ(reader.get_char(), 'b');
    EXPECT_FALSE(A2MREADER("file_not_found.a2m", false).is_open());
}

TEST(A2mReaderTest, Preprocessor)
{
    A2MREADER reader("", true);

    reader.append(".define A one\n.define B &A; two#\nthree\n&B &A;&C.\n");
    EXPECT_EQ(reader.read_line(), "one two");
    EXPECT_EQ(reader.read_line(), "three one&C.");

    reader.append(".ifdef A\nyes\n.else\nno\n.endif\n.undef A\n.ifdef A\nyes\n.else\nno\n.endif\n.other x\n");
    EXPECT_EQ(reader.read_line(), "yes");
    EXPECT_EQ(reader.read_line(), "no");
    EXPECT_EQ(reader.read_line(), ".other x");

    // the last line is skipped even if it does not end with a new line
    reader.append(".ifdef A\nskipped\n.other");
    EXPECT_EQ(reader.get_char(), EOF);

    // other directive and macro characters (a directive is always after an end of line)
    reader.directive_char = '!';
    reader.macro_char = '%';
    reader.append("\n!define D\t4\n.define %D &D\n");
    EXPECT_EQ(reader.read_line(), "");
    EXPECT_EQ(reader.read_line(), ".define 4 &D");
}
