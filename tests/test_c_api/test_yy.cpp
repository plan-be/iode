#include "pch.h"

#include <random>

// the tests compare the values returned by Tokenizer and by the scr4 YY functions
static_assert(TOKEN_EOF == YY_EOF && TOKEN_LONG == YY_LONG && TOKEN_DOUBLE == YY_DOUBLE
              && TOKEN_STRING == YY_STRING && TOKEN_SPECIAL == YY_SPECIAL
              && TOKEN_COMMENT == YY_COMMENT && TOKEN_LETTER == YY_LETTER && TOKEN_WORD == YY_WORD
              && TOKEN_UNKNOWN == YY_UNKNOWN && TOKEN_MEMORY_FULL == YY_MEMORY_FULL
              && TOKEN_ERROR == YY_ERROR, "token types different from the scr4 ones");
static_assert(TOKEN_FILE == YY_FILE && TOKEN_MEM == YY_MEM && TOKEN_STDIN == YY_STDIN,
              "input types different from the scr4 ones");


// Keywords used by the tests: words and operators of 1 and 2 chars
static const std::vector<TokenKeyword> TEST_KEYWORDS = {
    { "SAMPLE", 1001 }, { "LEFT", TABLE_CELL_LEFT }, { "CENTER", TABLE_CELL_CENTER },
    { "RIGHT", TABLE_CELL_RIGHT }, { "{", 1010 }, { "}", 1011 }, { "<", 1020 }, { "<=", 1021 },
    { "<>", 1022 }, { ">", 1023 }, { ">=", 1024 }, { "=", 1025 }
};

// State of a lexer after one operation
struct YYState
{
    int         ret;
    std::string text;
    long        lval;
    double      dval;
    std::string err;

    bool operator==(const YYState& other) const
    {
        if(ret != other.ret || text != other.text || err != other.err) return false;
        if(ret == TOKEN_LONG && lval != other.lval) return false;
        if(ret == TOKEN_DOUBLE && !(dval == other.dval || (std::isnan(dval) && std::isnan(other.dval))))
            return false;
        return true;
    }
};

static std::ostream& operator<<(std::ostream& os, const YYState& st)
{
    return os << "{ret=" << st.ret << ", text=\"" << st.text << "\", long=" << st.lval
              << ", double=" << st.dval << ", err=" << st.err << "}";
}


class YYTest : public TestAbstract, public ::testing::Test
{
protected:
    // the scr4 YYKEYS table (sorted) pointing to the words of TEST_KEYWORDS
    std::vector<YYKEYS> yykeys;
    int old_case_sensitive;
    int old_comment2;

    void SetUp() override
    {
        for(const TokenKeyword& kw : TEST_KEYWORDS)
        {
            YYKEYS yk;
            yk.yk_word = (unsigned char*) kw.word.c_str();
            yk.yk_def = (short) kw.def;
            yykeys.push_back(yk);
        }
        std::sort(yykeys.begin(), yykeys.end(), [](const YYKEYS& a, const YYKEYS& b) {
            return strcmp((char*) a.yk_word, (char*) b.yk_word) < 0; });

        old_case_sensitive = YY_CASE_SENSITIVE;
        old_comment2 = YY_COMMENT2;
    }

    void TearDown() override
    {
        YY_CASE_SENSITIVE = old_case_sensitive;
        YY_COMMENT2 = old_comment2;
    }

    static YYState state(YYFILE* yy, int ret)
    {
        std::string text = yy->yy_text ? std::string((char*) yy->yy_text) : std::string();
        return { ret, text, yy->yy_long, yy->yy_double, std::string(YY_error(yy)) };
    }

    static YYState state(Tokenizer& tok, int ret)
    {
        // YY gives a C string: compare up to the first '\0'
        return { ret, std::string(tok.text().c_str()), tok.long_value(), tok.double_value(), tok.error() };
    }

    std::string write_file(const std::string& filename, const std::string& content)
    {
        std::string filepath = str_output_test_dir + filename;
        FILE* fd = fopen(filepath.c_str(), "wb");
        fwrite(content.data(), 1, content.size(), fd);
        fclose(fd);
        return filepath;
    }

    // Opens the same input with YY and Tokenizer
    void open_both(const std::string& input, int type, bool with_keys, bool case_sensitive,
                   bool comment2, YYFILE*& yy, std::unique_ptr<Tokenizer>& tok)
    {
        YY_CASE_SENSITIVE = case_sensitive ? 1 : 0;
        YY_COMMENT2 = comment2 ? 1 : 0;
        yy = YY_open((char*) input.c_str(), with_keys ? yykeys.data() : NULL,
                     with_keys ? (int) yykeys.size() : 0, type);
        tok = std::make_unique<Tokenizer>(input, type, with_keys ? TEST_KEYWORDS : std::vector<TokenKeyword>());
        tok->set_case_sensitive(case_sensitive);
        tok->set_double_slash_comments(comment2);
        ASSERT_NE(yy, nullptr);
        ASSERT_TRUE(tok->is_open());
    }

    // Compares all the tokens returned by YY_lex() and Tokenizer::lex()
    void compare_lex(const std::string& input, int type, bool with_keys, bool case_sensitive, bool comment2)
    {
        YYFILE* yy;
        std::unique_ptr<Tokenizer> tok;
        open_both(input, type, with_keys, case_sensitive, comment2, yy, tok);

        for(int i = 0; i < 100000; i++)
        {
            YYState expected = state(yy, YY_lex(yy));
            YYState result = state(*tok, tok->lex());
            ASSERT_EQ(result, expected) << "token " << i << " of input:\n" << input.substr(0, 200);
            if(expected.ret == YY_EOF) break;
        }
        YY_close(yy);
    }

    // Applies the same random sequence of operations on YY and Tokenizer
    void compare_random_ops(const std::string& input, int type, unsigned int seed)
    {
        YYFILE* yy;
        std::unique_ptr<Tokenizer> tok;
        open_both(input, type, true, (seed % 2) == 0, true, yy, tok);

        std::mt19937 gen(seed);
        std::uniform_int_distribution<int> dist(0, 9);
        int last_ch = 'a';
        int nb_eof = 0;
        for(int i = 0; i < 2000 && nb_eof < 5; i++)
        {
            int op = dist(gen);
            YYState expected, result;
            switch(op)
            {
                case 0: case 1: case 2:
                    expected = state(yy, YY_lex(yy));
                    result = state(*tok, tok->lex());
                    break;
                case 3:
                    expected = state(yy, YY_read(yy));
                    result = state(*tok, tok->read());
                    break;
                case 4:
                    YY_unread(yy);
                    tok->unread();
                    expected = state(yy, 0);
                    result = state(*tok, 0);
                    break;
                case 5:
                    last_ch = YY_getc(yy);
                    expected = state(yy, last_ch);
                    result = state(*tok, tok->get_char());
                    break;
                case 6:
                    YY_ungetc(last_ch, yy);
                    tok->unget_char(last_ch);
                    expected = state(yy, 0);
                    result = state(*tok, 0);
                    break;
                case 7:
                    YY_skip_spaces(yy);
                    tok->skip_spaces();
                    expected = state(yy, 0);
                    result = state(*tok, 0);
                    break;
                case 8:
                    // NOTE: '\n' and not a char absent from a big file: if more than 
                    //       YY_MAX_STRING_LG chars are read, YY leaves yy_text without '\0' 
                    expected = state(yy, YY_read_to_char(yy, '\n'));
                    result = state(*tok, tok->read_to_char('\n'));
                    break;
                case 9:
                    YY_record(yy, (unsigned char*) "x1 <= ");
                    tok->record("x1 <= ");
                    expected = state(yy, 0);
                    result = state(*tok, 0);
                    break;
            }
            ASSERT_EQ(result, expected) << "operation " << i << " (" << op << "), seed " << seed
                                        << ", input:\n" << input.substr(0, 200);
            if(expected.ret == YY_EOF) nb_eof++;
        }
        YY_close(yy);
    }

    // Compares YY and Tokenizer on a text, read from memory and from a file
    void compare_all(const std::string& input, int index)
    {
        std::string filepath = write_file("yy_compare_" + std::to_string(index) + ".txt", input);
        for(int type : { TOKEN_MEM, TOKEN_FILE })
        {
            const std::string& in = (type == TOKEN_MEM) ? input : filepath;
            for(bool with_keys : { false, true })
                for(bool case_sensitive : { false, true })
                    for(bool comment2 : { false, true })
                    {
                        compare_lex(in, type, with_keys, case_sensitive, comment2);
                        if(HasFatalFailure()) return;
                    }
            for(unsigned int seed = 0; seed < 20; seed++)
            {
                compare_random_ops(in, type, seed);
                if(HasFatalFailure()) return;
            }
        }
    }
};


// Texts read by YY and Tokenizer
static const std::vector<std::string> TEST_TEXTS = {
    "",
    "   \n\t \n",
    "abc DEF Abc _x x_1 a1b2 123 4.5 .5 1e5 1E-3 1e+2 1e 1.2.3 3.e2 007 0.0 1.5e3e4",
    "123456789 1234567890 12345678901234567890 1e999 1e-999",
    "\"str\\n\\\"q\\\"\\t\\\\ ^A ^z ^[ ^1 end\" 'x' '\\n' '^[' 'ab' '' 'x",
    "\"\\x41\\x4a\\d065\\101\\q\\a\\b\\f\\r\\v\\^\\'\" \"\\x4\" \"abc\\",
    "\"unterminated string\n on 2 lines",
    "// comment\nx /* block\n comment */ y /* unterminated",
    "x/y/ a//b\nc /*/ d */ e / * f",
    "a\tb\t\tc\n  d\t\te\r\nline2\r\n\032end",
    "< <= < = <> > >= >> = == { } {{ }} - -5 + +3 ; , . .x ( ) [ ] ! ? @ % & * ~ |",
    "LEFT left Left CENTER center RIGHT SAMPLE sample na NA Na",
    "\x82t\x82 \x87\x85 \x8A\x94 \xB0\xB1 \xFF \x01\x02 \x7F",
    "$UNDEF $ x $1 $$A #define A 12\n$A #define B\n$B b #define C  text with  spaces  \n$C!",
    "#define A 1\n#ifdef A\nyes\n#else\nno\n#endif\n#ifndef A\nno2\n#else\nyes2\n#endif end",
    "#ifdef B\nb1\n#ifdef C\nc\n#else\nc2\n#endif\nb2\n#else\nnb\n#ifndef D\nd\n#endif\n#endif end",
    "#define LONGNAME_ABCDEFGHIJ 5\n$LONGNAME_ABCDEFGHIJ $LONGNAME_ABCDEF #ifdef LONGNAME_ABCDEFGHIJ\nyes\n#endif",
    "#endif x #else y #foo z # w #1 #debug message\nafter",
    "#define\n x #ifdef\n y",
    "#ifdef UNDEFINED\n \"#\" not ended",
    "SAMPLE 1990Y1 2015Y1\nA 1 2 -3 na / . 4.5 -6.7e2 x\nB \"text\" 'c' {LEFT CENTER RIGHT}",
};

TEST_F(YYTest, CompareWithScr4Texts)
{
    for(size_t i = 0; i < TEST_TEXTS.size(); i++)
    {
        compare_all(TEST_TEXTS[i], (int) i);
        if(HasFatalFailure()) return;
    }
}

TEST_F(YYTest, CompareWithScr4Files)
{
    // ASCII files and reports of the test data directory
    std::vector<std::string> filepaths;
    for(const std::string& dir : { str_input_test_dir, str_report_test_dir })
        for(const auto& entry : std::filesystem::directory_iterator(dir))
        {
            std::string ext = entry.path().extension().string();
            if(ext.size() == 3 && ext[1] == 'a' && ext != ".a2m")
                filepaths.push_back(entry.path().string());
            else if(ext == ".rep")
                filepaths.push_back(entry.path().string());
        }
    ASSERT_GT(filepaths.size(), 10);

    for(const std::string& filepath : filepaths)
    {
        compare_lex(filepath, TOKEN_FILE, true, true, true);
        if(HasFatalFailure()) return;
        compare_lex(filepath, TOKEN_FILE, true, false, true);
        if(HasFatalFailure()) return;
        compare_random_ops(filepath, TOKEN_FILE, 1);
        if(HasFatalFailure()) return;
    }
}

TEST_F(YYTest, ReadFunctions)
{
    // expected values: results of the scr4 YYFILE versions of the K_read_*() functions
    // (removed when the last caller was migrated to Tokenizer)
    std::string input = "1.5 -2 na / . 12 -x abc +7 \"str\" 3 LEFT RIGHT CENTER other "
                        "2000Y1 2010Y1 2000Q1 2001Q4 2010Y1 2000Y1 1999 Y1";

    Tokenizer tok(input, TOKEN_MEM, TEST_KEYWORDS);
    tok.set_case_sensitive(true);

    EXPECT_DOUBLE_EQ(tok.read_real(), 1.5);
    EXPECT_DOUBLE_EQ(tok.read_real(), -2.0);
    EXPECT_EQ(tok.read_real(), IODE_NAN);                  // na
    EXPECT_EQ(tok.read_real(), IODE_NAN);                  // / (not unread)
    EXPECT_EQ(tok.read_real(), IODE_NAN);                  // . (not unread)
    EXPECT_EQ(tok.read_long(), 12);
    EXPECT_EQ(tok.read_long(), 0);                         // -x -> 0 (x unread)
    EXPECT_EQ(tok.read_real(), IODE_NAN);                  // x -> NaN, unread
    EXPECT_EQ(tok.lex(), TOKEN_WORD);
    EXPECT_EQ(tok.text(), "x");
    EXPECT_EQ(tok.read_long(), 0);                         // abc -> 0, unread
    EXPECT_EQ(tok.lex(), TOKEN_WORD);
    EXPECT_EQ(tok.text(), "abc");
    EXPECT_EQ(tok.read_long(), 7);                         // +7

    EXPECT_EQ(tok.read_str(), "str");
    EXPECT_EQ(tok.type(), TOKEN_STRING);
    // not a string: "" (the token is not unread)
    EXPECT_EQ(tok.read_str(), "");
    EXPECT_NE(tok.type(), TOKEN_STRING);

    EXPECT_EQ(tok.read_align(), 0);                        // LEFT
    EXPECT_EQ(tok.read_align(), 2);                        // RIGHT
    EXPECT_EQ(tok.read_align(), 1);                        // CENTER
    EXPECT_EQ(tok.read_align(), 0);                        // other -> 0, unread
    EXPECT_EQ(tok.lex(), TOKEN_WORD);
    EXPECT_EQ(tok.text(), "other");

    std::shared_ptr<Sample> smpl = tok.read_smpl();
    ASSERT_NE(smpl, nullptr);
    EXPECT_EQ(smpl->to_string(), "2000Y1:2010Y1");

    smpl = tok.read_smpl();
    ASSERT_NE(smpl, nullptr);
    EXPECT_EQ(smpl->to_string(), "2000Q1:2001Q4");

    // second period before the first one
    EXPECT_EQ(tok.read_smpl(), nullptr);
    // the periodicity must follow the year
    EXPECT_EQ(tok.read_smpl(), nullptr);
}

TEST_F(YYTest, Tokens)
{
    Tokenizer tok("abc 12 4.5 \"s\\tr\" 'c' + _x1 // comment\n/* comment */ 1234567890 .5 . 1e3",
                    TOKEN_MEM);
    EXPECT_EQ(tok.lex(), TOKEN_WORD);
    EXPECT_EQ(tok.text(), "ABC");       // not case sensitive -> uppercase
    EXPECT_EQ(tok.lex(), TOKEN_LONG);
    EXPECT_EQ(tok.long_value(), 12);
    EXPECT_EQ(tok.text(), "12");
    EXPECT_EQ(tok.lex(), TOKEN_DOUBLE);
    EXPECT_DOUBLE_EQ(tok.double_value(), 4.5);
    EXPECT_EQ(tok.lex(), TOKEN_STRING);
    EXPECT_EQ(tok.text(), "s\tr");
    EXPECT_EQ(tok.lex(), TOKEN_LETTER);
    EXPECT_EQ(tok.text(), "c");
    EXPECT_EQ(tok.lex(), TOKEN_SPECIAL);
    EXPECT_EQ(tok.text(), "+");
    EXPECT_EQ(tok.lex(), TOKEN_WORD);
    EXPECT_EQ(tok.text(), "_X1");
    // comments are skipped by lex(), not by read()
    EXPECT_EQ(tok.read(), TOKEN_COMMENT);
    EXPECT_EQ(tok.lex(), TOKEN_DOUBLE);    // 10 digits or more -> double
    EXPECT_DOUBLE_EQ(tok.double_value(), 1234567890.0);
    EXPECT_EQ(tok.lex(), TOKEN_DOUBLE);
    EXPECT_DOUBLE_EQ(tok.double_value(), 0.5);
    EXPECT_EQ(tok.lex(), TOKEN_SPECIAL);
    EXPECT_EQ(tok.text(), ".");
    EXPECT_EQ(tok.lex(), TOKEN_DOUBLE);
    EXPECT_DOUBLE_EQ(tok.double_value(), 1000.0);
    EXPECT_EQ(tok.lex(), TOKEN_EOF);
    EXPECT_EQ(tok.lex(), TOKEN_EOF);

    // unread
    Tokenizer tok2("a b", TOKEN_MEM);
    EXPECT_EQ(tok2.lex(), TOKEN_WORD);
    tok2.unread();
    EXPECT_EQ(tok2.lex(), TOKEN_WORD);
    EXPECT_EQ(tok2.text(), "A");
    EXPECT_EQ(tok2.lex(), TOKEN_WORD);
    EXPECT_EQ(tok2.text(), "B");

    // case sensitive + // not a comment
    Tokenizer tok3("abc //x", TOKEN_MEM);
    tok3.set_case_sensitive(true);
    tok3.set_double_slash_comments(false);
    EXPECT_EQ(tok3.lex(), TOKEN_WORD);
    EXPECT_EQ(tok3.text(), "abc");
    EXPECT_EQ(tok3.lex(), TOKEN_SPECIAL);
    EXPECT_EQ(tok3.lex(), TOKEN_SPECIAL);
    EXPECT_EQ(tok3.lex(), TOKEN_WORD);

    // CP850 accented letters are letters and are converted to unaccented capitals
    Tokenizer tok4("\x82t\x82", TOKEN_MEM);
    EXPECT_EQ(tok4.lex(), TOKEN_WORD);
    EXPECT_EQ(tok4.text(), "ETE");
}

TEST_F(YYTest, Keywords)
{
    Tokenizer tok("sample < <= < = <> > >= = { other", TOKEN_MEM, TEST_KEYWORDS);
    EXPECT_EQ(tok.lex(), 1001);
    EXPECT_EQ(tok.lex(), 1020);
    EXPECT_EQ(tok.lex(), 1021);
    EXPECT_EQ(tok.lex(), 1021);     // spaces are skipped between the 2 chars of an operator
    EXPECT_EQ(tok.lex(), 1022);
    EXPECT_EQ(tok.lex(), 1023);
    EXPECT_EQ(tok.lex(), 1024);
    EXPECT_EQ(tok.lex(), 1025);
    EXPECT_EQ(tok.lex(), 1010);
    EXPECT_EQ(tok.lex(), TOKEN_WORD);
    EXPECT_EQ(tok.text(), "OTHER");

    // the keywords do not need to be sorted
    std::vector<TokenKeyword> unsorted = { { "ZZZ", 1 }, { "AAA", 2 }, { "MMM", 3 } };
    Tokenizer tok2("aaa mmm zzz", TOKEN_MEM, unsorted);
    EXPECT_EQ(tok2.lex(), 2);
    EXPECT_EQ(tok2.lex(), 3);
    EXPECT_EQ(tok2.lex(), 1);
}

TEST_F(YYTest, Characters)
{
    Tokenizer tok("a\tb\r\nc;d", TOKEN_MEM);
    EXPECT_EQ(tok.get_char(), 'a');
    // tab -> spaces up to column 8
    for(int i = 1; i < 8; i++)
        EXPECT_EQ(tok.get_char(), ' ');
    EXPECT_EQ(tok.get_char(), 'b');
    EXPECT_EQ(tok.get_char(), '\n');    // '\r' skipped
    tok.unget_char('x');
    tok.record("yz");
    EXPECT_EQ(tok.get_char(), 'y');
    EXPECT_EQ(tok.get_char(), 'z');
    EXPECT_EQ(tok.get_char(), 'x');
    EXPECT_EQ(tok.read_to_char(';'), ';');
    EXPECT_EQ(tok.text(), "c");
    tok.skip_spaces();
    EXPECT_EQ(tok.get_char(), 'd');
    EXPECT_EQ(tok.get_char(), TOKEN_EOF);
    EXPECT_EQ(tok.get_char(), TOKEN_EOF);
}

TEST_F(YYTest, Errors)
{
    std::string filepath = write_file("yy_errors.txt", "abc\n\tdef");
    Tokenizer tok(filepath, TOKEN_FILE);
    ASSERT_TRUE(tok.is_open());
    tok.lex();
    EXPECT_EQ(tok.error(), filepath + "[1;1]");
    tok.lex();
    EXPECT_EQ(tok.error(), filepath + "[2;9]");
    EXPECT_EQ(tok.line(), 2);
    EXPECT_EQ(tok.col(), 9);

    Tokenizer tok2("abc def", TOKEN_MEM);
    tok2.lex();
    tok2.lex();
    EXPECT_EQ(tok2.error(), "(string)[7]");

    // file not found
    Tokenizer tok3(str_output_test_dir + "yy_does_not_exist.txt", TOKEN_FILE);
    EXPECT_FALSE(tok3.is_open());
    EXPECT_EQ(tok3.lex(), TOKEN_EOF);

    // invalid input type
    EXPECT_THROW(Tokenizer("abc", 99), std::invalid_argument);
}

TEST_F(YYTest, Directives)
{
    // $NAME
    Tokenizer tok("#define A 12 3\n$A $B #ifdef A\nyes\n#else\nno\n#endif\n#ifndef A\nno\n#endif end",
                    TOKEN_MEM);
    EXPECT_EQ(tok.lex(), TOKEN_LONG);
    EXPECT_EQ(tok.long_value(), 12);
    EXPECT_EQ(tok.lex(), TOKEN_LONG);
    EXPECT_EQ(tok.long_value(), 3);
    // undefined $B -> '$' then B
    EXPECT_EQ(tok.lex(), TOKEN_SPECIAL);
    EXPECT_EQ(tok.text(), "$");
    EXPECT_EQ(tok.lex(), TOKEN_WORD);
    EXPECT_EQ(tok.text(), "B");
    EXPECT_EQ(tok.lex(), TOKEN_WORD);
    EXPECT_EQ(tok.text(), "YES");
    EXPECT_EQ(tok.lex(), TOKEN_WORD);
    EXPECT_EQ(tok.text(), "END");
    EXPECT_EQ(tok.lex(), TOKEN_EOF);

    Tokenizer tok2("#endif #foo", TOKEN_MEM);
    EXPECT_EQ(tok2.lex(), TOKEN_UNKNOWN);
    EXPECT_EQ(tok2.lex(), TOKEN_ERROR);

    // #include: relative to the including file. The defines are shared.
    write_file("yy_include_2.txt", "#define INC 5\ninc1 \"#\" inc2");
    std::string filepath = write_file("yy_include_1.txt",
        "before #include \"yy_include_2.txt\" rest of the line skipped\nafter $INC #include \"yy_missing.txt\"\nend");
    Tokenizer tok3(filepath, TOKEN_FILE);
    EXPECT_EQ(tok3.lex(), TOKEN_WORD);
    EXPECT_EQ(tok3.text(), "BEFORE");
    EXPECT_EQ(tok3.lex(), TOKEN_WORD);
    EXPECT_EQ(tok3.text(), "INC1");
    EXPECT_EQ(tok3.line(), 2);
    EXPECT_NE(tok3.error().find("yy_include_2.txt[2;1]"), std::string::npos);
    EXPECT_EQ(tok3.lex(), TOKEN_STRING);
    EXPECT_EQ(tok3.lex(), TOKEN_WORD);
    EXPECT_EQ(tok3.text(), "INC2");
    EXPECT_EQ(tok3.lex(), TOKEN_WORD);
    EXPECT_EQ(tok3.text(), "AFTER");
    EXPECT_EQ(tok3.error(), filepath + "[2;1]");
    EXPECT_EQ(tok3.lex(), TOKEN_LONG);
    EXPECT_EQ(tok3.long_value(), 5);
    EXPECT_EQ(tok3.lex(), TOKEN_ERROR);    // missing include file
    EXPECT_EQ(tok3.lex(), TOKEN_WORD);
    EXPECT_EQ(tok3.text(), "END");
    EXPECT_EQ(tok3.lex(), TOKEN_EOF);

    // same result as YY for the files
    compare_lex(filepath, TOKEN_FILE, true, false, true);
}

TEST_F(YYTest, File)
{
    // the input is a string: no file
    Tokenizer tok_mem("abc def", TOKEN_MEM);
    EXPECT_EQ(tok_mem.file(), nullptr);
    EXPECT_EQ(tok_mem.lex(), TOKEN_WORD);

    // file() shares the ownership of the file with the caller
    std::string filepath = write_file("yy_file.txt", "first line\nsecond line\n");
    std::shared_ptr<std::FILE> fd;
    {
        Tokenizer tok(filepath, TOKEN_FILE);
        ASSERT_TRUE(tok.is_open());
        EXPECT_EQ(tok.lex(), TOKEN_WORD);
        EXPECT_EQ(tok.string_value(), "FIRST");

        fd = tok.file();
        ASSERT_NE(fd, nullptr);
        EXPECT_EQ(fd, tok.file());
        EXPECT_EQ(fd.use_count(), 2);       // tok and fd

        // the char that ended the last token (here the space after FIRST) was read by the tokenizer
        char buf[80];
        ASSERT_NE(fgets(buf, sizeof(buf), fd.get()), nullptr);
        EXPECT_EQ(std::string(buf), "line\n");

        // the tokenizer goes on reading from the current position of the file
        EXPECT_EQ(tok.lex(), TOKEN_WORD);
        EXPECT_EQ(tok.string_value(), "SECOND");
    }

    // the tokenizer is destroyed but the file is still open
    EXPECT_EQ(fd.use_count(), 1);
    char buf[80];
    ASSERT_NE(fgets(buf, sizeof(buf), fd.get()), nullptr);
    EXPECT_EQ(std::string(buf), "line\n");

    // the file is closed when the last copy is reset (or destroyed): it can be removed
    fd.reset();
    EXPECT_TRUE(std::filesystem::remove(filepath));
}
