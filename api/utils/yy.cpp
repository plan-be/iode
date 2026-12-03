/**
 * @header4iode
 *
 * Helper functions for reading and writing IODE ascii files containing mostly IODE obect definitions.
 *
 * The class YYTokenizer is the C++ replacement of the SCR4 group of functions "YY"
 * (see http://www.xon.be/scr4/libs1/libs157.htm). The functions K_read_*() taking a YYFILE*
 * are kept until all their callers use YYTokenizer.
 */
#include "api/pch.h"
#include "api/k_super.h"
#include "api/objs/tables.h"
#include "api/utils/yy.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>


/* ======================================================================== *
 *                              YYTokenizer                                 *
 * ======================================================================== */

/**
 *  Converts a scr4 table of YYKEYS into a vector of YYKeyword.
 *
 *  @param [in] table   const YYKEYS*   table of keywords (may be NULL if size is 0)
 *  @param [in] size    int             number of keywords in table
 *  @return             vector of YYKeyword
 */
std::vector<YYKeyword> yykeys_to_keywords(const YYKEYS* table, int size)
{
    std::vector<YYKeyword> keywords;
    if(table == nullptr)
        return keywords;
    for(int i = 0; i < size; i++)
        keywords.push_back({ std::string((const char*) table[i].yk_word), (int) table[i].yk_def });
    return keywords;
}

// same set of white spaces as SCR_is_space()
static bool yy_is_space(int ch)
{
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}

static bool yy_is_digit(int ch)
{
    return ch >= '0' && ch <= '9';
}

// letter (CP850 accented letters included), digit or '_'
static bool yy_is_word_char(int ch)
{
    return ch != YY_EOF && (SCR_is_alpha(ch) || yy_is_digit(ch) || ch == '_');
}

/**
 *  Opens a file (YY_FILE), a string (YY_MEM) or the standard input (YY_STDIN) for reading.
 *  Equivalent of YY_open().
 *
 *  @param [in] input       const std::string&  filename (YY_FILE) or text to read (YY_MEM)
 *  @param [in] input_type  int                 YY_FILE, YY_MEM or YY_STDIN
 *  @param [in] keywords    vector<YYKeyword>   keywords recognized by lex()
 *
 *  @note If the file cannot be opened, is_open() returns false and every read returns YY_EOF.
 *  @throw std::invalid_argument if input_type is not YY_FILE, YY_MEM or YY_STDIN
 */
YYTokenizer::YYTokenizer(const std::string& input, int input_type,
                         const std::vector<YYKeyword>& keywords) : keywords(keywords)
{
    if(input_type != YY_FILE && input_type != YY_MEM && input_type != YY_STDIN)
        throw std::invalid_argument("YYTokenizer: illegal input type " + std::to_string(input_type));

    // lex() searches the keywords by binary search (YY: the caller had to sort the table)
    std::stable_sort(this->keywords.begin(), this->keywords.end(),
                     [](const YYKeyword& a, const YYKeyword& b) { return a.word < b.word; });

    sources.emplace_back();
    opened = open_source(sources.back(), input, input_type);
}

bool YYTokenizer::open_source(Source& src, const std::string& input, int input_type)
{
    src.input_type = input_type;
    switch(input_type)
    {
        case YY_FILE:
            src.name = input;
            src.fd.reset(std::fopen(input.c_str(), "r"));
            return src.fd != nullptr;
        case YY_MEM:
            // YY stopped at the first '\0'
            src.mem = std::string(input.c_str());
            return true;
        default:
            return true;
    }
}

/**
 *  Returns a string giving the position of the last token read. Equivalent of YY_error().
 *
 *  @return std::string     "filename[line;col]", "(string)[pos]" or "(stdin)[line;col]"
 */
std::string YYTokenizer::error() const
{
    const Source& src = current();
    switch(src.input_type)
    {
        case YY_FILE:
            return src.name + "[" + std::to_string(src.line) + ";" + std::to_string(src.col) + "]";
        case YY_MEM:
            return "(string)[" + std::to_string(src.cpos) + "]";
        default:
            return "(stdin)[" + std::to_string(src.line) + ";" + std::to_string(src.col) + "]";
    }
}

int YYTokenizer::raw_getc()
{
    Source& src = current();
    switch(src.input_type)
    {
        case YY_FILE:
            return src.fd ? std::fgetc(src.fd.get()) : EOF;
        case YY_MEM:
            if(src.cpos >= src.mem.size())
                return EOF;
            return (unsigned char) src.mem[src.cpos++];
        default:
            return std::fgetc(stdin);
    }
}

/**
 *  Reads the next character. Equivalent of YY_getc().
 *
 *  The recorded characters (see record()) are read first. Then:
 *    - a tab is replaced by spaces up to the next multiple of 8 columns,
 *    - '\r' and '\032' are skipped,
 *    - the current line and column are updated.
 *
 *  @return int     next character (0-255) or YY_EOF
 */
int YYTokenizer::get_char()
{
    Source& src = current();

    if(!src.record.empty())
    {
        int ch = (unsigned char) src.record.back();
        src.record.pop_back();
        return ch;
    }

    if(src.blks > 0)
    {
        src.blks--;
        src.c_col++;
        return ' ';
    }

    while(true)
    {
        int ch = raw_getc();
        if(ch >= ' ')
        {
            src.c_col++;
            return ch;
        }

        switch(ch)
        {
            case '\t':
                src.blks = 7 - src.c_col % 8;
                src.c_col++;
                return ' ';
            case '\n':
                src.blks = 0;
                src.c_line++;
                src.c_col = 0;
                return ch;
            case '\032':
            case '\r':
                continue;
            case EOF:
                return YY_EOF;
            default:
                src.c_col++;
                return ch;
        }
    }
}

/**
 *  Records characters which will be the next ones read (LIFO). Equivalent of YY_record().
 *
 *  As in YY, the text stops at the first '\0' and the size of the record buffer is limited
 *  to YY_MAX_RECORD chars: if the limit is reached, the text is not recorded.
 *
 *  @param [in] txt     std::string_view    characters to record
 *  @return             int                 0 on success, -1 if the buffer is full
 */
int YYTokenizer::record(std::string_view txt)
{
    size_t nul = txt.find('\0');
    if(nul != std::string_view::npos)
        txt = txt.substr(0, nul);

    Source& src = current();
    int lg = (int) txt.size();
    int rec_lg = (int) src.record.size();
    // emulates the reallocations of YY_record()
    int add = 100 * (1 + lg / 100);
    if(lg + rec_lg >= src.rec_alloc)
    {
        if(add + src.rec_alloc >= YY_MAX_RECORD)
        {
            std::fprintf(stderr, "\nYY_record() : Cannot record more text.\n");
            return -1;
        }
        src.rec_alloc += add;
    }

    // save the chars in reverse order
    src.record.append(txt.rbegin(), txt.rend());
    return 0;
}

/**
 *  Puts back a character: it will be the next one read. Equivalent of YY_ungetc().
 *  YY_EOF and '\0' are ignored.
 */
void YYTokenizer::unget_char(int ch)
{
    if(ch == YY_EOF)
        return;
    char c = (char) ch;
    record(std::string_view(&c, 1));
}

/**
 *  Skips the white spaces (' ', '\t', '\n', '\r', '\v', '\f'). Equivalent of YY_skip_spaces().
 */
void YYTokenizer::skip_spaces()
{
    int ch;
    do ch = get_char();
    while(yy_is_space(ch));
    if(ch != YY_EOF)
        unget_char(ch);
}

/**
 *  Skips the text up to and including the character c (or up to the end of the input).
 *  Equivalent of YY_skip_to_char().
 */
void YYTokenizer::skip_to_char(int c)
{
    while(true)
    {
        int ch = get_char();
        if(ch == YY_EOF || ch == c)
            return;
    }
}

/**
 *  Reads the text up to the character c (excluded) or the end of the input.
 *  The text read is available in text(). Equivalent of YY_read_to_char().
 *
 *  @return int     last character read (c or YY_EOF)
 */
int YYTokenizer::read_to_char(int c)
{
    char ch = (char) c;
    return read_to_chars(std::string_view(&ch, 1));
}

/**
 *  Reads the text up to one of the characters of chars (excluded) or the end of the input.
 *  The text read is available in text(). Equivalent of YY_read_to_chars().
 *
 *  @return int     last character read (one of chars or YY_EOF)
 */
int YYTokenizer::read_to_chars(std::string_view chars)
{
    // as in YY, chars stops at the first '\0'
    size_t nul = chars.find('\0');
    if(nul != std::string_view::npos)
        chars = chars.substr(0, nul);

    m_text.clear();
    text_overflow_msg = false;
    while(true)
    {
        int ch = get_char();
        if(ch == YY_EOF || chars.find((char) ch) != std::string_view::npos)
            return ch;
        add_to_text(ch);
    }
}

// Appends ch to m_text. The text is limited to YY_MAX_STRING_LG chars.
void YYTokenizer::add_to_text(int ch)
{
    if(m_text.size() >= YY_MAX_STRING_LG)
    {
        if(!text_overflow_msg)
            std::fprintf(stderr, "%s : string exceeds %d chars\n", error().c_str(), YY_MAX_STRING_LG);
        text_overflow_msg = true;
        return;
    }
    m_text.push_back((char) ch);
}

// Reads a comment up to "*/" ("/*" already read)
void YYTokenizer::read_comment()
{
    while(true)
    {
        int ch;
        do ch = get_char();
        while(ch != '*' && ch != YY_EOF);
        if(ch == YY_EOF)
        {
            m_type = YY_EOF;
            return;
        }
        ch = get_char();
        if(ch == '/')
            break;
        unget_char(ch);
    }
    m_type = YY_COMMENT;
}

// Reads a word (letters, digits and '_'). Returns its length.
int YYTokenizer::read_word()
{
    m_text.clear();
    text_overflow_msg = false;
    while(true)
    {
        int ch = get_char();
        if(!yy_is_word_char(ch))
        {
            if(ch != YY_EOF)
                unget_char(ch);
            return (int) m_text.size();
        }
        add_to_text(ch);
    }
}

// Reads a control char (^ already read): ^A-^Z, ^a-^z and ^[ (escape)
int YYTokenizer::read_control()
{
    int ch = get_char();
    if(ch == '[') return 033;
    if(ch >= 'A' && ch <= 'Z') return ch - 'A' + 1;
    if(ch >= 'a' && ch <= 'z') return ch - 'a' + 1;
    if(ch != YY_EOF)
        unget_char(ch);
    return '^';
}

// Reads an escape sequence (\ already read): \n, \t..., \xHH, \dDDD and \OOO (octal)
int YYTokenizer::read_escape()
{
    char buf[4] = { 0, 0, 0, 0 };
    int  res, mult;

    int ch = get_char();
    switch(ch)
    {
        case YY_EOF: return YY_EOF;
        case '\'':   return '\'';
        case '\"':   return '\"';
        case '\\':   return '\\';
        case 'a':    return '\a';
        case 'b':    return '\b';
        case 'f':    return '\f';
        case 'n':    return '\n';
        case 'r':    return '\r';
        case 't':    return '\t';
        case 'v':    return '\v';
        case '^':    return '^';
        case 'x':
        case 'X':
            for(int i = 0; i < 2; i++)
            {
                int c = get_char();
                if(c == YY_EOF) return YY_EOF;
                buf[i] = (char) c;
            }
            // same computation as U_hex_to_dec() (only 0-9 and A-F are correct)
            res = 0;
            mult = 1;
            for(int i = 1; i >= 0; i--)
            {
                if(buf[i] >= '0' && buf[i] <= '9') res += mult * (buf[i] - '0');
                else                               res += mult * (10 + buf[i] - 'A');
                mult *= 16;
            }
            return res;
        case 'd':
        case 'D':
            for(int i = 0; i < 3; i++)
            {
                int c = get_char();
                if(c == YY_EOF) return YY_EOF;
                buf[i] = (char) c;
            }
            return std::atoi(buf);
        case '0': case '1': case '2': case '3':
        case '4': case '5': case '6': case '7':
            buf[0] = (char) ch;
            for(int i = 1; i < 3; i++)
            {
                int c = get_char();
                if(c == YY_EOF) return YY_EOF;
                buf[i] = (char) c;
            }
            // same computation as U_octal_to_dec()
            res = 0;
            mult = 1;
            for(int i = 2; i >= 0; i--)
            {
                res += mult * (buf[i] - '0');
                mult *= 8;
            }
            return res;
        default:
            return ch;
    }
}

// Reads a letter between single quotes (first ' already read)
void YYTokenizer::read_letter()
{
    int ch = get_char();
    if(ch == '\\')     ch = read_escape();
    else if(ch == '^') ch = read_control();

    m_text.clear();
    // YY stored the char in a C string: '\0' gives an empty text
    if((char) ch != '\0')
        m_text.push_back((char) ch);

    do ch = get_char();
    while(ch != '\'' && ch != YY_EOF);
}

// Reads a string up to the char quote (first quote already read)
void YYTokenizer::read_string(int quote)
{
    m_text.clear();
    text_overflow_msg = false;
    while(true)
    {
        int ch = get_char();
        if(ch == '\\')
            ch = read_escape();
        else if(ch == '^')
            ch = read_control();
        else if(ch == quote || ch == YY_EOF)
            return;
        add_to_text(ch);
    }
}

// Reads an unsigned number. dbl is true if '.' has already been read (stored in m_text).
int YYTokenizer::read_num(bool dbl)
{
    bool ee = false;

    m_text = dbl ? "." : "";
    text_overflow_msg = false;
    while(true)
    {
        int ch = get_char();
        if(yy_is_digit(ch))
        {
            add_to_text(ch);
            continue;
        }
        if(ch == 'e' || ch == 'E')
        {
            if(ee)
            {
                unget_char(ch);
                break;
            }
            add_to_text('E');
            dbl = ee = true;
            ch = get_char();
            if(ch == '-' || ch == '+') add_to_text(ch);
            else                       unget_char(ch);
            continue;
        }
        if(ch == '.')
        {
            if(dbl)
            {
                unget_char(ch);
                break;
            }
            add_to_text('.');
            dbl = true;
            continue;
        }
        if(ch != YY_EOF)
            unget_char(ch);
        break;
    }

    if(!dbl && m_text.size() < 10)
    {
        m_long = std::strtol(m_text.c_str(), nullptr, 10);
        m_type = YY_LONG;
    }
    else
    {
        // like atof(): converts the longest valid prefix ("1E" -> 1.0), whatever the locale
        double value = 0.0;
        const char* first = m_text.data();
        const char* last = first + m_text.size();
        auto [ptr, ec] = std::from_chars(first, last, value, std::chars_format::general);
        if(ec == std::errc::result_out_of_range)
            value = (m_text.find("E-") != std::string::npos) ? 0.0 : HUGE_VAL;
        else if(ec != std::errc())
            value = 0.0;
        m_double = value;
        m_type = YY_DOUBLE;
    }
    return m_type;
}

// $NAME: if NAME is defined, records its definition and returns 0.
// Otherwise, records NAME (it will be read as the next token) and returns -1.
int YYTokenizer::find_def()
{
    if(read_word() == 0)
        return -1;

    auto it = defines.find(m_text);
    if(it != defines.end())
    {
        record(it->second);
        return 0;
    }
    record(m_text);
    return -1;
}

// #define NAME text (up to the end of the line)
int YYTokenizer::define()
{
    skip_spaces();
    if(read_word() == 0)
        return -1;
    std::string name = m_text.substr(0, YY_MAX_DEF_LG);
    m_text.clear();
    while(true)
    {
        int c = get_char();
        if(c == '\n' || c == YY_EOF)
            break;
        if(c == ' ' || c == '\t')
            continue;
        unget_char(c);
        read_to_char('\n');
        break;
    }
    // YY stored the definition as a C string
    defines[name] = std::string(m_text.c_str());
    return 0;
}

// #ifdef NAME (flag = true) or #ifndef NAME (flag = false)
int YYTokenizer::ifdef(bool flag)
{
    current().nb_if++;
    skip_spaces();
    if(read_word() == 0)
        return -1;
    std::string name = m_text.substr(0, YY_MAX_DEF_LG);
    bool found = defines.find(name) != defines.end();
    if(flag != found)
        if(find_end_else() != 0)
            return -1;
    return 0;
}

// Skips the text up to the #else or #endif of the current #ifdef level
int YYTokenizer::find_end_else()
{
    int& nb_if = current().nb_if;
    int nbif = nb_if - 1;

    while(true)
    {
        skip_to_char('#');
        if(read_word() == 0)
            return -1;
        if(m_text == "endif")
        {
            nb_if--;
            if(nbif == nb_if)
                return 0;
        }
        if(m_text == "else" && nb_if == nbif + 1)
            return 0;
        if(m_text == "ifdef" || m_text == "ifndef")
            nb_if++;
    }
}

// #include "filename" or #include 'filename': filename is relative to the current file
int YYTokenizer::include()
{
    skip_spaces();
    int ch = get_char();
    if(ch != YY_STRING_DELIMITER && ch != YY_CHAR_DELIMITER)
        return YY_ERROR;
    read_string(ch);
    std::string filename(m_text.c_str());
    if(m_text.empty())
        return YY_ERROR;
    skip_to_eol();

    std::filesystem::path path(filename);
    if(current().input_type == YY_FILE)
        path = std::filesystem::path(current().name).parent_path() / path;

    Source src;
    if(!open_source(src, path.string(), YY_FILE))
        return YY_ERROR;
    sources.push_back(std::move(src));
    return 0;
}

/**
 *  Reads the next token. Equivalent of YY_read().
 *
 *  The value of the token is available in text(), long_value() or double_value().
 *
 *  @return int     YY_EOF, YY_LONG, YY_DOUBLE, YY_STRING, YY_LETTER, YY_WORD, YY_SPECIAL,
 *                  YY_COMMENT, YY_UNKNOWN (#else or #endif without #ifdef) or
 *                  YY_ERROR (unknown or incorrect directive)
 */
int YYTokenizer::read()
{
    if(reread)
    {
        reread = false;
        return m_type;
    }

    while(true)
    {
        skip_spaces();
        int ch = get_char();
        current().line = current().c_line;
        current().col = current().c_col;

        // comments
        if(ch == '/')
        {
            int ch1 = get_char();
            if(ch1 == '*')
            {
                read_comment();
                return m_type;
            }
            if(ch1 == '/' && double_slash_comments)
            {
                skip_to_eol();
                m_type = YY_COMMENT;
                return m_type;
            }
            if(ch1 != YY_EOF)
                unget_char(ch1);
        }

        switch(ch)
        {
            case YY_STRING_DELIMITER:
                read_string(ch);
                m_type = YY_STRING;
                return m_type;

            case '\'':
                read_letter();
                m_type = YY_LETTER;
                return m_type;

            case '$':
                if(find_def() == 0)
                    continue;
                m_text = "$";
                m_type = YY_SPECIAL;
                return m_type;

            case '#':
                read_word();
                if(m_text == "include")
                {
                    if(include() != 0) return YY_ERROR;
                    continue;
                }
                if(m_text == "define")
                {
                    if(define() != 0) return YY_ERROR;
                    continue;
                }
                if(m_text == "ifdef")
                {
                    if(ifdef(true) != 0) return YY_ERROR;
                    continue;
                }
                if(m_text == "ifndef")
                {
                    if(ifdef(false) != 0) return YY_ERROR;
                    continue;
                }
                if(m_text == "endif")
                {
                    if(current().nb_if < 1) return YY_UNKNOWN;
                    current().nb_if--;
                    return YY_COMMENT;
                }
                if(m_text == "else")
                {
                    if(current().nb_if < 1) return YY_UNKNOWN;
                    if(find_end_else() != 0) return YY_UNKNOWN;
                    return YY_COMMENT;
                }
                if(m_text == "debug")
                {
                    std::fprintf(stderr, "%s : debug\n", error().c_str());
                    skip_to_eol();
                    return YY_COMMENT;
                }
                return YY_ERROR;

            case YY_EOF:
                // end of an included file: continue with the including file
                if(sources.size() > 1)
                {
                    sources.pop_back();
                    continue;
                }
                m_type = YY_EOF;
                return m_type;

            default:
                if(yy_is_digit(ch))
                {
                    unget_char(ch);
                    return read_num(false);
                }

                if(SCR_is_alpha(ch) || ch == '_')
                {
                    unget_char(ch);
                    read_word();
                    m_type = YY_WORD;
                    return m_type;
                }

                m_text.clear();
                if((char) ch != '\0')
                    m_text.push_back((char) ch);
                m_type = YY_SPECIAL;
                if(ch == '.')
                {
                    int next = get_char();
                    unget_char(next);
                    if(yy_is_digit(next))
                        read_num(true);
                }
                return m_type;
        }
    }
}

// Binary search of m_text in the keywords. Returns true if found (index in pos).
bool YYTokenizer::find_keyword(size_t& pos) const
{
    auto it = std::lower_bound(keywords.begin(), keywords.end(), m_text,
                               [](const YYKeyword& k, const std::string& txt) { return k.word < txt; });
    if(it == keywords.end() || it->word != m_text)
        return false;
    pos = (size_t) (it - keywords.begin());
    return true;
}

// Returns the def of the keyword m_text or -1
int YYTokenizer::find_string()
{
    size_t pos;
    return find_keyword(pos) ? keywords[pos].def : -1;
}

// Returns the def of the operator m_text (1 char) or of the operator of 2 chars starting
// with m_text, or -1. As in YY, the spaces between the 2 chars are skipped.
int YYTokenizer::find_oper()
{
    size_t pos;
    if(!find_keyword(pos))
        return -1;

    size_t nb_keys = keywords.size();
    char first = m_text.empty() ? '\0' : m_text[0];
    if(pos == nb_keys - 1 || keywords[pos + 1].word.c_str()[0] != first)
        return keywords[pos].def;

    skip_spaces();
    int ch = get_char();
    for(size_t i = 1; pos + i < nb_keys && keywords[pos + i].word.c_str()[0] == first; i++)
    {
        const std::string& word = keywords[pos + i].word;
        int second = (word.size() > 1) ? (unsigned char) word[1] : 0;
        if(ch == second)
            return keywords[pos + i].def;
    }
    unget_char(ch);
    return keywords[pos].def;
}

/**
 *  Reads the next token, skipping the comments. Equivalent of YY_lex().
 *
 *  If the tokenizer is not case sensitive, the words are converted to uppercase (CP850 accented
 *  letters are converted to unaccented capital letters).
 *  If the word or the special character(s) read is a keyword, returns the def value of the keyword.
 *
 *  @return int     def value of the keyword or type of the token (see read())
 */
int YYTokenizer::lex()
{
    while(true)
    {
        int type = read();
        switch(type)
        {
            case YY_COMMENT:
                continue;

            case YY_WORD:
            {
                if(!case_sensitive)
                    for(char& c : m_text)
                        c = (char) SCR_upper_char((unsigned char) c);
                if(keywords.empty())
                    return YY_WORD;
                int found = find_string();
                return (found < 0) ? YY_WORD : found;
            }

            case YY_SPECIAL:
            {
                if(keywords.empty())
                    return YY_SPECIAL;
                int found = find_oper();
                return (found < 0) ? YY_SPECIAL : found;
            }

            default:
                return type;
        }
    }
}


/* ======================================================================== *
 *                   K_read_*() functions using YYTokenizer                 *
 * ======================================================================== */

/**
 *  Reads a token and interprets it as a double if possible.
 *  If not, returns IODE_NAN and rewinds the stream.
 *
 *  The token can be a double, a long (possibly preceded by '-') or the string "na" (= IODE_NAN).
 *  The special characters '/' and '.' are also read as IODE_NAN.
 *
 *  @param [in, out]    yy  YYTokenizer&    open tokenizer
 *  @return                 double          value of the next token or IODE_NAN.
 */
double K_read_real(YYTokenizer& yy)
{
    int minus = 1;

    while(true)
    {
        switch(yy.lex())
        {
            case YY_DOUBLE:
                return minus * yy.double_value();
            case YY_LONG:
                return (double) (minus * yy.long_value());
            case TABLE_ASCII_BREAK:
            case YY_SPECIAL:
                if(yy.text().c_str()[0] == '-')
                {
                    minus = -1;
                    continue;
                }
                if(yy.text().c_str()[0] != '/' && yy.text().c_str()[0] != '.')
                    yy.unread();
                return IODE_NAN;
            case YY_WORD:
                if(yy.text() != "na")
                    yy.unread();
                return IODE_NAN;
            default:
                yy.unread();
                return IODE_NAN;
        }
    }
}

/**
 *  Reads a token and returns it as a long (possibly preceded by '-' or '+').
 *  If the token is not a long, returns 0 and rewinds the stream.
 *
 *  @param [in, out]    yy  YYTokenizer&    open tokenizer
 *  @return                 long            value of the next token or 0.
 */
long K_read_long(YYTokenizer& yy)
{
    long minus = 1;

    while(true)
    {
        switch(yy.lex())
        {
            case YY_LONG:
                return minus * yy.long_value();
            case YY_SPECIAL:
                if(yy.text().c_str()[0] == '-')
                {
                    minus = -1;
                    continue;
                }
                if(yy.text().c_str()[0] == '+')
                {
                    minus = 1;
                    continue;
                }
                yy.unread();
                return 0;
            default:
                yy.unread();
                return 0;
        }
    }
}

/**
 *  Reads a token. If it is a string, returns it.
 *
 *  @param [in, out]    yy  YYTokenizer&                open tokenizer
 *  @return                 std::optional<std::string>  the string or std::nullopt if the
 *                                                      token is not a string (not rewound)
 */
std::optional<std::string> K_read_str(YYTokenizer& yy)
{
    if(yy.lex() != YY_STRING)
        return std::nullopt;
    // the YY version returned a C string
    return std::string(yy.text().c_str());
}

/**
 *  Reads the next tokens and tries to interpret them as a Period (<long><char><long>).
 *
 *  @param [in, out]    yy  YYTokenizer&            open tokenizer
 *  @return                 std::optional<Period>   the period or std::nullopt
 *  @throw std::invalid_argument if the text read is not a valid period (e.g. 2000X1)
 */
std::optional<Period> K_read_per(YYTokenizer& yy)
{
    // read the year
    if(yy.lex() != YY_LONG)
        return std::nullopt;
    std::string buf = yy.text();

    // read the periodicity (Y, Q, M, W, D)
    buf += (char) yy.get_char();

    // read the period step
    if(yy.lex() != YY_LONG)
        return std::nullopt;
    buf += yy.text();

    return Period(buf);
}

/**
 *  Reads the next tokens and tries to interpret them as a Sample (2 periods).
 *  If it is not possible, displays an error message and returns nullptr.
 *
 *  @param [in, out]    yy  YYTokenizer&            open tokenizer
 *  @return                 shared_ptr<Sample>      the sample or nullptr
 */
std::shared_ptr<Sample> K_read_smpl(YYTokenizer& yy)
{
    std::optional<Period> one = K_read_per(yy);
    if(!one)
    {
        kerror(0, "%s incorrect period", yy.error().c_str());
        return nullptr;
    }

    std::optional<Period> two = K_read_per(yy);
    if(!two)
    {
        kerror(0, "%s incorrect period", yy.error().c_str());
        return nullptr;
    }

    if(two->difference(*one) < 0)
    {
        kerror(0, "%s second period is before the first one", yy.error().c_str());
        return nullptr;
    }

    return std::make_shared<Sample>(*one, *two);
}

/**
 *  Reads the next token: LEFT, RIGHT or CENTER (keywords TABLE_CELL_*).
 *  If the token is not one of them, returns 0 (LEFT) and rewinds the stream.
 *
 *  @param [in, out]    yy  YYTokenizer&    open tokenizer
 *  @return                 int             1 for CENTER, 2 for RIGHT, 0 otherwise
 */
int K_read_align(YYTokenizer& yy)
{
    switch(yy.lex())
    {
        case TABLE_CELL_LEFT:
            return 0;
        case TABLE_CELL_CENTER:
            return 1;
        case TABLE_CELL_RIGHT:
            return 2;
        default:
            yy.unread();
            return 0;
    }
}

/**
 *  Wraps a string (by inserting \n) to limit each line to lg characters.
 *  Splits after a space or one of ";,*+-/)".
 *  If the string already contains a \n, returns it unchanged.
 *
 *  @param [in] in  const std::string&  input string
 *  @param [in] lg  int                 max length of a line
 *  @return         std::string         wrapped string
 */
std::string K_wrap(const std::string& in, int lg)
{
    if(in.find('\n') != std::string::npos)
        return in;

    std::vector<std::string> lines = text_to_lines(in, ";,*+-/) ", lg); /* JMP 09-03-95 */
    return join(lines, "\n");
}


/* ======================================================================== *
 *             legacy functions using the scr4 YYFILE (to be removed)       *
 * ======================================================================== */

/**
 *  Reads a token on the YY stream and interprets the token as a double (double) if possible.
 *  If not, returns IODE_NAN and rewinds the YY stream.
 *
 *  The token can be a double, a long or the string "na". Other values are rejected.
 *
 *  @param [in, out]    yy  YYFILE*     YY stream
 *  @return                 double   value of the next token or IODE_NAN.
 *
 */
double K_read_real(YYFILE *yy)
{
    double    val;
    int     minus = 1;

ag:
    switch(YY_lex(yy))
    {
        case YY_DOUBLE :
            val = minus * yy->yy_double;
            break;
        case YY_LONG   :
            val = minus * yy->yy_long;
            break;
        case TABLE_ASCII_BREAK :
        case YY_SPECIAL:
            if(yy->yy_text[0] == '-')
            {
                minus = -1;
                goto ag;
            }
            //  YY_unread(yy); // Annulé version 6.21

            if(yy->yy_text[0] != '/' &&
                    yy->yy_text[0] != '.')  /* JMP 03-01-2013 */
                YY_unread(yy);             /* GB / = na  ??? */
            return IODE_NAN;

        case YY_WORD   :
            if(strcmp("na", (char*) yy->yy_text) != 0)
                YY_unread(yy);
            return IODE_NAN;
        default :
            YY_unread(yy);
            return IODE_NAN;
    }

    return val;
}

/**
 *  Reads the next token on the YY stream and returns a long. If the token is not a long, returns 0 and rewinds the stream.
 *
 *  @param [in, out]    yy  YYFILE*     YY stream
 *  @return                 long        value of the next token or 0.
 *
 */
long K_read_long(YYFILE* yy)
{
    long    val;
    int     minus = 1;

ag:
    switch(YY_lex(yy))
    {
        case YY_LONG   :
            val = minus * yy->yy_long;
            break;
        case YY_SPECIAL:
            if(yy->yy_text[0] == '-')
            {
                minus = -1;
                goto ag;
            }
            else if(yy->yy_text[0] == '+')
            {
                minus = 1;
                goto ag;
            }
            YY_unread(yy);
            return 0;

        default :
            YY_unread(yy);
            return 0;
    }

    return val;
}

/**
 *  Reads the next token on the YY stream. If it is a string, returns an allocated copy of the string. If not, returns NULL.
 *
 *  @param [in, out]    yy  YYFILE*     YY stream
 *  @return                 char*       allocated copy of the string or NULL if the read token is not a string.
 *
 */
char* K_read_str(YYFILE* yy)
{
    char    *ptr = NULL;

    if(YY_lex(yy) != YY_STRING)
        return NULL;

    ptr = (char*) SCR_stracpy(yy->yy_text);
    return ptr;
}

/**
 *  Reads the next tokens on the YY stream and tries to interpret them as a Period definition (<long><char><long>).
 *  If it is not possible, returns NULL.
 *
 *  @param [in, out]    yy  YYFILE*     YY stream
 *  @return                 Period*     NULL or pointer to an allocated Period
 *
 */

Period* K_read_per(YYFILE* yy)
{
    int type = -1;
    std::string buf;

    // read the year (4 digits)
    type = YY_lex(yy);
    if(type != YY_LONG)
        return nullptr;
    buf = std::string((char*) yy->yy_text);

    // read the period type (Y, Q, M, W, D)
    char period_type = (char) YY_getc(yy);
    buf += period_type;

    // read the period step (digits)
    type = YY_lex(yy);
    if(type != YY_LONG)
        return nullptr;
    buf += std::string((char*) yy->yy_text);

    Period* period = new Period(std::string(buf));
    return period;
}


/**
 *  Reads the next tokens on the YY stream and tries to interpret them as a Sample (2 x Period) definition (<long><char><long> <long><char><long>).
 *  If it is not possible, returns NULL.
 *
 *  @param [in, out]    yy  YYFILE*     YY stream
 *  @return                 Period*     NULL or pointer to an allocated Period
 *
 *  TODO: improve (correct) if the syntax is incorrect on YY stream.
 */
std::shared_ptr<Sample> K_read_smpl(YYFILE* yy)
{
    std::shared_ptr<Sample> sample_ptr = nullptr;
    Period* one = K_read_per(yy);
    if(!one)
    {
        kerror(0, "%s incorrect period", YY_error(yy));
        return sample_ptr;
    }

    Period* two = K_read_per(yy);
    if(!two)
    {
        kerror(0, "%s incorrect period", YY_error(yy));
        delete one;
        return sample_ptr;
    }

    int nb = two->difference(*one);
    if(nb < 0)
    {
        kerror(0, "%s second period is before the first one", YY_error(yy));
        delete one;
        delete two;
        return sample_ptr;
    }

    sample_ptr = std::make_shared<Sample>(*one, *two);

    delete one;
    delete two;

    return sample_ptr;
}


/**
 *  Reads the next token on the YY stream: LEFT, RIGHT or CENTER.
 *  If the token is not one of them, returns LEFT and rewinds yy.
 *
 *  @param [in, out]    yy  YYFILE*     YY stream
 *  @return                 int         1 for CENTER, 2 for RIGHT, 0 otherwise
 *
 */
int K_read_align(YYFILE* yy)
{
    int keyw;

    keyw = YY_lex(yy);
    switch(keyw)
    {
        case TABLE_CELL_LEFT :
            return 0;
        case TABLE_CELL_CENTER:
            return 1;
        case TABLE_CELL_RIGHT :
            return 2;
        default       :
            YY_unread(yy);
            return 0;
    }
}


/**
 *  Searches the position of a integer in a table of YYKEYS and writes the corresponding token onto fd.
 *
 *  @see http://www.xon.be/scr4/libs1/libs157.htm for more information on YYKEYS.
 *
 *  @param [in] fd      FILE*     file pointer
 *  @param [in] table   YYKEYS*   pointer to a table of YYKEYS
 *  @param [in] def     int       numerical value of a token
 *  @return             int       0
 */

int K_wrdef(FILE* fd, YYKEYS* table, int def)
{
    YYKEYS  *yk;

    for(yk = table ; yk->yk_word != 0 ; yk++)
    {
        if(yk->yk_def == def)
        {
            fprintf(fd, "%s ", yk->yk_word);
            return 0;
        }
    }

    fprintf(fd, "/* UNDEFINED */ ");
    return 0;
}

/**
 *  Helper function passed as parameter to qsort to sort a table of YYKEYS.
 *
 *  @param [in] yy1     YYKEYS* pointer to a YYKEYS struct
 *  @param [in] yy2     YYKEYS* pointer to a YYKEYS struct
 *  @return             int     -1 if yy1 < yy2, 0 if yy1 == yy2, 1 if yy1 > yy2
 *
 */
int K_compare(YYKEYS* yy1, YYKEYS* yy2)
{
    return(strcmp((char*) yy1->yk_word, (char*) yy2->yk_word));
}

/**
 *  Wraps a string (by inserting \n) to limit each line to lg characters. Splits on spaces or one of ";,*+-/)".
 *  If the string contains a \n, doesn't modify the string (but allocates a copy).
 *
 *  @param [in] in char*    input string.
 *  @param [in] lg int      max length of a line after  transformation.
 *  @return        char*    allocated string (SCR_free) of max lg chars between \n or NULL if in is NULL.
 *
 */
char *K_wrap(char *in, int lg)
{
    if(in == 0)
        return NULL;
    std::string txt = K_wrap(std::string(in), lg);
    return (char*) SCR_stracpy((unsigned char*) txt.c_str());
}
