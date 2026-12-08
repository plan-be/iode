/**
 * @header4iode
 *
 * Helper functions for reading and writing IODE ascii files containing mostly IODE obect definitions.
 *
 * The class Tokenizer is the C++ replacement of the SCR4 group of functions "YY"
 * (see http://www.xon.be/scr4/libs1/libs157.htm). Its methods read_real(), read_long(), read_str(),
 * read_per(), read_smpl() and read_align() replace the functions K_read_*().
 */
#include "api/pch.h"
#include "api/k_super.h"
#include "api/objs/tables.h"
#include "api/utils/tokenizer.h"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>


/* ======================================================================== *
 *                              Tokenizer                                 *
 * ======================================================================== */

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
    return ch != TOKEN_EOF && (SCR_is_alpha(ch) || yy_is_digit(ch) || ch == '_');
}

/**
 *  Opens a file (TOKEN_FILE), a string (TOKEN_MEM) or the standard input (TOKEN_STDIN) for reading.
 *  Equivalent of YY_open().
 *
 *  @param [in] input       const std::string&  filename (TOKEN_FILE) or text to read (TOKEN_MEM)
 *  @param [in] input_type  int                 TOKEN_FILE, TOKEN_MEM or TOKEN_STDIN
 *  @param [in] keywords    vector<TokenKeyword>   keywords recognized by lex()
 *
 *  @note If the file cannot be opened, is_open() returns false and every read returns TOKEN_EOF.
 *  @throw std::invalid_argument if input_type is not TOKEN_FILE, TOKEN_MEM or TOKEN_STDIN
 */
Tokenizer::Tokenizer(const std::string& input, int input_type,
                         const std::vector<TokenKeyword>& keywords)
    : Tokenizer(input, input_type, sort_keywords(keywords))
{
}

/**
 *  Same as the constructor above, but shares a table of keywords already sorted by
 *  sort_keywords() instead of copying and sorting the keywords.
 *
 *  @param [in] input           const std::string&  filename (TOKEN_FILE) or text to read (TOKEN_MEM)
 *  @param [in] input_type      int                 TOKEN_FILE, TOKEN_MEM or TOKEN_STDIN
 *  @param [in] sorted_keywords SortedKeywords      keywords returned by sort_keywords()
 *                                                  (nullptr = no keywords)
 *
 *  @throw std::invalid_argument if input_type is not TOKEN_FILE, TOKEN_MEM or TOKEN_STDIN
 */
Tokenizer::Tokenizer(const std::string& input, int input_type, SortedKeywords sorted_keywords)
    : keywords(std::move(sorted_keywords))
{
    if(input_type != TOKEN_FILE && input_type != TOKEN_MEM && input_type != TOKEN_STDIN)
        throw std::invalid_argument("Tokenizer: illegal input type " + std::to_string(input_type));

    if(!keywords)
        keywords = std::make_shared<const std::vector<TokenKeyword>>();

    // lex() searches the keywords by binary search: they must be sorted by word
    assert(std::is_sorted(keywords->begin(), keywords->end(),
           [](const TokenKeyword& a, const TokenKeyword& b) { return a.word < b.word; }));

    sources.emplace_back();
    opened = open_source(sources.back(), input, input_type);
}

/**
 *  Returns a copy of keywords sorted by word (stable sort: if a word appears twice, the first
 *  one is found first, as with the scr4 YY functions after qsort). The result can be shared by
 *  many tokenizers (see the constructor taking SortedKeywords).
 *
 *  @param [in] keywords    vector<TokenKeyword>   keywords recognized by lex()
 *  @return                 SortedKeywords         read-only copy of keywords sorted by word
 */
Tokenizer::SortedKeywords Tokenizer::sort_keywords(const std::vector<TokenKeyword>& keywords)
{
    std::vector<TokenKeyword> sorted(keywords);
    std::stable_sort(sorted.begin(), sorted.end(),
                     [](const TokenKeyword& a, const TokenKeyword& b) { return a.word < b.word; });
    return std::make_shared<const std::vector<TokenKeyword>>(std::move(sorted));
}

bool Tokenizer::open_source(Source& src, const std::string& input, int input_type)
{
    src.input_type = input_type;
    switch(input_type)
    {
        case TOKEN_FILE:
            src.name = input;
        {
            // a shared_ptr without the FileCloser deleter would call delete on the FILE*
            std::FILE* fp = std::fopen(input.c_str(), "r");
            if(fp)
                src.fd.reset(fp, FileCloser());
            else
                src.fd.reset();
            return src.fd != nullptr;
        }
        case TOKEN_MEM:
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
std::string Tokenizer::error() const
{
    const Source& src = current();
    switch(src.input_type)
    {
        case TOKEN_FILE:
            return src.name + "[" + std::to_string(src.line) + ";" + std::to_string(src.col) + "]";
        case TOKEN_MEM:
            return "(string)[" + std::to_string(src.cpos) + "]";
        default:
            return "(stdin)[" + std::to_string(src.line) + ";" + std::to_string(src.col) + "]";
    }
}

int Tokenizer::raw_getc()
{
    Source& src = current();
    switch(src.input_type)
    {
        case TOKEN_FILE:
            return src.fd ? std::fgetc(src.fd.get()) : EOF;
        case TOKEN_MEM:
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
 *  @return int     next character (0-255) or TOKEN_EOF
 */
int Tokenizer::get_char()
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
                return TOKEN_EOF;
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
 *  to TOKEN_MAX_RECORD chars: if the limit is reached, the text is not recorded.
 *
 *  @param [in] txt     std::string_view    characters to record
 *  @return             int                 0 on success, -1 if the buffer is full
 */
int Tokenizer::record(std::string_view txt)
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
        if(add + src.rec_alloc >= TOKEN_MAX_RECORD)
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
 *  TOKEN_EOF and '\0' are ignored.
 */
void Tokenizer::unget_char(int ch)
{
    if(ch == TOKEN_EOF)
        return;
    char c = (char) ch;
    record(std::string_view(&c, 1));
}

/**
 *  Skips the white spaces (' ', '\t', '\n', '\r', '\v', '\f'). Equivalent of YY_skip_spaces().
 */
void Tokenizer::skip_spaces()
{
    int ch;
    do ch = get_char();
    while(yy_is_space(ch));
    if(ch != TOKEN_EOF)
        unget_char(ch);
}

/**
 *  Skips the text up to and including the character c (or up to the end of the input).
 *  Equivalent of YY_skip_to_char().
 */
void Tokenizer::skip_to_char(int c)
{
    while(true)
    {
        int ch = get_char();
        if(ch == TOKEN_EOF || ch == c)
            return;
    }
}

/**
 *  Reads the text up to the character c (excluded) or the end of the input.
 *  The text read is available in text(). Equivalent of YY_read_to_char().
 *
 *  @return int     last character read (c or TOKEN_EOF)
 */
int Tokenizer::read_to_char(int c)
{
    char ch = (char) c;
    return read_to_chars(std::string_view(&ch, 1));
}

/**
 *  Reads the text up to one of the characters of chars (excluded) or the end of the input.
 *  The text read is available in text(). Equivalent of YY_read_to_chars().
 *
 *  @return int     last character read (one of chars or TOKEN_EOF)
 */
int Tokenizer::read_to_chars(std::string_view chars)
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
        if(ch == TOKEN_EOF || chars.find((char) ch) != std::string_view::npos)
            return ch;
        add_to_text(ch);
    }
}

// Appends ch to m_text. The text is limited to TOKEN_MAX_STRING_LG chars.
void Tokenizer::add_to_text(int ch)
{
    if(m_text.size() >= TOKEN_MAX_STRING_LG)
    {
        if(!text_overflow_msg)
            std::fprintf(stderr, "%s : string exceeds %d chars\n", error().c_str(), TOKEN_MAX_STRING_LG);
        text_overflow_msg = true;
        return;
    }
    m_text.push_back((char) ch);
}

// Reads a comment up to "*/" ("/*" already read)
void Tokenizer::read_comment()
{
    while(true)
    {
        int ch;
        do ch = get_char();
        while(ch != '*' && ch != TOKEN_EOF);
        if(ch == TOKEN_EOF)
        {
            m_type = TOKEN_EOF;
            return;
        }
        ch = get_char();
        if(ch == '/')
            break;
        unget_char(ch);
    }
    m_type = TOKEN_COMMENT;
}

// Reads a word (letters, digits and '_'). Returns its length.
int Tokenizer::read_word()
{
    m_text.clear();
    text_overflow_msg = false;
    while(true)
    {
        int ch = get_char();
        if(!yy_is_word_char(ch))
        {
            if(ch != TOKEN_EOF)
                unget_char(ch);
            return (int) m_text.size();
        }
        add_to_text(ch);
    }
}

// Reads a control char (^ already read): ^A-^Z, ^a-^z and ^[ (escape)
int Tokenizer::read_control()
{
    int ch = get_char();
    if(ch == '[') return 033;
    if(ch >= 'A' && ch <= 'Z') return ch - 'A' + 1;
    if(ch >= 'a' && ch <= 'z') return ch - 'a' + 1;
    if(ch != TOKEN_EOF)
        unget_char(ch);
    return '^';
}

// Reads an escape sequence (\ already read): \n, \t..., \xHH, \dDDD and \OOO (octal)
int Tokenizer::read_escape()
{
    char buf[4] = { 0, 0, 0, 0 };
    int  res, mult;

    int ch = get_char();
    switch(ch)
    {
        case TOKEN_EOF: return TOKEN_EOF;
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
                if(c == TOKEN_EOF) return TOKEN_EOF;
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
                if(c == TOKEN_EOF) return TOKEN_EOF;
                buf[i] = (char) c;
            }
            return std::atoi(buf);
        case '0': case '1': case '2': case '3':
        case '4': case '5': case '6': case '7':
            buf[0] = (char) ch;
            for(int i = 1; i < 3; i++)
            {
                int c = get_char();
                if(c == TOKEN_EOF) return TOKEN_EOF;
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
void Tokenizer::read_letter()
{
    int ch = get_char();
    if(ch == '\\')     ch = read_escape();
    else if(ch == '^') ch = read_control();

    m_text.clear();
    // YY stored the char in a C string: '\0' gives an empty text
    if((char) ch != '\0')
        m_text.push_back((char) ch);

    do ch = get_char();
    while(ch != '\'' && ch != TOKEN_EOF);
}

// Reads a string up to the char quote (first quote already read)
void Tokenizer::read_string(int quote)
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
        else if(ch == quote || ch == TOKEN_EOF)
            return;
        add_to_text(ch);
    }
}

// Reads an unsigned number. dbl is true if '.' has already been read (stored in m_text).
int Tokenizer::read_num(bool dbl)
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
        if(ch != TOKEN_EOF)
            unget_char(ch);
        break;
    }

    if(!dbl && m_text.size() < 10)
    {
        m_long = std::strtol(m_text.c_str(), nullptr, 10);
        m_type = TOKEN_LONG;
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
        m_type = TOKEN_DOUBLE;
    }
    return m_type;
}

// $NAME: if NAME is defined, records its definition and returns 0.
// Otherwise, records NAME (it will be read as the next token) and returns -1.
int Tokenizer::find_def()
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
int Tokenizer::define()
{
    skip_spaces();
    if(read_word() == 0)
        return -1;
    std::string name = m_text.substr(0, TOKEN_MAX_DEF_LG);
    m_text.clear();
    while(true)
    {
        int c = get_char();
        if(c == '\n' || c == TOKEN_EOF)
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
int Tokenizer::ifdef(bool flag)
{
    current().nb_if++;
    skip_spaces();
    if(read_word() == 0)
        return -1;
    std::string name = m_text.substr(0, TOKEN_MAX_DEF_LG);
    bool found = defines.find(name) != defines.end();
    if(flag != found)
        if(find_end_else() != 0)
            return -1;
    return 0;
}

// Skips the text up to the #else or #endif of the current #ifdef level
int Tokenizer::find_end_else()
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
int Tokenizer::include()
{
    skip_spaces();
    int ch = get_char();
    if(ch != TOKEN_STRING_DELIMITER && ch != TOKEN_CHAR_DELIMITER)
        return TOKEN_ERROR;
    read_string(ch);
    std::string filename(m_text.c_str());
    if(m_text.empty())
        return TOKEN_ERROR;
    skip_to_eol();

    std::filesystem::path path(filename);
    if(current().input_type == TOKEN_FILE)
        path = std::filesystem::path(current().name).parent_path() / path;

    Source src;
    if(!open_source(src, path.string(), TOKEN_FILE))
        return TOKEN_ERROR;
    sources.push_back(std::move(src));
    return 0;
}

/**
 *  Reads the next token. Equivalent of YY_read().
 *
 *  The value of the token is available in text(), long_value() or double_value().
 *
 *  @return int     TOKEN_EOF, TOKEN_LONG, TOKEN_DOUBLE, TOKEN_STRING, TOKEN_LETTER, TOKEN_WORD, TOKEN_SPECIAL,
 *                  TOKEN_COMMENT, TOKEN_UNKNOWN (#else or #endif without #ifdef) or
 *                  TOKEN_ERROR (unknown or incorrect directive)
 */
int Tokenizer::read()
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
                m_type = TOKEN_COMMENT;
                return m_type;
            }
            if(ch1 != TOKEN_EOF)
                unget_char(ch1);
        }

        switch(ch)
        {
            case TOKEN_STRING_DELIMITER:
                read_string(ch);
                m_type = TOKEN_STRING;
                return m_type;

            case '\'':
                read_letter();
                m_type = TOKEN_LETTER;
                return m_type;

            case '$':
                if(find_def() == 0)
                    continue;
                m_text = "$";
                m_type = TOKEN_SPECIAL;
                return m_type;

            case '#':
                read_word();
                if(m_text == "include")
                {
                    if(include() != 0) return TOKEN_ERROR;
                    continue;
                }
                if(m_text == "define")
                {
                    if(define() != 0) return TOKEN_ERROR;
                    continue;
                }
                if(m_text == "ifdef")
                {
                    if(ifdef(true) != 0) return TOKEN_ERROR;
                    continue;
                }
                if(m_text == "ifndef")
                {
                    if(ifdef(false) != 0) return TOKEN_ERROR;
                    continue;
                }
                if(m_text == "endif")
                {
                    if(current().nb_if < 1) return TOKEN_UNKNOWN;
                    current().nb_if--;
                    return TOKEN_COMMENT;
                }
                if(m_text == "else")
                {
                    if(current().nb_if < 1) return TOKEN_UNKNOWN;
                    if(find_end_else() != 0) return TOKEN_UNKNOWN;
                    return TOKEN_COMMENT;
                }
                if(m_text == "debug")
                {
                    std::fprintf(stderr, "%s : debug\n", error().c_str());
                    skip_to_eol();
                    return TOKEN_COMMENT;
                }
                return TOKEN_ERROR;

            case TOKEN_EOF:
                // end of an included file: continue with the including file
                if(sources.size() > 1)
                {
                    sources.pop_back();
                    continue;
                }
                m_type = TOKEN_EOF;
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
                    m_type = TOKEN_WORD;
                    return m_type;
                }

                m_text.clear();
                if((char) ch != '\0')
                    m_text.push_back((char) ch);
                m_type = TOKEN_SPECIAL;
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
bool Tokenizer::find_keyword(size_t& pos) const
{
    const std::vector<TokenKeyword>& keys = *keywords;
    auto it = std::lower_bound(keys.begin(), keys.end(), m_text,
                               [](const TokenKeyword& k, const std::string& txt) { return k.word < txt; });
    if(it == keys.end() || it->word != m_text)
        return false;
    pos = (size_t) (it - keys.begin());
    return true;
}

// Returns the def of the keyword m_text or -1
int Tokenizer::find_string()
{
    size_t pos;
    return find_keyword(pos) ? (*keywords)[pos].def : -1;
}

// Returns the def of the operator m_text (1 char) or of the operator of 2 chars starting
// with m_text, or -1. As in YY, the spaces between the 2 chars are skipped.
int Tokenizer::find_oper()
{
    size_t pos;
    if(!find_keyword(pos))
        return -1;

    const std::vector<TokenKeyword>& keywords = *this->keywords;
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
int Tokenizer::lex()
{
    while(true)
    {
        int type = read();
        switch(type)
        {
            case TOKEN_COMMENT:
                continue;

            case TOKEN_WORD:
            {
                if(!case_sensitive)
                    for(char& c : m_text)
                        c = (char) SCR_upper_char((unsigned char) c);
                if(keywords->empty())
                    return TOKEN_WORD;
                int found = find_string();
                return (found < 0) ? TOKEN_WORD : found;
            }

            case TOKEN_SPECIAL:
            {
                if(keywords->empty())
                    return TOKEN_SPECIAL;
                int found = find_oper();
                return (found < 0) ? TOKEN_SPECIAL : found;
            }

            default:
                return type;
        }
    }
}


/* ======================================================================== *
 *                    Tokenizer: reading IODE values                      *
 * ======================================================================== */

/**
 *  Reads a token and interprets it as a double if possible.
 *  If not, returns IODE_NAN and rewinds the stream.
 *
 *  The token can be a double, a long (possibly preceded by '-') or the string "na" (= IODE_NAN).
 *  The special characters '/' and '.' are also read as IODE_NAN.
 *
 *  @return                 double          value of the next token or IODE_NAN.
 */
double Tokenizer::read_real()
{
    int minus = 1;

    while(true)
    {
        switch(lex())
        {
            case TOKEN_DOUBLE:
                return minus * double_value();
            case TOKEN_LONG:
                return (double) (minus * long_value());
            case TABLE_ASCII_BREAK:
            case TOKEN_SPECIAL:
                if(text().c_str()[0] == '-')
                {
                    minus = -1;
                    continue;
                }
                if(text().c_str()[0] != '/' && text().c_str()[0] != '.')
                    unread();
                return IODE_NAN;
            case TOKEN_WORD:
                if(text() != "na")
                    unread();
                return IODE_NAN;
            default:
                unread();
                return IODE_NAN;
        }
    }
}

/**
 *  Reads a token and returns it as a long (possibly preceded by '-' or '+').
 *  If the token is not a long, returns 0 and rewinds the stream.
 *
 *  @return                 long            value of the next token or 0.
 */
long Tokenizer::read_long()
{
    long minus = 1;

    while(true)
    {
        switch(lex())
        {
            case TOKEN_LONG:
                return minus * long_value();
            case TOKEN_SPECIAL:
                if(text().c_str()[0] == '-')
                {
                    minus = -1;
                    continue;
                }
                if(text().c_str()[0] == '+')
                {
                    minus = 1;
                    continue;
                }
                unread();
                return 0;
            default:
                unread();
                return 0;
        }
    }
}

/**
 *  Reads a token. If it is a string, returns it. If not, returns an empty string
 *  (the token is not rewound).
 *
 *  To distinguish an empty string token ("") from a token which is not a string,
 *  check type() (TOKEN_STRING or not) after the call.
 *
 *  @return                 std::string     the string or "" if the token is not a string
 */
std::string Tokenizer::read_str()
{
    if(lex() != TOKEN_STRING)
        return "";
    // the YY version returned a C string
    return string_value();
}

/**
 *  Reads the next tokens and tries to interpret them as a Period (<long><char><long>).
 *
 *  @return                 std::shared_ptr<Period> the period or nullptr
 *  @throw std::invalid_argument if the text read is not a valid period (e.g. 2000X1)
 */
std::shared_ptr<Period> Tokenizer::read_per()
{
    // read the year
    if(lex() != TOKEN_LONG)
        return nullptr;
    std::string buf = text();

    // read the periodicity (Y, Q, M, W, D)
    buf += (char) get_char();

    // read the period step
    if(lex() != TOKEN_LONG)
        return nullptr;
    buf += text();

    return std::make_shared<Period>(buf);
}

/**
 *  Reads the next tokens and tries to interpret them as a Sample (2 periods).
 *  If it is not possible, displays an error message and returns nullptr.
 *
 *  @return                 shared_ptr<Sample>      the sample or nullptr
 */
std::shared_ptr<Sample> Tokenizer::read_smpl()
{
    std::shared_ptr<Period> one = read_per();
    if(!one)
    {
        kerror(0, std::format("{} incorrect period", error()));
        return nullptr;
    }

    std::shared_ptr<Period> two = read_per();
    if(!two)
    {
        kerror(0, std::format("{} incorrect period", error()));
        return nullptr;
    }

    if(two->difference(*one) < 0)
    {
        kerror(0, std::format("{} second period is before the first one", error()));
        return nullptr;
    }

    return std::make_shared<Sample>(*one, *two);
}

/**
 *  Reads the next token: LEFT, RIGHT or CENTER (keywords TABLE_CELL_*).
 *  If the token is not one of them, returns 0 (LEFT) and rewinds the stream.
 *
 *  @return                 int             1 for CENTER, 2 for RIGHT, 0 otherwise
 */
int Tokenizer::read_align()
{
    switch(lex())
    {
        case TABLE_CELL_LEFT:
            return 0;
        case TABLE_CELL_CENTER:
            return 1;
        case TABLE_CELL_RIGHT:
            return 2;
        default:
            unread();
            return 0;
    }
}


/**
 *  Searches a def value in a list of keywords and writes the corresponding keyword followed 
 *  by a space onto fd. If def is not found, writes the comment "UNDEFINED".
 *  
 *  @param [in] fd          FILE&                       output stream
 *  @param [in] keywords    std::vector<TokenKeyword>&     keywords (searched in their order)
 *  @param [in] def         int                         def value of the keyword to write
 */
void write_def(FILE& fd, const std::vector<TokenKeyword>& keywords, int def)
{
    for(const TokenKeyword& keyword : keywords)
    {
        if(keyword.def == def) 
        {
            fprintf(&fd, "%s ", keyword.word.c_str());
            return;
        }
    }
    fprintf(&fd, "/* UNDEFINED */ ");
}

