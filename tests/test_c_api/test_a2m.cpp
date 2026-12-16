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
