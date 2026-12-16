/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"

/// Character continuing a macro on the next line and escaping the double quotes of a quoted string
static constexpr char A2M_EOLCH = '#';

/// Text up to its first char 0 (the A2M files are text files)
static std::string up_to_nul(const std::string& txt)
{
    return txt.c_str();
}

static bool is_word_char(int ch)
{
    return is_oem_alnum(ch) || ch == '_';
}

/**
 *  @brief Opens the file `filename` or, if from_memory is true, creates an empty text to be filled by
 *         append(). Check is_open() after the construction.
 */
A2MREADER::A2MREADER(const std::string& filename, bool from_memory) : in_memory(from_memory)
{
    if(in_memory) return;
    main_file.filename = strip_end(filename);
    main_file.fd.reset(fopen(filename.c_str(), "r"));
}

A2MREADER::SOURCE& A2MREADER::current()
{
    return included_file ? *included_file : main_file;
}

/**
 *  @brief Adds txt before the text still to be read.
 */
void A2MREADER::push_front(const std::string& txt)
{
    auto& pending = current().pending;

    pending.insert(pending.begin(), txt.begin(), txt.end());
}

/**
 *  @brief Adds txt after the text recorded by push_front() and append() and not read yet.
 */
void A2MREADER::append(const std::string& txt)
{
    auto& pending = current().pending;

    pending.insert(pending.end(), txt.begin(), txt.end());
}

/**
 *  @brief ch will be the next char to be read. Does nothing if ch is EOF.
 */
void A2MREADER::unget_char(int ch)
{
    if(ch == EOF || ch == 0) return;
    current().pending.push_front((unsigned char) ch);
}

/**
 *  @brief Next char of the included file, if any, or of the main file, without preprocessing.
 */
int A2MREADER::next_raw_char()
{
    while(true) {
        SOURCE& src = current();
        int ch;

        if(!src.pending.empty()) {
            ch = src.pending.front();
            src.pending.pop_front();
        }
        else {
            ch = src.fd ? getc(src.fd.get()) : EOF;
            if(ch == '\n') {
                src.line++;
                src.col = 0;
            }
            else if(ch == '\t') {       // replaced by spaces
                for(; src.col % 8 ; src.col++) src.pending.push_front(' ');
                ch = ' ';
            }
            src.col++;
        }

        if(ch != EOF) return ch;
        if(!included_file) {
            skip = false;
            return EOF;
        }
        included_file.reset();
    }
}

/**
 *  @brief Next char of the file: executes the directives (.define, .include, .ifdef...) and expands the
 *         macros. An unknown directive or macro is returned as is.
 */
int A2MREADER::get_char()
{
    while(true) {
        int ch = next_raw_char();
        int prev = prev_char;

        prev_char = ch;
        if(!in_define && ch == directive_char && prev == '\n') {
            bool old_skip = skip;

            skip = false;
            std::string name = read_name();
            skip = old_skip;

            if(name == "endif")        read_endif();
            else if(name == "ifdef")   read_ifdef();
            else if(name == "else")    read_else();
            else if(skip)              continue;
            else if(name == "define")  read_define();
            else if(name == "undef")   read_undef();
            else if(name == "include") read_include();
            else {
                push_front(name);
                prev_char = 0;
                return directive_char;
            }
            continue;
        }

        if(ch == EOF) return EOF;
        if(skip) continue;

        if(ch == macro_char) {
            std::string name = read_name();
            auto it = macros.find(name);
            if(it == macros.end()) {
                push_front(name);
                return macro_char;
            }
            push_front(it->second);
            continue;
        }
        return ch;
    }
}

/// Name of a directive or of a macro, followed or not by ';' (skipped)
std::string A2MREADER::read_name()
{
    std::string name = read_word(255);
    int next = next_raw_char();

    if(next != ';') unget_char(next);
    return name;
}

/********** Directives *********************/

void A2MREADER::read_ifdef()
{
    skip = false;
    skip_spaces();
    std::string name = read_word(255);
    skip_to_eol();
    skip = !macros.contains(name);
}

void A2MREADER::read_else()
{
    bool old_skip = skip;

    skip = false;
    skip_to_eol();
    skip = !old_skip;
}

void A2MREADER::read_endif()
{
    skip = false;
    skip_to_eol();
}

/// The text of a macro continues on the next line if its line ends with A2M_EOLCH (not doubled)
void A2MREADER::read_define()
{
    std::string txt;

    in_define = true;
    skip_spaces();
    std::string name = read_word(255);
    macros.try_emplace(name);       // defined (with its previous text, if any) while its text is read
    skip_spaces();
    while(true) {
        int ch = get_char();
        if(ch == EOF) break;
        if(ch == '\n') {
            if(txt.empty() || txt.back() != A2M_EOLCH) break;
            txt.pop_back();
            if(!txt.empty() && txt.back() == A2M_EOLCH) break;
        }
        txt += (char) ch;
    }
    macros[name] = up_to_nul(txt);
    in_define = false;
}

void A2MREADER::read_undef()
{
    skip_spaces();
    std::string name = read_word(255);
    skip_to_eol();
    macros.erase(name);
}

/// WARNING: a file included by an included file replaces it: the rest of the first one is not read
void A2MREADER::read_include()
{
    skip_spaces();
    std::string filename = read_string(255);
    bool quoted = filename.starts_with('"');
    if(filename.ends_with('"')) filename.pop_back();
    if(quoted && !filename.empty()) filename.erase(0, 1);
    skip_to_eol();

    included_file = std::make_unique<SOURCE>();
    included_file->fd.reset(fopen(filename.c_str(), "r"));
    if(!included_file->fd) {
        included_file.reset();
        printf("%s[%d;%d]: Cannot open file\n", main_file.filename.c_str(), main_file.line, main_file.col);
    }
}

/********** Reading functions **************/

/**
 *  @brief Skips the spaces and tabs.
 */
void A2MREADER::skip_spaces()
{
    int ch;

    do ch = get_char(); while(ch == ' ' || ch == '\t');
    unget_char(ch);
}

/**
 *  @brief Skips the text up to the end of the line (included).
 */
void A2MREADER::skip_to_eol()
{
    int ch;

    do ch = get_char(); while(ch != EOF && ch != '\n');
}

/**
 *  @brief Reads the text up to one of the chars of `delims` (not read) or to the end of the file.
 */
std::string A2MREADER::read_to_chars(const std::string& delims)
{
    std::string txt;
    int ch;

    while((ch = get_char()) != EOF && !is_char_in(ch, delims.c_str())) txt += (char) ch;
    unget_char(ch);
    return up_to_nul(txt);
}

/**
 *  @brief Reads the rest of the line. The end of the line is read but not returned.
 */
std::string A2MREADER::read_line()
{
    std::string txt = read_to_chars("\n");

    get_char();
    return txt;
}

/**
 *  @brief Reads the chars accepted by the function `accept`.
 *         WARNING: if max_length chars are read, the last one is returned and will be read again.
 */
template<typename Accept> std::string A2MREADER::read_while(Accept accept, int max_length)
{
    std::string txt;
    int ch;

    while(true) {
        ch = get_char();
        if(ch == EOF || !accept(ch)) break;
        txt += (char) ch;
        if((int) txt.size() >= max_length) break;
    }
    unget_char(ch);
    return up_to_nul(txt);
}

/// Letters (accented or not), digits and '_'
std::string A2MREADER::read_word(int max_length)
{
    return read_while(is_word_char, max_length);
}

/// Text up to a space or an end of line
std::string A2MREADER::read_string(int max_length)
{
    return read_while([](int ch) { return ch != ' ' && ch != '\t' && ch != '\n'; }, max_length);
}

/// Integer, 0 if there is no integer
long A2MREADER::read_long()
{
    skip_spaces();
    return atol(read_while([](int ch) { return is_char_in(ch, "0123456789-"); }, 50).c_str());
}

/// Real number, 0.0 if there is no number
double A2MREADER::read_double()
{
    skip_spaces();
    return atof(read_while([](int ch) { return is_char_in(ch, "0123456789-.eE"); }, 50).c_str());
}

/**
 *  @brief Reads the text up to the closing double quote (the opening one is already read) or to the end
 *         of the line (not read). A2M_EOLCH before '"' or A2M_EOLCH is an escape char.
 */
std::string A2MREADER::read_quoted_string()
{
    std::string txt;
    int ch;

    while((ch = get_char()) != EOF) {
        if((ch == A2M_EOLCH || ch == '"') && !txt.empty() && txt.back() == A2M_EOLCH) {
            txt.back() = (char) ch;
            continue;
        }
        if(ch == '"') break;
        if(ch == '\n') {
            unget_char(ch);
            break;
        }
        txt += (char) ch;
    }
    return up_to_nul(txt);
}
