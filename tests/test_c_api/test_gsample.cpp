#include "pch.h"


class GSampleTest : public TestAbstract, public ::testing::Test
{
protected:
    void SetUp() override
    {
        // sample 1960Y1:2015Y1
        global_ws_var->load(str_input_test_dir + "fun.av");
    }

    void TearDown() override
    {
        global_ws_var->clear();
    }

    // Compiles a GSample and returns its columns as text: <period>[<op><period>][<file>[<op><file>]] ...
    // Returns an empty string if the compilation fails.
    std::string compile(const std::string& gsample)
    {
        std::vector<COL> columns = compile_gsample((char*) gsample.c_str());
        std::vector<std::string> texts;
        for(const COL& column : columns)
        {
            std::string text = column.cl_per[0].to_string();
            if(column.cl_opy != COL_NOP)
                text += std::string(COL_OPERS[column.cl_opy - COL_NOP]) + column.cl_per[1].to_string();
            text += "[" + std::to_string(column.cl_fnb[0]);
            if(column.cl_opf != COL_NOP)
                text += std::string(COL_OPERS[column.cl_opf - COL_NOP]) + std::to_string(column.cl_fnb[1]);
            text += "]";
            texts.push_back(text);
        }
        return join(texts, " ");
    }

    void set_sample(const std::string& from, const std::string& to)
    {
        global_ws_var->clear();
        global_ws_var->set_sample(from, to);
    }
};


TEST_F(GSampleTest, Periods)
{
    EXPECT_EQ(compile("2000"), "2000Y1[1]");
    EXPECT_EQ(compile("2000;2001"), "2000Y1[1] 2001Y1[1]");
    EXPECT_EQ(compile("  2000 ; 2001 "), "2000Y1[1] 2001Y1[1]");
    // years < 50 -> 20xx, years < 200 -> 19xx
    EXPECT_EQ(compile("00;99;50;49;150;199;200"),
              "2000Y1[1] 1999Y1[1] 1950Y1[1] 2049Y1[1] 2050Y1[1] 2099Y1[1] 200Y1[1]");
    EXPECT_EQ(compile("2000Y1"), "2000Y1[1]");
    EXPECT_EQ(compile("2000y1"), "2000Y1[1]");
    EXPECT_EQ(compile("2000Q1"), "2000Q1[1]");
    EXPECT_EQ(compile("2000q2"), "2000Q2[1]");
    EXPECT_EQ(compile("2000M12"), "2000M12[1]");
    EXPECT_EQ(compile("2000W52"), "2000W52[1]");
    EXPECT_EQ(compile("2000M13"), "");
    EXPECT_EQ(compile("2000M0"), "");
    EXPECT_EQ(compile("2000Q5"), "");
    EXPECT_EQ(compile("2000X1"), "");
}

TEST_F(GSampleTest, PeriodOperations)
{
    EXPECT_EQ(compile("2000/1999"), "2000Y1/1999Y1[1]");
    EXPECT_EQ(compile("2000-1999"), "2000Y1-1999Y1[1]");
    EXPECT_EQ(compile("2000--1990"), "2000Y1--1990Y1[1]");
    EXPECT_EQ(compile("2000~1990"), "2000Y1^1990Y1[1]");
    EXPECT_EQ(compile("2000^1990"), "2000Y1^1990Y1[1]");
    EXPECT_EQ(compile("2000+2005"), "2000Y1+2005Y1[1]");
    EXPECT_EQ(compile("2000=1990"), "2000Y1=1990Y1[1]");
    EXPECT_EQ(compile("2000Y1/1999Y1"), "2000Y1/1999Y1[1]");
    EXPECT_EQ(compile("2000Q3/2000Q1<2"), "2000Q3/1999Q3[1]");
    EXPECT_EQ(compile("2000Q3/2000Q1>1"), "2000Q3/2000Q2[1]");
}

TEST_F(GSampleTest, DoubleSlash)
{
    // '//' after a period is the operator "mean growth rate", not a comment
    EXPECT_EQ(compile("2000//1990"), "2000Y1//1990Y1[1]");
    EXPECT_EQ(compile("2000 // 1990"), "2000Y1//1990Y1[1]");
    EXPECT_EQ(compile("2000//1990;2001//1991"), "2000Y1//1990Y1[1] 2001Y1//1991Y1[1]");
    EXPECT_EQ(compile("2000;2002;2004//2003;2006[1;2];2008[1+2];2010/2009[1^2]"),
              "2000Y1[1] 2002Y1[1] 2004Y1//2003Y1[1] 2006Y1[1] 2006Y1[2] 2008Y1[1+2] 2010Y1/2009Y1[1^2]");
    // after an operation on 2 periods, '//' starts a comment
    // (with the scr4 YY lexer, the result depended on the GSamples compiled before)
    EXPECT_EQ(compile("2000/1999//comment"), "2000Y1/1999Y1[1]");
    EXPECT_EQ(compile("2000;2001"), "2000Y1[1] 2001Y1[1]");
    EXPECT_EQ(compile("2000/1999//comment"), "2000Y1/1999Y1[1]");
    EXPECT_EQ(compile("2000 /* c */ ;2001"), "2000Y1[1] 2001Y1[1]");
}

TEST_F(GSampleTest, Repetitions)
{
    EXPECT_EQ(compile("2000:5"), "2000Y1[1] 2001Y1[1] 2002Y1[1] 2003Y1[1] 2004Y1[1]");
    EXPECT_EQ(compile("2000:5*2"), "2000Y1[1] 2002Y1[1] 2004Y1[1] 2006Y1[1] 2008Y1[1]");
    EXPECT_EQ(compile("2000:3*-2"), "2000Y1[1] 1998Y1[1] 1996Y1[1]");
    EXPECT_EQ(compile("2000:3*P"), "2000Y1[1] 2001Y1[1] 2002Y1[1]");
    EXPECT_EQ(compile("2000:3*-P"), "2000Y1[1] 1999Y1[1] 1998Y1[1]");
    EXPECT_EQ(compile("2000:P"), "2000Y1[1]");
    EXPECT_EQ(compile("2000:PER"), "2000Y1[1]");
    // keywords are case sensitive
    EXPECT_EQ(compile("2000:p"), "");
    EXPECT_EQ(compile("(99:3;2000/99:3)[1;2]:2"),
              "1999Y1[1] 1999Y1[2] 2000Y1[1] 2000Y1[2] 2001Y1[1] 2001Y1[2] "
              "2000Y1/1999Y1[1] 2000Y1/1999Y1[2] 2001Y1/2000Y1[1] 2001Y1/2000Y1[2] 2002Y1/2001Y1[1] 2002Y1/2001Y1[2] "
              "2000Y1[1] 2000Y1[2] 2001Y1[1] 2001Y1[2] 2002Y1[1] 2002Y1[2] "
              "2001Y1/2000Y1[1] 2001Y1/2000Y1[2] 2002Y1/2001Y1[1] 2002Y1/2001Y1[2] 2003Y1/2002Y1[1] 2003Y1/2002Y1[2]");
    EXPECT_EQ(compile("((2000;2001):2)[1;2]"),
              "2000Y1[1] 2000Y1[2] 2001Y1[1] 2001Y1[2] 2001Y1[1] 2001Y1[2] 2002Y1[1] 2002Y1[2]");
    EXPECT_EQ(compile("  2000 : 3 * 2  [ 1 ; 2 ] "),
              "2000Y1[1] 2000Y1[2] 2002Y1[1] 2002Y1[2] 2004Y1[1] 2004Y1[2]");
}

TEST_F(GSampleTest, Files)
{
    EXPECT_EQ(compile("2000[1+2]"), "2000Y1[1+2]");
    EXPECT_EQ(compile("2000[1-2]"), "2000Y1[1-2]");
    EXPECT_EQ(compile("2000[1/2]"), "2000Y1[1/2]");
    EXPECT_EQ(compile("2000[1^2]"), "2000Y1[1^2]");
    EXPECT_EQ(compile("2000[1~2]"), "2000Y1[1^2]");
    EXPECT_EQ(compile("2000[1=2]"), "2000Y1[1=2]");
    EXPECT_EQ(compile("2000:5[1;2]"),
              "2000Y1[1] 2000Y1[2] 2001Y1[1] 2001Y1[2] 2002Y1[1] 2002Y1[2] 2003Y1[1] 2003Y1[2] 2004Y1[1] 2004Y1[2]");
    EXPECT_EQ(compile("2000/1999:3*-1[1/2;2-1;1]"),
              "2000Y1/1999Y1[1/2] 2000Y1/1999Y1[2-1] 2000Y1/1999Y1[1] "
              "1999Y1/1998Y1[1/2] 1999Y1/1998Y1[2-1] 1999Y1/1998Y1[1] "
              "1998Y1/1997Y1[1/2] 1998Y1/1997Y1[2-1] 1998Y1/1997Y1[1]");
    // file numbers must be in [1, 10]
    EXPECT_EQ(compile("2000[11]"), "");
    EXPECT_EQ(compile("2000[0]"), "");
    EXPECT_EQ(compile("2000[1;"), "");
    EXPECT_EQ(compile("2000[1;2"), "");
    EXPECT_EQ(compile("2000[1+]"), "");
    EXPECT_EQ(compile("2000[]"), "");
    EXPECT_EQ(compile("2000[1][2]"), "");
}

TEST_F(GSampleTest, Shifts)
{
    EXPECT_EQ(compile("2000<1"), "1999Y1[1]");
    EXPECT_EQ(compile("2000>1"), "2001Y1[1]");
    EXPECT_EQ(compile("2000<0"), "2000Y1[1]");
    EXPECT_EQ(compile("2000>0"), "2000Y1[1]");
    EXPECT_EQ(compile("2000<2>1"), "1999Y1[1]");
    EXPECT_EQ(compile("2000Q3<0>1"), "2000Q2[1]");
    EXPECT_EQ(compile("2000<P"), "1999Y1[1]");
    EXPECT_EQ(compile("2000>PER"), "2001Y1[1]");
    EXPECT_EQ(compile("2000<"), "");
    EXPECT_EQ(compile("2000>-1"), "");
    EXPECT_EQ(compile("2000<abc"), "");
}

TEST_F(GSampleTest, SampleKeywords)
{
    EXPECT_EQ(compile("EOS"), "2015Y1[1]");
    EXPECT_EQ(compile("BOS"), "1960Y1[1]");
    EXPECT_EQ(compile("EOS1"), "2015Y1[1]");
    EXPECT_EQ(compile("BOSW"), "1960Y1[1]");
    EXPECT_EQ(compile("EOS:3"), "2015Y1[1] 2016Y1[1] 2017Y1[1]");
    EXPECT_EQ(compile("BOS:3*2"), "1960Y1[1] 1962Y1[1] 1964Y1[1]");
    EXPECT_EQ(compile("EOS/EOS<1"), "2015Y1/2014Y1[1]");
    EXPECT_EQ(compile("2000:3;(2000;2001)[1;2];EOS-BOS"),
              "2000Y1[1] 2001Y1[1] 2002Y1[1] 2000Y1[1] 2000Y1[2] 2001Y1[1] 2001Y1[2] 2015Y1-1960Y1[1]");
    // keywords are case sensitive
    EXPECT_EQ(compile("eos"), "");
    EXPECT_EQ(compile("Eos"), "");

    set_sample("2000Q1", "2010Q4");
    EXPECT_EQ(compile("EOS"), "2010Q4[1]");
    EXPECT_EQ(compile("BOS"), "2000Q1[1]");
    EXPECT_EQ(compile("EOS1"), "2010Q1[1]");
    EXPECT_EQ(compile("EOSM1"), "2010Q1[1]");
    EXPECT_EQ(compile("EOS:3"), "2010Q4[1] 2011Q1[1] 2011Q2[1]");
    EXPECT_EQ(compile("EOS/EOS<1"), "2010Q4/2010Q3[1]");
    // P = number of periods per year of the workspace
    EXPECT_EQ(compile("2000Q1:P"), "2000Q1[1] 2000Q2[1] 2000Q3[1] 2000Q4[1]");
    EXPECT_EQ(compile("2000<P"), "1996Y1[1]");
    EXPECT_EQ(compile("2000>PER"), "2004Y1[1]");
    EXPECT_EQ(compile("2000:3*-P"), "2000Y1[1] 1996Y1[1] 1992Y1[1]");

    set_sample("1990M1", "2000M12");
    EXPECT_EQ(compile("EOS"), "2000M12[1]");
    EXPECT_EQ(compile("BOS1"), "1990M1[1]");
    EXPECT_EQ(compile("EOS1"), "2000M1[1]");
    EXPECT_EQ(compile("2000<P"), "1988Y1[1]");
}

TEST_F(GSampleTest, SyntaxErrors)
{
    EXPECT_EQ(compile(""), "");
    EXPECT_EQ(compile(";"), "");
    EXPECT_EQ(compile("2000;"), "");
    EXPECT_EQ(compile(";2000"), "");
    EXPECT_EQ(compile("("), "");
    EXPECT_EQ(compile("()"), "");
    EXPECT_EQ(compile("2000:"), "");
    EXPECT_EQ(compile("2000:3:2"), "");
    EXPECT_EQ(compile("2000:3*"), "");
    EXPECT_EQ(compile("2000:-3"), "");
    EXPECT_EQ(compile("2000 2001"), "");
    EXPECT_EQ(compile("2000*2"), "");
    EXPECT_EQ(compile("2000/"), "");
    EXPECT_EQ(compile("2000//"), "");
    EXPECT_EQ(compile("/2000"), "");
    EXPECT_EQ(compile("abc"), "");
    EXPECT_EQ(compile("2000abc"), "");
    EXPECT_EQ(compile("2000.5"), "");
    EXPECT_EQ(compile("\"2000\""), "");
    EXPECT_EQ(compile("2000,2001"), "");
    EXPECT_EQ(compile("2000#"), "");
    EXPECT_EQ(compile_gsample(nullptr).size(), 0);
}
