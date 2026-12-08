#pragma once
#include "api/pch.h"
#include "api/time/period.h"
#include "api/time/sample.h"

#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>


// Limits and delimiters of Tokenizer (same values as the scr4 macros YY_MAX_STRING_LG... of s_yy.h)
#define TOKEN_MAX_STRING_LG     40000       // max length of a string or a text (longer: truncated)
#define TOKEN_MAX_RECORD        40000       // max number of recorded chars (record())
#define TOKEN_STRING_DELIMITER  '"'
#define TOKEN_CHAR_DELIMITER    '\''
#define TOKEN_MAX_DEF_LG        15          // max length of a #define name (longer: truncated)

// token types returned by Tokenizer::lex() and Tokenizer::read()
// plain C enum: the values convert implicitly to int (lex() and read() return an int, which
// can also be the def value of a keyword).
// NOTE: the values are the same as the ones of the scr4 macros YY_EOF, YY_LONG... (s_yy.h)
enum EnumTokenType
{
    TOKEN_EOF          = -1,
    TOKEN_LONG         = -2,
    TOKEN_DOUBLE       = -3,
    TOKEN_STRING       = -4,
    TOKEN_SPECIAL      = -5,
    TOKEN_COMMENT      = -100,
    TOKEN_LETTER       = -110,
    TOKEN_WORD         = -8,
    TOKEN_UNKNOWN      = -9,
    TOKEN_MEMORY_FULL  = -10,
    TOKEN_ERROR        = -11
};

// input types of a Tokenizer (same values as the scr4 macros YY_FILE, YY_MEM and YY_STDIN)
enum EnumInputType
{
    TOKEN_FILE         = 0,
    TOKEN_MEM          = 1,
    TOKEN_STDIN        = 2
};


/**
 *  Keyword recognized by Tokenizer::lex(): when the word (or the special characters) word is
 *  read, lex() returns def instead of TOKEN_WORD (or TOKEN_SPECIAL).
 *
 *  C++ equivalent of the scr4 struct YYKEYS.
 */
struct TokenKeyword
{
    std::string word;
    int         def;
};


// Deleter of a std::FILE smart pointer: closes the file.
//   std::unique_ptr<std::FILE, FileCloser> fd(fp);
//   std::shared_ptr<std::FILE> fd(fp, FileCloser());
struct FileCloser
{
    void operator()(std::FILE* fd) const { if(fd) std::fclose(fd); }
};


/**
 *  C++ replacement of the scr4 YY lexer (YYFILE + YY_open(), YY_lex(), YY_read(), YY_unread(),
 *  YY_getc(), YY_error()...).
 *
 *  Reads tokens from a file (TOKEN_FILE), from a string in memory (TOKEN_MEM) or from the standard
 *  input (TOKEN_STDIN). The behaviour is the same as the scr4 YY functions:
 *
 *    - tokens: TOKEN_EOF, TOKEN_LONG (unsigned integer of max 9 digits), TOKEN_DOUBLE, TOKEN_STRING ("..."
 *      with C escapes and ^X control chars), TOKEN_LETTER ('x'), TOKEN_WORD (letter or '_' followed by
 *      letters, digits or '_', CP850 accented letters included), TOKEN_SPECIAL (any other char),
 *      TOKEN_COMMENT (/ * ... * / and // ... end of line), TOKEN_ERROR and TOKEN_UNKNOWN (directives)
 *    - lex() skips the comments, converts the words to uppercase (CP850 aware, unless the
 *      tokenizer is case sensitive) and returns the def value of the keywords
 *    - tabs are expanded to the next multiple of 8 columns, '\r' and '\032' are ignored
 *    - directives: #include "file", #define NAME text, #ifdef, #ifndef, #else, #endif, #debug
 *      and the expansion of $NAME (if NAME is not defined, $NAME gives the special '$' followed
 *      by the word NAME)
 *    - strings and texts longer than TOKEN_MAX_STRING_LG chars are truncated
 *
 *  Differences with the scr4 YY functions:
 *    - the input string of a TOKEN_MEM tokenizer is copied (YY kept a pointer to it)
 *    - the case sensitivity and the // comments are set per tokenizer
 *      (YY: global variables YY_CASE_SENSITIVE and YY_COMMENT2)
 *    - the keywords do not have to be sorted by the caller
 *    - #include in a TOKEN_MEM or TOKEN_STDIN text opens the file relative to the current directory
 *      (YY crashed); an absolute include path is used as is
 *    - error() has no length limit (YY: static buffer of 80 chars)
 *    - numbers are converted with std::from_chars, which does not depend on the locale
 */
class Tokenizer
{
    // One input source. #include pushes a new source on the stack.
    struct Source
    {
        int         input_type = TOKEN_FILE;    // TOKEN_FILE, TOKEN_MEM or TOKEN_STDIN
        std::string name;                    // filename (TOKEN_FILE)
        std::shared_ptr<std::FILE> fd;       // created with the deleter FileCloser
        std::string mem;                     // text (TOKEN_MEM)
        size_t      cpos = 0;                // current position in mem
        int         c_line = 1;              // current line
        int         c_col = 0;               // current column
        int         line = 1;                // line of the last token read
        int         col = 0;                 // column of the last token read
        int         blks = 0;                // remaining blanks of a tab
        std::string record;                  // recorded chars, read from the end (LIFO)
        int         rec_alloc = 0;           // emulates the size of the YY record buffer
        int         nb_if = 0;               // level of #ifdef / #ifndef
    };

public:
    // shared, read-only table of keywords sorted by word (see sort_keywords())
    using SortedKeywords = std::shared_ptr<const std::vector<TokenKeyword>>;

private:
    std::vector<Source>                 sources;
    SortedKeywords                      keywords;   // sorted by word, never null
    std::map<std::string, std::string>  defines;    // #define NAME text
    bool        opened = false;
    bool        case_sensitive = false;
    bool        double_slash_comments = true;
    bool        reread = false;
    bool        text_overflow_msg = false;
    int         m_type = 0;
    long        m_long = 0;
    double      m_double = 0.0;
    std::string m_text;

public:
    // copies and sorts the keywords
    Tokenizer(const std::string& input, int input_type = TOKEN_FILE,
                const std::vector<TokenKeyword>& keywords = {});

    // shares a table of keywords already sorted by sort_keywords(): no copy, no sort.
    // Use it when many tokenizers are created with the same keywords (e.g. one per LEC
    // expression, see LecParser::open_all()).
    Tokenizer(const std::string& input, int input_type, SortedKeywords sorted_keywords);

    // returns a copy of keywords sorted by word (stable sort), to pass to the constructor above
    static SortedKeywords sort_keywords(const std::vector<TokenKeyword>& keywords);

    // non copyable (owns the open files)
    Tokenizer(const Tokenizer&) = delete;
    Tokenizer& operator=(const Tokenizer&) = delete;
    Tokenizer(Tokenizer&&) = default;
    Tokenizer& operator=(Tokenizer&&) = default;

    // false if the file could not be opened (YY_open() returned NULL)
    bool is_open() const { return opened; }

    // YY_CASE_SENSITIVE: if false (default), lex() converts the words to uppercase
    void set_case_sensitive(bool value) { case_sensitive = value; }
    bool is_case_sensitive() const { return case_sensitive; }

    // YY_COMMENT2: if true (default), // starts a comment until the end of the line
    void set_double_slash_comments(bool value) { double_slash_comments = value; }
    bool has_double_slash_comments() const { return double_slash_comments; }

    // --- tokens ---
    int  lex();                                        // YY_lex()
    int  read();                                       // YY_read()
    void unread() { reread = true; }                   // YY_unread()

    // --- characters ---
    int  get_char();                                   // YY_getc()
    void unget_char(int ch);                           // YY_ungetc()
    int  record(std::string_view txt);                 // YY_record()
    void skip_spaces();                                // YY_skip_spaces()
    void skip_to_eol() { skip_to_char('\n'); }         // YY_skip_to_eol()
    void skip_to_char(int c);                          // YY_skip_to_char()
    int  read_to_char(int c);                          // YY_read_to_char()
    int  read_to_chars(std::string_view chars);        // YY_read_to_chars()

    // --- IODE values (formerly the functions K_read_*()) ---
    double                  read_real();    // double, long, "na", '/' or '.' (IODE_NAN)
    long                    read_long();    // long (possibly preceded by '-' or '+') or 0
    std::string             read_str();     // string or "" (check type() == TOKEN_STRING)
    std::shared_ptr<Period> read_per();     // period <long><char><long> or nullptr
    std::shared_ptr<Sample> read_smpl();    // 2 periods or nullptr (kerror() called)
    int                     read_align();   // LEFT (0), CENTER (1), RIGHT (2) or 0

    // --- last token read ---
    int                type() const { return m_type; }            // yy->yy_type
    const std::string& text() const { return m_text; }            // yy->yy_text
    long               long_value() const { return m_long; }      // yy->yy_long
    double             double_value() const { return m_double; }  // yy->yy_double

    // text of the last token read, up to its first '\0' (as the C string yy->yy_text)
    std::string string_value() const { return std::string(m_text.c_str()); }

    // name of the object just read: text of the last token read, up to its first '\0'
    // and truncated to max_lg chars (default: K_MAX_NAME)
    std::string object_name(size_t max_lg = K_MAX_NAME) const
    {
        return string_value().substr(0, max_lg);
    }

    // file being read (yy->yy_fd), nullptr if the input is a string (TOKEN_MEM) or stdin (TOKEN_STDIN).
    // The ownership of the file is shared with the caller, who can read it directly (e.g. with
    // fgets()): the file is closed when the tokenizer and every copy of the returned pointer are
    // destroyed (or reset). The tokenizer does not buffer the file, but the char that ended the
    // last token was already read (as with YY). Do not mix direct reads with the tokenizer
    // functions.
    std::shared_ptr<std::FILE> file() const { return current().fd; }

    // position of the last token read, as "file[line;col]", "(string)[pos]" or "(stdin)[line;col]"
    std::string error() const;                         // YY_error()
    int line() const { return current().line; }
    int col() const { return current().col; }

private:
    Source& current() { return sources.back(); }
    const Source& current() const { return sources.back(); }

    bool open_source(Source& src, const std::string& input, int input_type);
    int  raw_getc();
    void add_to_text(int ch);
    bool find_keyword(size_t& pos) const;
    int  find_string();
    int  find_oper();
    void read_comment();
    int  read_word();
    void read_letter();
    void read_string(int quote);
    int  read_escape();
    int  read_control();
    int  read_num(bool dbl);
    int  find_def();
    int  define();
    int  ifdef(bool flag);
    int  find_end_else();
    int  include();
};


/* tokenizer.cpp */

void write_def(FILE& fd, const std::vector<TokenKeyword>& keywords, int def);
