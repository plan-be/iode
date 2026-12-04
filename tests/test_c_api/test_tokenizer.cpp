#include "pch.h"


// Keywords used by the tests: words and operators of 1 and 2 chars
static const std::vector<TokenKeyword> TEST_KEYWORDS = {
    { "SAMPLE", 1001 }, { "LEFT", TABLE_CELL_LEFT }, { "CENTER", TABLE_CELL_CENTER },
    { "RIGHT", TABLE_CELL_RIGHT }, { "{", 1010 }, { "}", 1011 }, { "<", 1020 }, { "<=", 1021 },
    { "<>", 1022 }, { ">", 1023 }, { ">=", 1024 }, { "=", 1025 }
};


class TokenizerTest : public TestAbstract, public ::testing::Test
{
protected:
    std::string write_file(const std::string& filename, const std::string& content)
    {
        std::string filepath = str_output_test_dir + filename;
        FILE* fd = fopen(filepath.c_str(), "wb");
        fwrite(content.data(), 1, content.size(), fd);
        fclose(fd);
        return filepath;
    }
};

TEST_F(TokenizerTest, ReadFunctions)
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

TEST_F(TokenizerTest, Tokens)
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

TEST_F(TokenizerTest, Keywords)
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

TEST_F(TokenizerTest, Characters)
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

TEST_F(TokenizerTest, Errors)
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

TEST_F(TokenizerTest, Directives)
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
}

TEST_F(TokenizerTest, File)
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
