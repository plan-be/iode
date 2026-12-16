#pragma once
#include "api/constants.h"
#include "api/utils/oem_text.h"    // characters and texts encoded in CP850 (OEM)

#include <string>
#include <vector>
#include <ctime>        // for std::time and std::tm
#include <cstdio>       // for std::snprintf
#include <cstdlib>      // for std::strtol
#include <cstring>      // for std::strlen, std::memcpy
#include <climits>      // for LONG_MAX
#include <cctype>
#include <numeric>      // for std::accumulate
#include <sstream>
#include <iostream>
#include <fstream>      // for std::ifstream, std::ofstream
#include <algorithm>
#include <stdexcept>
#include <functional>   // for std::hash
#include <iterator>     // for std::back_inserter
#include <unordered_set>
#include <filesystem>   // requires C++17
#include <string_view>  // requires C++17


#ifdef _MSC_VER // valid for both 32 and 64 bits
    #include <Windows.h>
    #include <direct.h>     // for _getdrive and _getdcwd
#else
    #include <iconv.h>
    #define CP_OEMCP -1
#endif


struct IodeRegexName
{
    std::string regex;
    std::string type;
};

struct FileType
{
    std::string name;
    std::vector<std::string> v_ext;

    FileType(const std::string& name = "", const std::vector<std::string>& v_ext = {}) 
        : name(name), v_ext(v_ext) {} 
};

const static std::vector<std::string> v_table_langs = { "English", "Dutch", "French" };

const static std::string report_ext = ".rep";

const static FileType file_comments("Comment", {".cmt", ".ac"});
const static FileType file_equations("Equation", {".eqs", ".ae"});
const static FileType file_identities("Identity", {".idt", ".ai"});
const static FileType file_lists("List", {".lst", ".al"});
const static FileType file_scalars("Scalar", {".scl", ".as"});
const static FileType file_tables("Table", {".tbl", ".at"});
const static FileType file_variables("Variable", {".var", ".av"});

// see IodeFileType in api/iode.h
const static std::vector<FileType> v_file_types = 
{
    file_comments,
    file_equations,
    file_identities,
    file_lists,
    file_scalars,
    file_tables,
    file_variables,
    FileType(),
    file_comments,
    file_equations,
    file_identities,
    file_lists,
    file_scalars,
    file_tables,
    file_variables,
    FileType(), 
    FileType("Report", {".rep"}), 
    FileType("A2m", {".a2m"}), 
    FileType("Agl", {".agl"}), 
    FileType("Profile", {".prf"}), 
    FileType("Dif", {".dif"}), 
    FileType("Mif", {".mif"}), 
    FileType("Rtf", {".rtf"}), 
    FileType("PostScript", {".ps"}), 
    FileType("Ascii", {".asc"}), 
    FileType("Text", {".txt"}), 
    FileType("Csv", {".csv"}), 
    FileType(),
    FileType("Html", {".html"}),
    FileType("Ref", {".ref"}), 
    FileType("Logs", {".log"}), 
    FileType("Settings", {".ini"}), 
    FileType("Any", {}), 
    FileType("Directory", {})
};

const static std::vector<std::string> vExportFormats = 
	{ "CSV", "DIF", "WKS", "TSP", "Reverse CSV" };

enum Encoding
{
    ENCODING_OEM850,
    ENCODING_UTF8
};


/* ****************************** *
 *      UTILITY FUNCTIONS         *
 * ****************************** */


// see http://www.cplusplus.com/forum/general/245426/
inline std::string convert_between_codepages(const std::string& str_in, const bool oem_to_utf8)
{
    if(str_in.empty()) 
        return str_in;

    char* c_in = const_cast<char*>(str_in.data());

#ifdef _MSC_VER
    const int codepage_in = oem_to_utf8 ? CP_OEMCP : CP_UTF8;
    const int codepage_out = oem_to_utf8 ? CP_UTF8 : CP_OEMCP;

    // add 1 because strlen doesn't count the ending \0 character
    int c_in_length = static_cast<int>(strlen(c_in)) + 1;
    // MultiByteToWideChar: https://docs.microsoft.com/fr-fr/windows/win32/api/stringapiset/nf-stringapiset-multibytetowidechar
    const int wchar_length = MultiByteToWideChar(codepage_in, 0, c_in, c_in_length, NULL, 0);
    wchar_t* wchar_array = new wchar_t[wchar_length];
    MultiByteToWideChar(codepage_in, 0, c_in, c_in_length, wchar_array, wchar_length);

    int c_out_length = WideCharToMultiByte(codepage_out, 0, wchar_array, wchar_length, NULL, 0, NULL, FALSE);
    // Warning: some special characters take 2 chars to be stored.
    //          In other words, s_out_length may be greater to s_in_length.
    //          This is why a new char array must be allocated and returned.
    char* c_out = new char[c_out_length];
    // WideCharToMultiByte: https://docs.microsoft.com/fr-fr/windows/win32/api/stringapiset/nf-stringapiset-widechartomultibyte
    WideCharToMultiByte(codepage_out, 0, wchar_array, wchar_length, c_out, c_out_length, NULL, FALSE);
    delete[] wchar_array;

    std::string str_out(c_out);
    delete[] c_out;

    return str_out;
#else
    const char* fromcode = oem_to_utf8 ? "CP850" : "UTF-8";
    const char* tocode = oem_to_utf8 ? "UTF-8" : "CP850";
    iconv_t conversion_descriptor = iconv_open(tocode, fromcode);
    
    size_t inbytesleft = strlen(c_in);
    // Allocate enough space for worst-case scenario
    size_t outbytesleft = inbytesleft * 4;
    std::string str_out(outbytesleft, '\0');
    char* c_out = &str_out[0];
    size_t result = iconv(conversion_descriptor, &c_in, &inbytesleft, &c_out, &outbytesleft);
    if (result == (size_t)-1) 
    {
        iconv_close(conversion_descriptor);
        throw std::runtime_error("Failed to convert string " + str_in);
    }

    // Resize the output string to the actual size of the converted data
    str_out.resize(str_out.size() - outbytesleft);
    
    iconv_close(conversion_descriptor);

    return str_out;
#endif
}

inline std::string oem_to_utf8(const std::string str_oem)
{
    return convert_between_codepages(str_oem, true);
}

inline std::string utf8_to_oem(const std::string str_utf8)
{
    return convert_between_codepages(str_utf8, false);
}

inline bool string_contains(const std::string& str, const char ch)
{
    return str.find(ch) != std::string::npos;
}

inline std::string to_lower(const std::string& input) 
{
    std::string result = input;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    return result;
}

inline std::string to_upper(const std::string& input) 
{
    std::string result = input;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c){ return std::toupper(c); });
    return result;
}

/**
 * @brief Joins the elements of a container of strings into a single string using a specified separator.
 * 
 * @tparam Container The type of container (e.g., std::vector<std::string> or std::set<std::string>).
 * @param container The container of strings to be joined.
 * @param separator The string used to separate each element in the final concatenated string.
 * @return The concatenated string formed by joining all elements of the input container with the separator.
 */
template <typename Container>
inline std::string template_join(const Container& container, const std::string& separator) 
{
    if (container.empty()) 
        return "";

    return std::accumulate(std::next(container.begin()), container.end(), *container.begin(),
        [&separator](const std::string& a, const std::string& b) { return a + separator + b; });
}

inline std::string join(const std::vector<std::string>& vec, const std::string& separator)
{
    return template_join<std::vector<std::string>>(vec, separator);
}

inline std::string join(const std::set<std::string>& vec, const std::string& separator)
{
    return template_join<std::set<std::string>>(vec, separator);
}


/**
 * @brief Splits a given string into substrings based on a specified delimiter.
 * 
 * @param str The string to be split.
 * @param delimiter The character used to identify where the string should be split.
 * @return A vector of strings containing the substrings after splitting the input string.
 */
inline std::vector<std::string> split(const std::string& str, char delimiter) 
{
    std::vector<std::string> result;
    std::string_view str_view(str);
    std::size_t start = 0;
    std::size_t end = 0;

    while ((end = str_view.find(delimiter, start)) != std::string_view::npos) 
    {
        result.emplace_back(str_view.substr(start, end - start));
        start = end + 1;
    }
    result.emplace_back(str_view.substr(start));

    return result;
}

/**
 * @brief split a string into substrings based on multiple delimiters
 * 
 * @param str 
 * @param delimiters 
 * @return std::vector<std::string> 
 */
inline std::vector<std::string> split_multi(const std::string& str, const std::string& delimiters)
{
    std::vector<std::string> result;
    size_t start = 0;
    while (true) 
    {
        size_t pos = str.find_first_of(delimiters, start);
        if (pos == std::string::npos) 
        {
            result.push_back(str.substr(start));
            break;
        }
        result.push_back(str.substr(start, pos - start));
        start = pos + 1;
    }
    return result;
}

/**
 * @brief Split a string according to the separators in delimiters.
 * Text enclosed in the quote character is not split.
 *
 * For example:
 * split_multi_quoted("abc,def,\"hij,klm\",z", ",", '"') returns
 * {"abc", "def", "hij,klm", "z"}.
 *
 * @param str string to split
 * @param delimiters separator characters
 * @param quote character opening and closing non-split substrings
 * @return split substrings
 */
inline std::vector<std::string> split_multi_quoted(const std::string& str,
    const std::string& delimiters, char quote)
{
    std::vector<std::string> result;
    size_t cursor = 0;
    bool in_quote = false;

    while(true)
    {
        size_t offset = 0;
        while(cursor + offset < str.size() && !in_quote)
        {
            const char current = str[cursor + offset];
            if(delimiters.find(current) != std::string::npos)
            {
                ++offset;
                continue;
            }
            if(current == quote)
            {
                in_quote = true;
                ++offset;
                continue;
            }
            break;
        }

        if(cursor + offset == str.size())
            break;

        cursor += offset;
        size_t end;
        if(in_quote)
        {
            end = str.find(quote, cursor);
            in_quote = false;
        }
        else
        {
            end = str.find_first_of(delimiters, cursor);
            if(end != std::string::npos && str[end] == quote)
                in_quote = true;
        }

        if(end == std::string::npos)
            end = str.size();

        result.emplace_back(str.substr(cursor, end - cursor));
        if(end == str.size())
            break;

        cursor = end + 1;
    }

    return result;
}

inline std::vector<std::string> split_whitespace(const std::string& str) 
{
    std::istringstream iss(str);
    std::vector<std::string> result;
    std::string token;
    while(iss >> token)
        result.push_back(token);
    return result;
}

/**
 * @brief Splits a string on any of the characters in delimiters and skips the empty tokens.
 * Same behaviour as the scr4 functions SCR_vtoms() and SCR_vtom().
 *
 * For example:
 * split_skip_empty("Jean    Marc;,,Pierre", " ,;") returns {"Jean", "Marc", "Pierre"}.
 * split_skip_empty("", ",") and split_skip_empty(",,,", ",") return {}.
 *
 * @param str        string to split
 * @param delimiters separator characters
 * @return           non-empty substrings
 */
inline std::vector<std::string> split_skip_empty(const std::string& str, const std::string& delimiters)
{
    std::vector<std::string> result;
    size_t start = str.find_first_not_of(delimiters);
    while(start != std::string::npos)
    {
        size_t end = str.find_first_of(delimiters, start);
        if(end == std::string::npos)
        {
            result.push_back(str.substr(start));
            break;
        }
        result.push_back(str.substr(start, end - start));
        start = str.find_first_not_of(delimiters, end);
    }
    return result;
}

/**
 * @brief Replaces (in place) all the occurrences of repl by by in str.
 * Occurrences are replaced from left to right, without overlap and without rescanning
 * the inserted text. Same behaviour as the scr4 function SCR_replace().
 *
 * For example:
 * replace_all(str = "AAAA", "AA", "B") gives "BB"
 * replace_all(str = "AAAA", "AA", "A") gives "AA"
 *
 * @param str   string to modify
 * @param repl  substring to replace (nothing is done if empty)
 * @param by    replacement string
 * @return      number of replacements
 */
inline int replace_all(std::string& str, const std::string& repl, const std::string& by)
{
    if(repl.empty())
        return 0;

    int nb_replacements = 0;
    size_t pos = 0;
    while((pos = str.find(repl, pos)) != std::string::npos)
    {
        str.replace(pos, repl.size(), by);
        pos += by.size();
        nb_replacements++;
    }
    return nb_replacements;
}

/**
 * @brief Replaces (in place) all the occurrences of the word repl by by in str.
 *        Same behaviour as the scr4 functions SCR_replace_gnl() (with chars != NULL) and
 *        SCR_replace_word() (word_chars = "_").
 *
 * An occurrence of repl is only replaced if the character before and the character after it are
 * neither a letter (accented CP850 letters included), nor a digit, nor one of word_chars. The
 * occurrences are searched from left to right and the inserted text is not rescanned.
 *
 * For example:
 * replace_word(str = "AB+ABC+AB_C+AB/2", "AB", "X") gives "X+ABC+AB_C+X/2"
 * replace_word(str = "\iAB\I+AB", "AB", "X", "_\\") gives "\iAB\I+X"
 *
 * Difference with scr4: str grows by itself (SCR_replace_gnl() required a buffer large enough).
 *
 * @param str         string to modify
 * @param repl        word to replace (nothing is done if empty)
 * @param by          replacement string
 * @param word_chars  characters considered as part of a word, in addition to the letters and digits
 * @return            number of replacements
 */
inline int replace_word(std::string& str, const std::string& repl, const std::string& by,
                        const std::string& word_chars = "_")
{
    if(repl.empty())
        return 0;

    auto is_word_char = [&word_chars](const char c)
    {
        return is_oem_alnum((unsigned char) c) || word_chars.find(c) != std::string::npos;
    };

    int nb_replacements = 0;
    size_t pos = 0;
    while((pos = str.find(repl, pos)) != std::string::npos)
    {
        const size_t end = pos + repl.size();
        if((pos > 0 && is_word_char(str[pos - 1])) || (end < str.size() && is_word_char(str[end])))
        {
            pos = end;
            continue;
        }
        str.replace(pos, repl.size(), by);
        pos += by.size();
        nb_replacements++;
    }
    return nb_replacements;
}

/**
 * @brief Adds a '\' before each '"' and each '\' of a text and (optionally) encloses it in quotes.
 *        Gives the text written by the scr4 function SCR_fprintf_esc().
 *
 * For example, the text  say "hi"  becomes  "say \"hi\"" .
 *
 * @param str         text to escape
 * @param add_quotes  true to add a '"' at the beginning and at the end of the result
 * @return            escaped text
 */
inline std::string escape_text(const std::string& str, const bool add_quotes = true)
{
    std::string res;
    res.reserve(str.size() + 2);
    if(add_quotes)
        res += '"';
    for(const char c : str)
    {
        if(c == '"' || c == '\\')
            res += '\\';
        res += c;
    }
    if(add_quotes)
        res += '"';
    return res;
}

/**
 * Recursive part of wildcard_match(), see below.
 *
 * @param pattern         pattern to match
 * @param text            text to test
 * @param case_sensitive  false to ignore the case
 * @param any             character matching any sequence of characters
 * @param not_at_start    true if text is not the beginning of the initial text
 * @param first           character replacing the first character of pattern (0 = not replaced)
 */
inline bool wildcard_match_from(const std::string_view pattern, const std::string_view text,
    const bool case_sensitive, const char any, const bool not_at_start, const char first = 0)
{
    // SCR_grep() reads the characters as (signed) char: the accented letters are negative, so they
    // are neither letters nor equal to their unaccented capital
    auto is_word_char = [](const char c) { return is_oem_alnum((signed char) c) || c == '_'; };
    auto same_char = [case_sensitive](const char c1, const char c2)
    {
        return c1 == c2 || (!case_sensitive &&
               oem_upper_char((signed char) c1) == oem_upper_char((signed char) c2));
    };
    auto pattern_char = [pattern, first](const size_t i) { return (i == 0 && first != 0) ? first : pattern[i]; };

    if(pattern.size() == 1 && pattern_char(0) == any)
        return true;

    size_t i = 0, j = 0;
    while(i < pattern.size())
    {
        const bool at_end = j >= text.size();
        const char p = pattern_char(i);
        switch(p)
        {
            case '\\':
                // the next character has no special meaning (a final '\' is ignored)
                i++;
                if(i == pattern.size())
                    return at_end;
                if(at_end || !same_char(pattern[i], text[j])) return false;
                break;
            case '?':
                if(at_end) return false;
                break;
            case '@':
                if(at_end || !is_word_char(text[j])) return false;
                break;
            case '&':
                if(at_end || is_word_char(text[j])) return false;
                break;
            case '!':
            case '|':
                if(at_end)
                {
                    i++;
                    continue;
                }
                // one character ('!' = '&', '|' = '@') or nothing at the start of the text
                if(wildcard_match_from(pattern.substr(i), text.substr(j), case_sensitive, any, j > 0,
                                       p == '!' ? '&' : '@'))
                    return true;
                return !not_at_start && j == 0 &&
                       wildcard_match_from(pattern.substr(i + 1), text, case_sensitive, any, true);
            default:
                if(p == any)
                {
                    i++;
                    if(i == pattern.size())
                        return true;
                    for( ; j < text.size(); j++)
                        if(wildcard_match_from(pattern.substr(i), text.substr(j), case_sensitive, any, j > 0))
                            return true;
                    return false;
                }
                if(at_end || !same_char(p, text[j])) return false;
                break;
        }
        i++;
        j++;
    }
    return j == text.size();
}

/**
 * @brief Checks if a text matches a pattern containing wildcard characters.
 *        Same behaviour as the scr4 functions SCR_grep() and SCR_grep_gnl() (which return 0 if
 *        the text matches).
 *
 * The whole text must match. Special characters of pattern:
 *   - '*' (or the character any): any sequence of characters, even empty;
 *   - '?': exactly one character;
 *   - '@': one unaccented letter, digit or '_';
 *   - '&': one character that is not one of them (so the accented letters match '&');
 *   - '|': like '@', or nothing at the start or at the end of the text;
 *   - '!': like '&', or nothing at the start or at the end of the text;
 *   - '\': removes the special meaning of the next character.
 * If case_sensitive is false, the letters a-z and A-Z are equal. The accented letters are only
 * equal to themselves.
 * If a '*' is not the last character of pattern, the rest of pattern needs at least one character
 * of text: "A**" and "A*|" do not match "A" ("A*" does).
 *
 * For example:
 * wildcard_match("*e?t*C", "test.c") returns true
 * wildcard_match("*!A1!*", "2*A1+B") and wildcard_match("*!A1!*", "A1") return true
 * wildcard_match("*!A1!*", "2*CA1+B") returns false
 *
 * Differences with scr4: pattern is not modified during the search; '&' does not match the end of the
 * text (SCR_grep() then read after the end of the text).
 *
 * @param pattern         pattern to match
 * @param text            text to test
 * @param case_sensitive  false to ignore the case
 * @param any             character matching any sequence of characters
 * @return                true if text matches pattern
 */
inline bool wildcard_match(const std::string& pattern, const std::string& text,
    const bool case_sensitive = false, const char any = '*')
{
    return wildcard_match_from(pattern, text, case_sensitive, any, false);
}

/**
 * @brief Wraps a text into lines of at most lg characters.
 * Same behaviour as the scr4 function SCR_text().
 *
 * For each line:
 *   - the leading white spaces (' ', '\t', '\n', '\r', '\v', '\f') are skipped;
 *   - at most lg characters are read, stopping before a '\n';
 *   - if the line is too long, it is cut after the last character of seps found at an index > 0
 *     (the separator is kept, even if it is a space). Otherwise, the line ends before the '\n',
 *     at the end of the text or after exactly lg characters (a longer word is cut).
 *
 * The trailing spaces of the lines are not removed.
 *
 * For example:
 * text_to_lines("Jean, Marc, Pierre, Louis, Marie-Christine-Petit", ", ;", 15) returns
 * {"Jean, Marc, ", "Pierre, Louis, ", "Marie-Christine", "-Petit"}.
 *
 * @param str   text to wrap
 * @param seps  characters after which a line can be cut
 * @param lg    max number of characters of a line (an empty vector is returned if lg <= 0)
 * @return      lines of the text
 */
inline std::vector<std::string> text_to_lines(const std::string& str, const std::string& seps, const int lg)
{
    static const std::string spaces = " \t\n\r\v\f";   // same set as SCR_is_space()
    std::vector<std::string> lines;
    if(lg <= 0)                                         // SCR_text() loops forever
        return lines;

    const size_t n = str.size();
    size_t pos = 0;
    while(true)
    {
        // skip the leading white spaces
        while(pos < n && spaces.find(str[pos]) != std::string::npos)
            pos++;
        if(pos >= n)
            break;

        // read at most lg chars (stop before '\n') and remember the last separator
        size_t i = 0, prev = 0;
        while(pos + i < n && str[pos + i] != '\n' && i < (size_t) lg)
        {
            if(seps.find(str[pos + i]) != std::string::npos)
                prev = i;
            i++;
        }

        // line too long: cut after the last separator (if any, at an index > 0)
        size_t len = (pos + i < n && i >= (size_t) lg && prev > 0) ? prev + 1 : i;
        lines.push_back(str.substr(pos, len));
        pos += len;
    }
    return lines;
}

/**
 * Wraps a text (by inserting '\n') to limit each line to lg characters (see text_to_lines()).
 * A line is cut after a space or one of the characters ";,*+-/)".
 * If the text already contains a '\n', it is returned unchanged.
 *
 * For example:
 * wrap_text("AAAA+BBBB+CCCC", 6) returns "AAAA+\nBBBB+\nCCCC".
 *
 * @param str   text to wrap
 * @param lg    max number of characters of a line
 * @return      wrapped text
 */
inline std::string wrap_text(const std::string& str, const int lg)
{
    if(str.find('\n') != std::string::npos)
        return str;
    return join(text_to_lines(str, ";,*+-/) ", lg), "\n");
}

/**
 *  Formats a double value with std::snprintf() and a format containing a width
 *  and a precision given as arguments ('*'), e.g. "%*.*lf".
 *
 *  @param [in]         const char* fmt         printf format for one double, with '*' for
 *                                              the width and the precision
 *  @param [in]         int         width       minimum width (0 = no padding)
 *  @param [in]         int         precision   precision (< 0 = default precision of fmt)
 *  @param [in]         double      value       value to format
 *  @return std::string formatted value
 */
inline std::string printf_double(const char* fmt, int width, int precision, double value)
{
    int n = std::snprintf(nullptr, 0, fmt, width, precision, value);
    if(n <= 0)
        return "";
    std::string res(n, '\0');
    std::snprintf(res.data(), res.size() + 1, fmt, width, precision, value);
    return res;
}

/**
 *  Formats a double value on exactly size characters.
 *  Same behaviour as the scr4 function SCR_fmt_dbl() (see http://xon.be/scr4/libs1/libs1167.htm):
 *
 *    - if value <= -1.0e37 (IODE_NAN): "--"
 *    - if nb_decimals < 0 or |value| > 1e20: format "%<size>.<min(8, size)>lg"
 *    - otherwise: format "%<size>.<nb_decimals>lf". If the result is longer than size,
 *      the trailing '0' (if nb_decimals > 0) and then the trailing '.' are removed.
 *      If it is still too long, format "%lg"
 *    - if the result is still longer than size: format "%<size>.<size - 8>le" if size >= 8,
 *      otherwise format "%lg" and, if still too long, size '*'
 *    - finally, the result is padded with spaces (or truncated) to size characters
 *
 *  @param [in]         double      value          input real value
 *  @param [in]         int         size           length of the result (a negative value is replaced by 0)
 *  @param [in]         int         nb_decimals    number of decimal places (< 0 = free format)
 *  @return std::string formatted value on size characters
 */
inline std::string format_double_fixed_width(double value, int size, int nb_decimals)
{
    size = std::max(size, 0);
    std::string res;

    if(!IODE_IS_A_NUMBER(value))
        res = "--";
    else
    {
        if(value > 1e20 || value < -1e20 || nb_decimals < 0)
            res = printf_double("%*.*lg", size, std::min(8, size), value);
        else
        {
            res = printf_double("%*.*lf", size, nb_decimals, value);
            if((int) res.size() > size)
            {
                if(nb_decimals > 0)
                    while((int) res.size() > size && res.back() == '0')
                        res.pop_back();
                if((int) res.size() > size && res.back() == '.')
                    res.pop_back();
                if((int) res.size() > size)
                    res = printf_double("%*.*lg", 0, -1, value);
            }
        }

        if((int) res.size() > size)
        {
            if(size >= 8)
                res = printf_double("%*.*le", size, size - 8, value);
            else
            {
                res = printf_double("%*.*lg", 0, -1, value);
                if((int) res.size() > size)
                    res = std::string(size, '*');
            }
        }
    }

    // pads with spaces or truncates to size characters (same as SCR_pad())
    res.resize(size, ' ');
    return res;
}

/**
 *  Formats a double value on at most lg characters and removes the spaces.
 *  See format_double_fixed_width() for the format rules.
 *
 *  @param [in]         double      value          input real value
 *  @param [in]         int         lg             max result string length
 *  @param [in]         int         nb_decimals    number of decimal places (< 0 = free format)
 *  @return std::string formatted value or "-.-" if value is IODE_NAN
 */
inline std::string format_double_value(double value, int lg, int nb_decimals)
{
    if(!IODE_IS_A_NUMBER(value))
        return "-.-";

    std::string res = format_double_fixed_width(value, lg, nb_decimals);
    // removes the spaces (same as SCR_sqz())
    res.erase(std::remove(res.begin(), res.end(), ' '), res.end());
    return res;
}

/**
 * @brief Formats an integer according to a mask. Same behaviour as the scr4 function SCR_fmt_long().
 *
 * The result has the same length as mask. From right to left, each character '9', 'X', 'x' or '0' of
 * mask is replaced by the next digit of value. When there are no digits left, '9', 'X' and 'x' are
 * replaced by ' ' and '0' by '0'. The other characters of mask are kept. The digits that do not fit
 * in mask are lost (no error).
 *
 * For example:
 * format_long(123456, "9990-00-00") returns "  12-34-56"
 * format_long(123456, "TVA : 000-000-000") returns "TVA : 000-123-456"
 * format_long(123456, "999") returns "456"
 *
 * @param value  value to format. A negative value is converted to unsigned long, as in scr4: its digits
 *               (4294967295 for -1 on Windows) depend on the size of a long
 * @param mask   format of the result
 * @return       formatted value
 */
inline std::string format_long(const long value, const std::string& mask)
{
    std::string digits = std::to_string((unsigned long) value);
    std::string res = mask;
    for(auto it = res.rbegin(); it != res.rend(); ++it)
    {
        if(*it != '9' && *it != 'x' && *it != 'X' && *it != '0')
            continue;
        if(!digits.empty())
        {
            *it = digits.back();
            digits.pop_back();
        }
        else if(*it != '0')
            *it = ' ';
    }
    return res;
}

/**
 * @brief Returns the current local date as a long (YYYYMMDD).
 * Same behaviour as the scr4 function SCR_current_date().
 *
 * For example: 20261125 for November 25, 2026.
 *
 * @return  current local date (YYYYMMDD) or 0 if the local date cannot be computed
 */
inline long current_date_to_long()
{
    std::time_t now = std::time(nullptr);
    std::tm tm_now{};
    // localtime_s / localtime_r: thread-safe versions of std::localtime
#ifdef _MSC_VER
    if(localtime_s(&tm_now, &now) != 0)
        return 0L;
#else
    if(localtime_r(&now, &tm_now) == nullptr)
        return 0L;
#endif
    return 10000L * (1900L + tm_now.tm_year) + 100L * (tm_now.tm_mon + 1L) + tm_now.tm_mday;
}

/**
 * @brief Formats a date stored as a long (YYYYMMDD) according to the format fmt.
 * Same behaviour as the scr4 function SCR_long_to_fdate().
 *
 * In fmt, only the letters Y, M and D (upper or lower case) are interpreted:
 *   - the Y's are replaced by the last digits of the year (4 Y's at most: the year is
 *     formatted on 4 digits and n Y's give its n last digits);
 *   - the first 2 M's are replaced by the 2 digits of the month;
 *   - the first 2 D's are replaced by the 2 digits of the day.
 * The extra Y's (beyond the 4th), M's and D's (beyond the 2nd) and all the other characters
 * are kept as is. The order of the letters in fmt does not matter.
 *
 * For example:
 * long_to_date(19901231, "dd/mm/yy") returns "31/12/90"
 * long_to_date(19901231, "YYYY-MM-DD") returns "1990-12-31"
 * long_to_date(19901231) returns "31/12/1990"
 *
 * @param date  date as a long (YYYYMMDD), e.g. 19901231. Must be strictly positive.
 * @param fmt   format of the result (default "DD/MM/YYYY")
 * @return      formatted date
 * @throw       std::invalid_argument if date is zero or negative
 *              (SCR_long_to_fdate() accepts them and formats them as "00/00/0000" or with '-' signs)
 */
inline std::string long_to_date(const long date, const std::string& fmt = "DD/MM/YYYY")
{
    if(date <= 0)
        throw std::invalid_argument("Argument 'date' cannot be zero or negative. Got " + std::to_string(date));

    // formats a positive value on (at least) width chars, padded with zeros (same as printf("%0<width>ld"))
    auto zero_pad = [](const long value, const size_t width) -> std::string
    {
        std::string digits = std::to_string(value);
        if(digits.size() < width)
            digits.insert(0, width - digits.size(), '0');
        return digits;
    };

    // year on (at least) 4 digits, month and day on 2 digits
    const std::string yy = zero_pad(date / 10000L, 4);
    const std::string mm = zero_pad((date % 10000L) / 100L, 2);
    const std::string dd = zero_pad(date % 100L, 2);

    // n Y's in fmt (max 4) => the last n digits of the (4 digits) year
    int nby = (int) std::count_if(fmt.begin(), fmt.end(), [](char c) { return c == 'Y' || c == 'y'; });
    nby = std::min(4, nby);
    const size_t first_year_digit = 4 - nby;

    std::string res = fmt;
    int y = 0, m = 0, d = 0;
    for(char& c : res)
    {
        switch(c)
        {
            case 'Y': case 'y':
                if(y < nby) c = yy[first_year_digit + y++];
                break;
            case 'M': case 'm':
                if(m < 2) c = mm[m++];
                break;
            case 'D': case 'd':
                if(d < 2) c = dd[d++];
                break;
            default:
                break;
        }
    }
    return res;
}

/**
 * @brief Converts a date given as a string in the format fmt into a long (YYYYMMDD).
 * Same behaviour as the scr4 function SCR_fdate_to_long().
 *
 * Rules:
 *   - returns 0 if str is empty or if str and fmt do not have the same length;
 *   - only the letters Y, M and D (upper or lower case) of fmt are interpreted, anywhere in fmt:
 *     the characters of str at the positions of the Y's (M's, D's) of fmt, put end to end,
 *     give the year (month, day). They are converted like atol(): leading spaces and a sign
 *     are accepted, the conversion stops at the first non digit character ("1a" -> 1);
 *   - returns 0 if the year, the month and the day are all 0 (e.g. "00-00-0000" or "ab-cd-efgh");
 *   - the missing or zero parts are taken from current_date:
 *       - year: a year on exactly 2 characters is in 2000-2074 if < 75 (SCR_Y2K_PIVOT),
 *         in 1975-1999 otherwise. If the year is 0 or negative (or there is no Y in fmt): 2000
 *         if the year has less than 4 characters, the year of current_date otherwise;
 *       - month: a month > 12 becomes 12. If the month is 0 or negative (or there is no M in
 *         fmt), the month of current_date;
 *       - day: if the day is 0 or negative, the day of current_date, or 1 if there is no D in fmt;
 *   - the day is then limited to the number of days of the month ("31-02-2023" -> 20230228).
 *
 * For example:
 * date_to_long("18-06-2024", "dd-mm-yyyy") returns 20240618
 * date_to_long("02-21-91", "mm-dd-yy") returns 19910221
 * date_to_long("06/2024", "mm/yyyy") returns 20240601
 *
 * @param str           date to convert, e.g. "18-06-2024"
 * @param fmt           format of str, e.g. "dd-mm-yyyy"
 * @param current_date  date (YYYYMMDD) giving the missing parts (default: today)
 * @return              date as a long (YYYYMMDD) or 0 (empty or invalid str, see above)
 * @throw               std::invalid_argument if the month must be taken from current_date and
 *                      current_date is not a valid date (SCR_fdate_to_long() reads out of an array)
 *
 * Differences with SCR_fdate_to_long(): no buffer overflow if fmt contains more than 9 Y's
 * or more than 4 M's or D's; the current date can be given (for the tests).
 */
inline long date_to_long(const std::string& str, const std::string& fmt,
                         const long current_date = current_date_to_long())
{
    constexpr long y2k_pivot = 75;      // default value of the scr4 global SCR_Y2K_PIVOT

    if(str.empty() || str.size() != fmt.size())
        return 0L;

    std::string by, bm, bd;
    for(size_t i = 0; i < fmt.size(); i++)
    {
        switch(fmt[i])
        {
            case 'Y': case 'y': by += str[i]; break;
            case 'M': case 'm': bm += str[i]; break;
            case 'D': case 'd': bd += str[i]; break;
            default: break;
        }
    }

    // same conversion as atol(): leading spaces, optional sign, digits up to the first non digit
    auto to_long = [](const std::string& s) -> long { return std::strtol(s.c_str(), nullptr, 10); };
    long y = to_long(by);
    long m = to_long(bm);
    long d = to_long(bd);
    if(y == 0 && m == 0 && d == 0)
        return 0L;

    long year = current_date / 10000L;
    long month = (current_date % 10000L) / 100L;
    long day = current_date % 100L;

    if(y > 0)
    {
        if(by.size() == 2)
            y += (y < y2k_pivot) ? 2000L : 1900L;
        year = y;
    }
    else if(by.size() < 4)
        year = 2000L;

    if(m > 0)
        month = std::min(m, 12L);

    if(d <= 0)
        d = bd.empty() ? 1L : day;

    // the month comes from current_date and current_date is invalid (e.g. 0)
    if(month < 1 || month > 12)
        throw std::invalid_argument("Argument 'current_date' is not a valid date (YYYYMMDD). Got " +
                                    std::to_string(current_date));

    static const long days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap_year = (year % 400L == 0L) || (year % 4L == 0L && year % 100L != 0L);
    long max_day = (month == 2 && leap_year) ? 29L : days_in_month[month - 1];
    day = std::min(d, max_day);

    return year * 10000L + month * 100L + day;
}

/**
 * @brief Returns the current local time as a long (HHMMSS).
 * Same behaviour as the scr4 function SCR_current_time().
 *
 * For example: 143005 for 14:30:05.
 *
 * @return  current local time (HHMMSS) or 0 if the local time cannot be computed
 */
inline long current_time_to_long()
{
    std::time_t now = std::time(nullptr);
    std::tm tm_now{};
    // localtime_s / localtime_r: thread-safe versions of std::localtime
#ifdef _MSC_VER
    if(localtime_s(&tm_now, &now) != 0)
        return 0L;
#else
    if(localtime_r(&now, &tm_now) == nullptr)
        return 0L;
#endif
    return 10000L * tm_now.tm_hour + 100L * tm_now.tm_min + tm_now.tm_sec;
}

/**
 * @brief Formats a time stored as a long (HHMMSS) according to the format fmt.
 * Same behaviour as the scr4 function SCR_long_to_ftime().
 *
 * In fmt, only the letters H, M and S (upper or lower case) are interpreted, anywhere in fmt:
 *   - the first 2 H's are replaced by the 2 digits of the hours;
 *   - the first 2 M's are replaced by the 2 digits of the minutes;
 *   - the first 2 S's are replaced by the 2 digits of the seconds.
 * The extra H's, M's and S's (beyond the 2nd) and all the other characters are kept as is.
 * The order of the letters in fmt does not matter. The result has the same length as fmt.
 *
 * For example:
 * long_to_time(235902, "hh:mm(ss)") returns "23:59(02)"
 * long_to_time(243000, "hhH.mm") returns "24H.30"
 * long_to_time(3014, "hhhh:mm") returns "00hh:30"
 * long_to_time(235902) returns "23:59"
 *
 * @param time  time as a long (HHMMSS), e.g. 235902. Must be zero or positive.
 *              If hours >= 100, only their first 2 digits are used.
 * @param fmt   format of the result (default "HH:MM")
 * @return      formatted time
 * @throw       std::invalid_argument if time is negative
 *              (SCR_long_to_ftime() formats it with '-' signs)
 */
inline std::string long_to_time(const long time, const std::string& fmt = "HH:MM")
{
    if(time < 0)
        throw std::invalid_argument("Argument 'time' cannot be negative. Got " + std::to_string(time));

    // formats a positive value on (at least) 2 chars, padded with zeros (same as printf("%02ld"))
    auto zero_pad = [](const long value) -> std::string
    {
        std::string digits = std::to_string(value);
        if(digits.size() < 2)
            digits.insert(0, 2 - digits.size(), '0');
        return digits;
    };

    const std::string hh = zero_pad(time / 10000L);
    const std::string mm = zero_pad((time % 10000L) / 100L);
    const std::string ss = zero_pad(time % 100L);

    std::string res = fmt;
    int h = 0, m = 0, s = 0;
    for(char& c : res)
    {
        switch(c)
        {
            case 'H': case 'h':
                if(h < 2) c = hh[h++];
                break;
            case 'M': case 'm':
                if(m < 2) c = mm[m++];
                break;
            case 'S': case 's':
                if(s < 2) c = ss[s++];
                break;
            default:
                break;
        }
    }
    return res;
}

/**
 * @brief Returns the number of the week of a date (YYYYMMDD).
 * Same behaviour as the scr4 function DT_week_number(). It is NOT exactly the ISO-8601 week number.
 *
 * Rules:
 *   - the weeks go from Monday to Sunday;
 *   - if January 1 is a Monday to Thursday, it is in week 1;
 *   - if January 1 is a Friday to Sunday, the first days of the year (up to the first Sunday)
 *     are in week 0 (ISO-8601: week 52 or 53 of the previous year);
 *   - the last days of December can be in week 53 (ISO-8601: possibly week 1 of the next year).
 *
 * For example:
 * week_number(20260101) returns 1 (Thursday)
 * week_number(20270101) returns 0 (Friday)
 * week_number(20261231) returns 53
 *
 * @param date  date as a long (YYYYMMDD), e.g. 20261214
 * @return      week number (0 to 53)
 * @throw       std::invalid_argument if the month or the day of date is invalid
 *
 * Differences with DT_week_number(): same results from 1900 to 2099. DT_week_number() uses
 * the Julian leap year rule (one leap year every 4 years) from 1900 on, and is wrong after 2099
 * and before 1900; it gives a meaningless value for an invalid date instead of an exception.
 */
inline int week_number(const long date)
{
    const long year = date / 10000L;
    const long month = (date % 10000L) / 100L;
    const long day = date % 100L;
    if(month < 1 || month > 12 || day < 1 || day > 31)
        throw std::invalid_argument("Argument 'date' is not a valid date (YYYYMMDD). Got " + std::to_string(date));

    const bool leap_year = (year % 400L == 0L) || (year % 4L == 0L && year % 100L != 0L);
    static const long days_before_month[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    // jday = day of the year (1 = January 1)
    long jday = days_before_month[month - 1] + day;
    if(leap_year && month > 2)
        jday++;

    // wday1 = day of the week of January 1 (1 = Monday ... 7 = Sunday)
    // (Gregorian calendar, see the algorithm days_from_civil() of Howard Hinnant)
    const long y = year - 1;        // January 1 is in the year (y + 1) counted from March 1 of y
    const long era = (y >= 0 ? y : y - 399) / 400;
    const long yoe = y - era * 400;
    const long doy = 306;           // January 1 is the day 306 of the year counted from March 1
    const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long days = era * 146097 + doe - 719468;   // days since 1970-01-01 (a Thursday)
    const long wday1 = ((days % 7) + 7 + 3) % 7 + 1;

    long week = (jday + wday1 - 2) / 7;
    if(wday1 <= 4)
        week++;
    return (int) week;
}

/**
 * @brief trim leading and trailing whitespace of a string
 * 
 * @param str 
 * @return std::string 
 */
inline std::string trim(const std::string& str) 
{
    auto start = str.find_first_not_of(" \t\n\r\f\v");
    auto end = str.find_last_not_of(" \t\n\r\f\v");

    // String is all whitespace
    if (start == std::string::npos || end == std::string::npos)
        return "";

    return str.substr(start, end - start + 1);
}

/**
 *  Creates a new vector of strings as the union of 2 vectors of strings: the elements of v1
 *  followed by the elements of v2, without duplicates.
 *  ["A", "B", "C"] + ["C", "D"] => ["A", "B", "C", "D"]
 *
 *  @param [in] v1  const std::vector<std::string>&     first vector of strings
 *  @param [in] v2  const std::vector<std::string>&     second vector of strings
 *  @return         std::vector<std::string>            v1 + v2
 */
inline std::vector<std::string> vector_union(const std::vector<std::string>& v1,
    const std::vector<std::string>& v2)
{
    std::vector<std::string> res;
    std::unordered_set<std::string> already_added;
    for(const std::vector<std::string>* v : {&v1, &v2})
        std::copy_if(v->begin(), v->end(), std::back_inserter(res),
            [&already_added](const std::string& s) { return already_added.insert(s).second; });
    return res;
}

/**
 *  Creates a new vector of strings as the intersection of 2 vectors of strings: the elements
 *  of v1 also present in v2, without duplicates.
 *  ["A", "B", "C"] * ["C", "D"] => ["C"]
 *
 *  @param [in] v1  const std::vector<std::string>&     first vector of strings
 *  @param [in] v2  const std::vector<std::string>&     second vector of strings
 *  @return         std::vector<std::string>            v1 * v2
 */
inline std::vector<std::string> vector_intersection(const std::vector<std::string>& v1,
    const std::vector<std::string>& v2)
{
    std::vector<std::string> res;
    const std::unordered_set<std::string> set_v2(v2.begin(), v2.end());
    std::unordered_set<std::string> already_added;
    std::copy_if(v1.begin(), v1.end(), std::back_inserter(res),
        [&set_v2, &already_added](const std::string& s)
        { return set_v2.contains(s) && already_added.insert(s).second; });
    return res;
}

/**
 *  Creates a new vector of strings as the difference of 2 vectors of strings: the elements
 *  of v1 not present in v2 (duplicates of v1 are kept).
 *  ["A", "B", "C"] - ["C", "D"] => ["A", "B"]
 *
 *  @param [in] v1  const std::vector<std::string>&     first vector of strings
 *  @param [in] v2  const std::vector<std::string>&     second vector of strings
 *  @return         std::vector<std::string>            v1 - v2
 */
inline std::vector<std::string> vector_difference(const std::vector<std::string>& v1,
    const std::vector<std::string>& v2)
{
    std::vector<std::string> res;
    const std::unordered_set<std::string> set_v2(v2.begin(), v2.end());
    std::copy_if(v1.begin(), v1.end(), std::back_inserter(res),
        [&set_v2](const std::string& s) { return !set_v2.contains(s); });
    return res;
}

/**
 *  Creates a new vector of strings as the product of 2 vectors of strings: each element
 *  of v1 concatenated with each element of v2.
 *  ["A", "B"] x ["C", "D"] => ["AC", "AD", "BC", "BD"]
 *
 *  @param [in] v1  const std::vector<std::string>&     first vector of strings
 *  @param [in] v2  const std::vector<std::string>&     second vector of strings
 *  @return         std::vector<std::string>            v1 x v2
 */
inline std::vector<std::string> vector_product(const std::vector<std::string>& v1,
    const std::vector<std::string>& v2)
{
    std::vector<std::string> res;
    res.reserve(v1.size() * v2.size());
    for(const std::string& s1 : v1)
        for(const std::string& s2 : v2)
            res.push_back(s1 + s2);
    return res;
}

/**
 *  Compute position of character ch in char* array.
 */
inline int get_pos_in_char_array(char* str, int ch)
{
    if(str == 0) 
        return -1;

    for(int i = 0 ; str[i] != 0 ; i++)
        if(str[i] == ch) 
            return(i);
    
    return -1;
}

/**
 * @brief Combines a hash value with a new value using bitwise XOR and shifts.
 * 
 * @tparam T The type of the value to be combined with the hash.
 * @param seed The current hash value to be combined with the new value.
 * @param value The new value to be combined with the hash.
 */
template <typename T>
inline void hash_combine(std::size_t& seed, const T& value) 
{
    std::hash<T> hasher;
    seed ^= hasher(value) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
}

/**
 * Checks if name follows the IODE naming rules for the given type of IODE objects. 
 * Same rule as the regex [<letters>_][<letters>0-9_#]{0,K_MAX_NAME-1} 
 * where <letters> is:
 *   - A-Za-z for Comments (and generic objects)
 *   - a-z for Scalars
 *   - A-Z for the other types
 * 
 * NOTE: Don't use std::regex as it may be rather slow when called many times
 * 
 * @param name  std::string_view  name to check
 * @param type  int               IODE type (COMMENTS, SCALARS, VARIABLES, ...)
 * @return      bool              true if name is a valid name for the given type
 */
inline bool is_valid_iode_name(const std::string_view name, const int type)
{
    if(name.empty() || name.size() > K_MAX_NAME) 
        return false;

    const bool allow_lower = (type == COMMENTS || type == OBJECTS || type == SCALARS);
    const bool allow_upper = (type != SCALARS);

    for(size_t i = 0; i < name.size(); i++)
    {
        const unsigned char ch = (unsigned char) name[i];
        if(allow_lower && ch >= 'a' && ch <= 'z')
            continue;
        if(allow_upper && ch >= 'A' && ch <= 'Z')
            continue;
        if(ch == '_')
            continue;
        // digits and '#' are not allowed as first character
        if(i > 0 && ((ch >= '0' && ch <= '9') || ch == '#'))
            continue;
        return false;
    }

    return true;
}

// NOTE: Don't use std::regex as it may be rather slow when is_coefficient() is called 
// many times
inline bool is_coefficient(const std::string_view name)
{
    return is_valid_iode_name(name, SCALARS);
}

/**
 * Checks if name follows the IODE naming rules for the given type of IODE objects. 
 * Same rule as the regex [<letters>_][<letters>0-9_#]{0,K_MAX_NAME-1} 
 * where <letters> is:
 *   - A-Za-z for Comments (and generic objects)
 *   - a-z for Scalars
 *   - A-Z for the other types
 * 
 * Throw an error if the name is not valid.
 * 
 * NOTE: Don't use std::regex as it may be rather slow when called many times
 * 
 * @param name  std::string     name to check
 * @param type  int             IODE type (COMMENTS, SCALARS, VARIABLES, ...)
 */
inline void check_name(const std::string& name, const int type)
{
    // fast path: valid name -> no string allocation and no std::regex
    if(is_valid_iode_name(name, type))
        return;

    // error messages are only built when the name is invalid
    std::string msg = "name \"" + name + "\" as " + v_iode_types[type];

    if(name.empty()) 
        throw std::invalid_argument("Cannot accept " + msg + ": Empty name");

    if(name.size() > K_MAX_NAME) 
        throw std::invalid_argument("Cannot accept " + msg + ": " + 
        "Iode names cannot exceed " + std::to_string(K_MAX_NAME) + " characters. " + name + 
        " = " + std::to_string(name.size()) + " characters");

    std::string string_case;
    switch(type)
    {
        case COMMENTS:
        case OBJECTS:
            string_case = "capital or lowercase";
            break;
        case SCALARS:
            string_case = "lowercase";
            break;
        default:
            string_case = "capital";
            break;
    }
    throw std::invalid_argument("Cannot accept " + msg + ": " + 
        v_iode_types[type] + " name must only contains " + string_case + " letters, digits and underscore");
}

inline bool has_extension(const std::string& filepath)
{
    if(filepath.empty())
        return false;

    std::filesystem::path p_filepath(filepath);
    return p_filepath.has_extension();
}

inline std::string get_file_extension(const std::string& filepath)
{
    if(filepath.empty())
        throw std::invalid_argument("Empty filepath");

    std::string ext; 
    std::filesystem::path p_filepath(filepath);
    if(p_filepath.has_extension())
        ext = p_filepath.extension().string();
    // to lower case to avoid issues with upper case extensions (e.g. .VAR instead of .var)
    ext = to_lower(ext);
    return ext; 
}

inline std::string add_file_extension(const std::string& filepath, const std::string& ext)
{
    if(filepath.empty())
        throw std::invalid_argument("Empty filepath");

    if(filepath.length() > 511)
        throw std::invalid_argument("Filepath too long (> 511 characters)");

    // If filepath already has an extension, return it as is. 
    // Otherwise, add the extension
    std::filesystem::path p_filepath(filepath);
    if(!p_filepath.has_extension())
        p_filepath = p_filepath.replace_extension(ext);

    return p_filepath.string();
}

/**
 * @brief Replaces the extension of a file name, or adds it if there is none.
 *        Same behaviour as the scr4 function SCR_change_ext().
 *
 * The extension is the text from the last '.' found after the last '/', '\', ':' or '!'. Unlike
 * with std::filesystem::path::replace_extension(), a name starting with a '.' is an extension
 * (".rep" -> ".a2m"), and the characters ':', '!' and '\' are separators on every platform.
 *
 * For example:
 * change_file_extension("test.idx", ".dat"), change_file_extension("test.", ".dat") and
 * change_file_extension("test", ".dat") return "test.dat"
 * change_file_extension("dir.1/test", ".dat") returns "dir.1/test.dat"
 * change_file_extension("test.dat", "") returns "test"
 *
 * Difference with scr4: ext may start with its '.' (as for add_file_extension()).
 *
 * @param filepath  file name
 * @param ext       new extension, with or without the '.', or "" to remove the extension
 * @return          file name with the new extension
 */
inline std::string change_file_extension(const std::string& filepath, const std::string& ext)
{
    std::string res = filepath;
    const size_t pos = res.find_last_of(":!.\\/");
    if(pos != std::string::npos && res[pos] == '.')
        res.erase(pos);
    if(!ext.empty())
        res += (ext[0] == '.') ? ext : "." + ext;
    return res;
}

/**
 * Reads the whole content of a file in binary mode (no CR/LF translation).
 *
 * @param [in]  filepath  file name
 * @param [out] content   content of the file
 * @return                0, -1 if the file cannot be opened, -3 if it cannot be read
 */
inline int read_binary_file(const std::string& filepath, std::string& content)
{
    content.clear();
    std::ifstream in(filepath, std::ios::binary);
    if(!in)
        return -1;
    char buf[8192];
    while(in.read(buf, sizeof(buf)) || in.gcount() > 0)
        content.append(buf, (size_t) in.gcount());
    return in.bad() ? -3 : 0;
}

/**
 * @brief Appends the content of a file to another file (binary copy), created if it does not exist.
 *        Same behaviour as the scr4 function SCR_append_file().
 *
 * Differences with scr4:
 *   - if filein and fileout are the same file, its content is doubled (SCR_append_file() may read
 *     again what it has just written);
 *   - fileout is not created if filein cannot be read.
 *
 * @param filein   file to read
 * @param fileout  file to extend
 * @return         0 on success, -1 if filein cannot be opened, -2 if fileout cannot be opened,
 *                 -3 on a read error, -4 on a write error
 */
inline int append_file(const std::string& filein, const std::string& fileout)
{
    std::string content;
    int rc = read_binary_file(filein, content);
    if(rc != 0)
        return rc;

    std::ofstream out(fileout, std::ios::binary | std::ios::app);
    if(!out)
        return -2;
    out.write(content.data(), (std::streamsize) content.size());
    out.close();
    return out ? 0 : -4;
}

/**
 * @brief Converts an OEM or ANSI file to UTF-8 (binary copy: the ends of line are not changed).
 *        Same behaviour as the scr4 function SCR_ConvertToUTF8(). See oem_ansi_to_utf8()
 *        (api/utils/oem_text.h) for the conversion tables and their limits.
 *
 * Differences with scr4:
 *   - filein and fileout may be the same file (SCR_ConvertToUTF8() emptied it);
 *   - the read and write errors are reported (codes -3 and -4);
 *   - the ANSI character 149 gives a valid UTF-8 character;
 *   - the null characters are kept (removed by scr4);
 *   - no standard input or output (NULL file names in scr4).
 *
 * @param filein     file to convert
 * @param fileout    converted file (overwritten)
 * @param from_ansi  true if filein is an ANSI file, false if it is an OEM file
 * @param add_bom    true to start fileout with the UTF-8 byte order mark (EF BB BF)
 * @return           0 on success, -1 if filein cannot be opened, -2 if fileout cannot be created,
 *                   -3 on a read error, -4 on a write error
 */
inline int convert_file_to_utf8(const std::string& filein, const std::string& fileout,
                                const bool from_ansi, const bool add_bom = true)
{
    std::string content;
    int rc = read_binary_file(filein, content);
    if(rc != 0)
        return rc;

    std::ofstream out(fileout, std::ios::binary);
    if(!out)
        return -2;
    const std::string utf8 = (add_bom ? "\xEF\xBB\xBF" : "") + oem_ansi_to_utf8(content, from_ansi);
    out.write(utf8.data(), (std::streamsize) utf8.size());
    out.close();
    return out ? 0 : -4;
}

/**
 * @brief Returns the absolute path of a file name, with the components "." and ".." removed.
 *        Same behaviour as the scr4 function SCR_fullpath().
 *
 * Rules (Windows):
 *   - a name starting with "\\" (UNC path, more than 2 chars) is returned unchanged;
 *   - the drive is given by the prefix "x:" of the name (removed), otherwise the current drive;
 *   - the result starts with the drive letter in LOWERCASE followed by ":\";
 *   - the name and the current directory of the drive are split on '\' and '/' (empty
 *     components skipped); if the name starts with a separator, the current directory is
 *     ignored; "." is skipped and any component starting with ".." (e.g. "..x") removes the
 *     last component (if any);
 *   - the components are joined with '\'.
 * On Linux, the result starts with '/' and the components are joined with '/'.
 *
 * Example (current directory "C:\usr\iode"):
 *   "fun.var" -> "c:\usr\iode\fun.var", "../data/./fun.var" -> "c:\usr\data\fun.var",
 *   "\tmp\a.var" -> "c:\tmp\a.var", "d:a.var" -> "d:\<cwd of d:>\a.var".
 *
 * Differences with SCR_fullpath():
 *   - an empty string is returned if the drive is not a letter A-Z or does not exist
 *     (scr4 called _getdcwd() with an invalid drive number, which fails an assertion of the
 *     debug C runtime);
 *   - on Linux, no limit on the length of the current directory (scr4: 78 chars).
 *
 * @param name  file name (relative or absolute)
 * @return std::string  absolute path, or an empty string if the current directory of the
 *                      drive cannot be read (scr4 returned NULL)
 */
inline std::string full_path(const std::string& name)
{
#ifdef _MSC_VER
    const std::string dirch = "\\";
    if(name.size() > 2 && name[0] == '\\' && name[1] == '\\')
        return name;

    int drive;
    std::string rel_name = name;
    if(name.size() < 2 || name[1] != ':')
        drive = _getdrive();
    else
    {
        drive = std::toupper((unsigned char) name[0]) - 'A' + 1;
        rel_name = name.substr(2);
    }
    if(drive < 1 || drive > 26)
        return "";
    // _getdcwd() on a drive that does not exist fails an assertion of the debug C runtime
    if((_getdrives() & (1UL << (drive - 1))) == 0)
        return "";

    char cdir[512];
    if(_getdcwd(drive, cdir, 512) == nullptr)
        return "";
    // skip "x:" of the current directory
    std::string cwd = (std::strlen(cdir) >= 2) ? std::string(cdir + 2) : std::string();
    std::string res = std::string(1, (char) ('a' + drive - 1)) + ":" + dirch;
#else
    const std::string dirch = "/";
    std::string rel_name = name;
    std::error_code ec;
    std::string cwd = std::filesystem::current_path(ec).string();
    if(ec)
        return "";
    std::string res = dirch;
#endif

    std::vector<std::string> components;
    if(rel_name.empty() || (rel_name[0] != '/' && rel_name[0] != '\\'))
        components = split_skip_empty(cwd, "\\/");

    for(const std::string& comp : split_skip_empty(rel_name, "\\/"))
    {
        if(comp == ".")
            continue;
        if(comp.compare(0, 2, "..") == 0)
        {
            if(!components.empty())
                components.pop_back();
            continue;
        }
        components.push_back(comp);
    }

    res += join(components, dirch);
    return res;
}

// zlib functions (copy of zlib 1.1.2 compiled as the target legacy_zlib, see legacy/zlib/s_gzlib.h)
extern "C" int compress2(unsigned char* dest, unsigned long* destLen,
                         const unsigned char* source, unsigned long sourceLen, int level);
extern "C" int uncompress(unsigned char* dest, unsigned long* destLen,
                          const unsigned char* source, unsigned long sourceLen);

/**
 * @brief Compresses a buffer with zlib, in the format of the compressed IODE binary files.
 *        Same behaviour as the scr4 function GzipEncodeStr().
 *
 * The result contains:
 *   - the length of the input buffer, stored on sizeof(long) bytes (4 on Windows, 8 on 64-bit
 *     Linux), in the byte order of the machine;
 *   - the zlib stream given by compress2(..., level).
 * The bytes are the same as the ones written by GzipEncodeStr() (same zlib, same level: the
 * scr4 global SCR_GZIP_LEVEL is 8 and is never modified).
 * The format must not change: the existing compressed IODE files contain it.
 *
 * Example: compress_buffer(data, 1000) -> {1000 on sizeof(long) bytes} + {zlib stream}
 *
 * Differences with GzipEncodeStr():
 *   - returns a std::vector instead of a buffer allocated with SCR_malloc();
 *   - throws instead of returning the zlib error code (with a NULL output buffer).
 *
 * @param data   pointer to the buffer to compress (may contain '\0')
 * @param len    length of the buffer
 * @param level  zlib compression level (1-9)
 * @return std::vector<unsigned char>  header + compressed data
 * @throw std::invalid_argument if data is null with len > 0, or if len does not fit in a long
 * @throw std::runtime_error if zlib fails
 */
inline std::vector<unsigned char> compress_buffer(const void* data, const size_t len, const int level = 8)
{
    if(data == nullptr && len > 0)
        throw std::invalid_argument("compress_buffer: null buffer");
    if(len > (size_t) LONG_MAX)
        throw std::invalid_argument("compress_buffer: buffer too large (" + std::to_string(len) + " bytes)");

    // same output size as GzipEncodeStr() (zlib requires at least len + 0.1% + 12 bytes)
    unsigned long dest_len = (unsigned long) (14 + len * 1.1);
    std::vector<unsigned char> out(sizeof(long) + dest_len);
    int rc = compress2(out.data() + sizeof(long), &dest_len, (const unsigned char*) data,
                       (unsigned long) len, level);
    if(rc != 0)
        throw std::runtime_error("compress_buffer: compression failed (zlib error " + std::to_string(rc) + ")");

    long orig_len = (long) len;
    std::memcpy(out.data(), &orig_len, sizeof(long));
    out.resize(sizeof(long) + dest_len);
    return out;
}

/**
 * @brief Uncompresses a buffer created by compress_buffer() (or by the scr4 function
 *        GzipEncodeStr()), i.e. the format of the compressed IODE binary files.
 *        Same behaviour as the scr4 function GzipDecodeStr().
 *
 * The first sizeof(long) bytes give the length of the original data, the next bytes are the
 * zlib stream. The length of the result is the number of bytes actually uncompressed.
 *
 * Differences with GzipDecodeStr():
 *   - returns a std::vector instead of a buffer allocated with SCR_malloc();
 *   - throws instead of returning the zlib error code (GzipDecodeStr() freed the output buffer
 *     but did not set it to NULL);
 *   - throws if the buffer is shorter than the header or if the length in the header is
 *     negative (GzipDecodeStr() read out of the buffer or asked for a huge allocation).
 *
 * @param data  pointer to the compressed buffer (header + zlib stream)
 * @param len   length of the compressed buffer
 * @return std::vector<unsigned char>  uncompressed data
 * @throw std::invalid_argument if data is null, or the buffer is shorter than the header, or
 *        the length in the header is negative
 * @throw std::runtime_error if zlib fails (corrupted data, wrong length in the header)
 */
inline std::vector<unsigned char> uncompress_buffer(const void* data, const size_t len)
{
    if(data == nullptr)
        throw std::invalid_argument("uncompress_buffer: null buffer");
    if(len < sizeof(long))
        throw std::invalid_argument("uncompress_buffer: buffer shorter than its header (" +
                                    std::to_string(len) + " bytes)");

    long orig_len;
    std::memcpy(&orig_len, data, sizeof(long));
    if(orig_len < 0)
        throw std::invalid_argument("uncompress_buffer: negative length in the header (" +
                                    std::to_string(orig_len) + ")");

    // at least 1 byte so that the pointer given to zlib is never null
    std::vector<unsigned char> out(orig_len > 0 ? (size_t) orig_len : 1);
    unsigned long out_len = (unsigned long) orig_len;
    int rc = uncompress(out.data(), &out_len, (const unsigned char*) data + sizeof(long),
                        (unsigned long) (len - sizeof(long)));
    if(rc != 0)
        throw std::runtime_error("uncompress_buffer: uncompression failed (zlib error " + std::to_string(rc) + ")");

    out.resize(out_len);
    return out;
}

inline IodeFileType get_iode_file_type(const std::string& filepath)
{
    if (filepath.empty()) return FILE_ANY;

    std::filesystem::path p_filepath(filepath);
    if (std::filesystem::is_directory(p_filepath)) return DIRECTORY;
    if (!p_filepath.has_extension()) return FILE_ANY;

    std::string ext = p_filepath.extension().string();

    for(int i=0; i < v_file_types.size(); i++)
        for(const std::string& file_ext: v_file_types[i].v_ext)
            if(ext == file_ext)
                return (IodeFileType) i;

    return FILE_ANY;
}

inline int get_iode_type(const std::string& iode_type_as_string)
{
    for(int i=0; i < IODE_NB_TYPES; i++) 
        if(iode_type_as_string == v_iode_types[i]) 
            return i;
    return -1;
}

inline static std::filesystem::path check_file(const std::string& filepath, const std::string& caller_name, 
    const bool file_must_exist)
{
    std::filesystem::path p_filepath(filepath);

    // check if empty
    if (file_must_exist && filepath.empty()) 
        throw std::invalid_argument("Cannot run '" + caller_name + "'.\nEmpty filepath");

    // convert to absolute path
    if (p_filepath.is_relative()) p_filepath = std::filesystem::absolute(p_filepath);

    // check if parent directory exist
    std::filesystem::path p_directory = p_filepath.parent_path();
    if (!p_directory.empty())
    {
        if (!std::filesystem::exists(p_directory)) 
            throw std::invalid_argument("Cannot run '" + caller_name + "'.\n" + 
                    "Directory '" + p_directory.string() + "' in filepath '" + 
                    p_filepath.filename().string() + "' does not exist");
    }

    return p_filepath; 
}

inline std::string check_file_exists(const std::string& filepath, const std::string& caller_name)
{
    std::filesystem::path p_filepath = check_file(filepath, caller_name, true);
    // check if file exist
    if (!std::filesystem::exists(p_filepath)) 
        throw std::invalid_argument("Cannot run '" + caller_name + "'.\n" + 
                                    "The file '" + p_filepath.string() + "' does not exist");
    return p_filepath.string();
}

inline std::string check_filepath(const std::string& filepath, const IodeFileType expected_file_type, 
    const std::string& caller_name, const bool file_must_exist)
{
    std::filesystem::path p_filepath = check_file(filepath, caller_name, file_must_exist);

    // get list of valid extensions
    std::vector<std::string> v_expected_ext = v_file_types[expected_file_type].v_ext;

    // check or add extension
    std::filesystem::path p_filename = p_filepath.filename();
    if (p_filepath.has_extension())
    {
        // check extension
        std::string ext = p_filename.extension().string(); 
        bool match_ext = false;
        for(const std::string& expected_ext: v_expected_ext)
            if(expected_ext == ext) match_ext = true;
        if(!match_ext)
        {  
            std::string msg;
            if(v_expected_ext.size() == 1)
                msg = "Expected extension is " + v_expected_ext[0];
            else
            {
                msg = "Expected extensions are: " + v_expected_ext[0];
                for(int i=1; i < v_expected_ext.size(); i++) 
                    msg += ", " + v_expected_ext[i];
            }
            throw std::invalid_argument("Cannot run '" + caller_name + "'.\n" +
                    "The file '" + p_filename.string() + "' has wrong extension '" + ext + "'\n" + msg);
        }

        // check if file exist
        if (file_must_exist && !std::filesystem::exists(p_filepath)) 
            throw std::invalid_argument("Cannot run '" + caller_name + "'.\n" + 
                    "The file '" + p_filepath.string() + "' does not exist");
    }
    else
    {
        int database_type = (int) expected_file_type;
        if(database_type > VARIABLES) 
            throw std::invalid_argument("Cannot run '" + caller_name + "'.\n" + 
                    "You must provide an extension to the file " + p_filepath.string());

        // set binary format extension
        std::string binary_ext = v_file_types[database_type].v_ext[0];
        p_filepath = p_filepath.replace_extension(binary_ext);

        // check if file exist
        if (file_must_exist)
        {
            // check first with binary format extension
            bool binary_file_found = std::filesystem::exists(p_filepath);
            // switch to ascii format extension and check if file exist 
            if (!binary_file_found)
            {
                std::string ascii_ext = v_file_types[database_type].v_ext[1];
                p_filepath = p_filepath.replace_extension(ascii_ext);
                if (!std::filesystem::exists(p_filepath)) 
                {
                    std::filesystem::path p_directory = p_filepath.parent_path();
                    std::string stem = p_filepath.stem().string();
                    throw std::invalid_argument("Cannot run '" + caller_name + "'.\n" + 
                            "Neither '" + stem + binary_ext + "' nor '" + stem + ascii_ext + "' " +
                            "could be found in directory '" + p_directory.string() + "'");
                }
            }
        }
    }

    return p_filepath.string();
}

inline char* copy_char_array(char* source_str)
{
    if(source_str == 0) return source_str;
    size_t size = strlen(source_str) + 1;
    char* dest_str = new char[size];
    strncpy(dest_str, source_str, size);
    return dest_str;
}

inline char* to_char_array(const std::string& str)
{
    return const_cast<char*>(str.c_str());
}

inline char* copy_string_to_char(const std::string& str)
{
    if(str.empty()) return NULL;
    size_t size = str.size() + 1;
    char* c_string = new char[size];
    strncpy(c_string, str.c_str(), size);
    return c_string;
}

/**
 *  Resizes a buffer allocated with new char[]: allocates a new buffer of new_size bytes, copies
 *  the first min(old_size, new_size) bytes of ptr into it, sets the other bytes to 0 and frees
 *  ptr with delete[].
 *
 *  Same behaviour as the scr4 function SW_nrealloc(ptr, old_size, new_size) (and
 *  SCR_realloc(ptr, 1, old_size, new_size)), but for a buffer allocated with new char[]:
 *    - old_size == new_size: returns ptr unchanged (nothing is allocated or freed, ptr may be
 *      nullptr);
 *    - ptr == nullptr or old_size == 0: returns a new buffer of new_size bytes set to 0;
 *    - new_size == 0: frees ptr and returns nullptr.
 *
 *  Example: char* s = copy_string_to_char("ab");                // 3 bytes
 *           s = resize_char_array(s, strlen(s), strlen(s) + 3);  // "ab" + 3 x '\0'
 *           strcat(s, "cd");                                      // "abcd"
 *
 *  Differences with SW_nrealloc():
 *    - ptr must have been allocated with new char[] (e.g. by copy_string_to_char() or by a
 *      previous call to resize_char_array()), never with SW_nalloc() or SCR_malloc();
 *    - when ptr != nullptr and old_size == 0, ptr is freed (SW_nrealloc() lost it: memory leak);
 *    - throws std::bad_alloc if the allocation fails (ptr is then left unchanged), while
 *      SW_nrealloc() called SCR_panic(), which exits the program.
 *
 *  @param [in] ptr         char*   buffer allocated with new char[] or nullptr
 *  @param [in] old_size    size_t  number of bytes of ptr to keep (at most the size of ptr)
 *  @param [in] new_size    size_t  size of the new buffer in bytes
 *  @return                 char*   new buffer (to be freed with delete[]), ptr if
 *                                  old_size == new_size, nullptr if new_size == 0
 *  @throw std::bad_alloc if the new buffer cannot be allocated
 */
inline char* resize_char_array(char* ptr, const size_t old_size, const size_t new_size)
{
    if(old_size == new_size)
        return ptr;

    char* new_ptr = nullptr;
    if(new_size > 0)
    {
        new_ptr = new char[new_size]();     // () -> all bytes set to 0
        if(ptr != nullptr && old_size > 0)
            memcpy(new_ptr, ptr, std::min(old_size, new_size));
    }
    delete[] ptr;
    return new_ptr;
}

// NOTE: generated by chatGPT + adapted to work with SCR (null terminated)
inline char** vector_to_double_char(const std::vector<std::string>& vec) 
{
    size_t nb_elements = vec.size();

    if(nb_elements == 0)
        return NULL;

    // Allocate memory for the C-style array (+ 1 for null terminated)
    char** c_table = new char*[nb_elements + 1];

    // Copy each string in the vector to the C-style array
    for (size_t i = 0; i < nb_elements; i++) 
    {
        // Get the length of the current string
        size_t len = vec[i].length();

        // Allocate memory for the current string in the C-style array
        c_table[i] = new char[len + 1];

        // Copy the string to the C-style array
        strcpy(c_table[i], vec[i].c_str());
    }

    // null terminated table
    c_table[nb_elements] = NULL;

    return c_table;
}

// NOTE: generated by chatGPT + adapted to work with SCR (null terminated)
inline char** set_to_double_char(const std::set<std::string>& values) 
{
    size_t nb_elements = values.size();

    if(nb_elements == 0)
        return NULL;

    // Allocate memory for the C-style array (+ 1 for null terminated)
    char** c_table = new char*[nb_elements + 1];

    // Copy each string in the vector to the C-style array
    int i = 0;
    for(const std::string& value : values) 
    {
        // Get the length of the current string
        size_t len = value.length();

        // Allocate memory for the current string in the C-style array
        c_table[i] = new char[len + 1];

        // Copy the string to the C-style array
        strcpy(c_table[i], value.c_str());

        i++;
    }

    // null terminated table
    c_table[nb_elements] = NULL;

    return c_table;
}
