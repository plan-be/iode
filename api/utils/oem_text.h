#pragma once
/**
 *  Characters and texts encoded in CP850 (OEM), as the internal texts of IODE.
 *
 *  This header only depends on the standard library and on the system (Windows API or iconv): it can be
 *  used by the libraries that must not depend on iode_c_api (see legacy/a2m).
 *
 *  The characters are passed as int: 0 to 255 (a char > 127 must be converted to unsigned char first)
 *  or EOF, which does not belong to any class of characters.
 */
#include <array>
#include <cerrno>
#include <climits>      // for INT_MAX
#include <cstring>      // for std::strchr
#include <stdexcept>
#include <string>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <iconv.h>
#endif


/// Code pages known by convert_codepage() (values = identifiers of the Windows API)
enum CodePage
{
    CODEPAGE_OEM = 850,         ///< internal texts of IODE, reports, A2M files
    CODEPAGE_ANSI = 1252,       ///< Windows, Western Europe
    CODEPAGE_UTF8 = 65001
};

/**
 * @brief Converts a text from a code page to another.
 *
 * The code pages do not depend on the settings of the computer. The characters 0 to 127 (null
 * characters included) are the same in all the code pages and are never changed.
 *
 * A character that does not exist in the code page to is replaced by a similar one (e.g. the horizontal
 * line of the box drawing characters by '-') or by '?'. The similar character is chosen by the system: it
 * may differ between Windows and Linux. An invalid UTF-8 sequence also gives '?'.
 *
 * @param text  text to convert
 * @param from  code page of text
 * @param to    code page of the result
 * @return      converted text
 * @throw       std::runtime_error if the system cannot make the conversion
 */
inline std::string convert_codepage(const std::string& text, const CodePage from, const CodePage to)
{
    bool ascii = true;
    for(const char c : text)
        if((unsigned char) c >= 128) { ascii = false; break; }
    if(ascii || from == to)
        return text;

#ifdef _WIN32
    // code page from -> UTF-16 -> code page to
    if(text.size() > INT_MAX)
        throw std::runtime_error("Cannot convert the encoding of a text: the text is too long");
    const int length = (int) text.size();
    const int wlength = MultiByteToWideChar(from, 0, text.data(), length, NULL, 0);
    std::wstring wtext(wlength, L'\0');
    MultiByteToWideChar(from, 0, text.data(), length, wtext.data(), wlength);

    const int res_length = WideCharToMultiByte(to, 0, wtext.data(), wlength, NULL, 0, NULL, NULL);
    if(wlength <= 0 || res_length <= 0)
        throw std::runtime_error("Cannot convert the encoding of a text: code page not available");
    std::string res(res_length, '\0');
    WideCharToMultiByte(to, 0, wtext.data(), wlength, res.data(), res_length, NULL, NULL);
    return res;
#else
    auto name = [](const CodePage codepage) -> std::string
    {
        return codepage == CODEPAGE_OEM ? "CP850" : (codepage == CODEPAGE_ANSI ? "CP1252" : "UTF-8");
    };
    const iconv_t no_descriptor = (iconv_t) -1;
    // TRANSLIT: similar characters for those that do not exist in the code page to
    iconv_t descriptor = iconv_open((name(to) + "//TRANSLIT").c_str(), name(from).c_str());
    if(descriptor == no_descriptor)
        descriptor = iconv_open(name(to).c_str(), name(from).c_str());
    if(descriptor == no_descriptor)
        throw std::runtime_error("Cannot convert the encoding of a text: code page not available");

    std::string res;
    std::string input = text;       // iconv() needs a char*
    char*  in = input.data();
    size_t in_left = input.size();
    while(in_left > 0)
    {
        char   buffer[1024];
        char*  out = buffer;
        size_t out_left = sizeof(buffer);
        const size_t rc = iconv(descriptor, &in, &in_left, &out, &out_left);
        const int error = errno;
        res.append(buffer, sizeof(buffer) - out_left);
        if(rc != (size_t) -1 || error == E2BIG)
            continue;
        // character invalid or without equivalent: skipped (with its continuation bytes in UTF-8)
        res += '?';
        do { in++; in_left--; }
        while(from == CODEPAGE_UTF8 && in_left > 0 && ((unsigned char) *in & 0xc0) == 0x80);
    }
    iconv_close(descriptor);
    return res;
#endif
}

/// Table of the 256 characters of the code page from converted to the code page to (1 byte per character).
/// If several characters replace a character (possible on Linux only), the first one is kept.
inline std::array<unsigned char, 256> codepage_table(const CodePage from, const CodePage to)
{
    std::array<unsigned char, 256> table;
    for(int ch = 0; ch < 256; ch++)
    {
        const std::string res = convert_codepage(std::string(1, (char) ch), from, to);
        table[ch] = res.empty() ? (unsigned char) '?' : (unsigned char) res[0];
    }
    return table;
}

/// Converts an OEM character to ANSI. Replaces SCR_OemToAnsiChar().
/// Difference with scr4: real conversion CP850 -> CP1252 (the table of scr4 was wrong for 59 characters:
/// o and a with a tilde, o with a stroke, copyright sign, box drawing characters...).
inline int oem_to_ansi_char(const int ch)
{
    static const std::array<unsigned char, 256> table = codepage_table(CODEPAGE_OEM, CODEPAGE_ANSI);
    return (ch < 128 || ch > 255) ? ch : table[ch];
}

/// Converts an ANSI character to OEM. Replaces SCR_AnsiToOemChar(). See oem_to_ansi_char()
inline int ansi_to_oem_char(const int ch)
{
    static const std::array<unsigned char, 256> table = codepage_table(CODEPAGE_ANSI, CODEPAGE_OEM);
    return (ch < 128 || ch > 255) ? ch : table[ch];
}

/// Converts an OEM text to ANSI (the length does not change). Replaces SCR_OemToAnsi()
inline std::string oem_to_ansi(std::string text)
{
    for(char& c : text) c = (char) oem_to_ansi_char((unsigned char) c);
    return text;
}

/// Converts an ANSI text to OEM (the length does not change). Replaces SCR_AnsiToOem()
inline std::string ansi_to_oem(std::string text)
{
    for(char& c : text) c = (char) ansi_to_oem_char((unsigned char) c);
    return text;
}

/// Converts an OEM or ANSI text to UTF-8. Replaces SCR_OemToUTF8Char() (from_ansi = false) and
/// SCR_AnsiToUTF8Char() (from_ansi = true).
/// Difference with scr4: real conversion from CP850 or CP1252 (the tables of scr4 were wrong for 66 OEM
/// and 48 ANSI characters, and some characters were removed).
inline std::string oem_ansi_to_utf8(const std::string& text, const bool from_ansi)
{
    return convert_codepage(text, from_ansi ? CODEPAGE_ANSI : CODEPAGE_OEM, CODEPAGE_UTF8);
}

/// Uppercase letter, without accent, of an OEM character. Replaces SCR_upper_char()
/// (!= to_upper(), which does not change the accented letters)
inline constexpr int oem_upper_char(const int ch)
{
    if(ch >= 'a' && ch <= 'z') return ch - 'a' + 'A';
    switch(ch)
    {
    case 210: case 211: case 212: case 144: case 130: case 138: case 137: case 136:
        return 'E';
    case 160: case 133: case 131: case 181: case 183: case 182: case 142: case 132:
        return 'A';
    case 214: case 222: case 215: case 216: case 161: case 141: case 140: case 139:
        return 'I';
    case 224: case 227: case 226: case 153: case 162: case 149: case 148: case 147:
        return 'O';
    case 233: case 235: case 234: case 154: case 163: case 150: case 151: case 129:
        return 'U';
    case 135:
        return 'C';
    default:
        return ch;
    }
}

/// Converts an OEM text to uppercase letters without accents. Replaces SCR_upper()
inline std::string oem_upper(std::string text)
{
    for(char& c : text) c = (char) oem_upper_char((unsigned char) c);
    return text;
}

/// Converts the letters A-Z of a text to lowercase (the accented letters are not changed). Replaces SCR_lower()
inline std::string ascii_lower(std::string text)
{
    for(char& c : text)
        if(c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return text;
}

/// Converts a letter A-Z to lowercase (the accented letters are not changed). Replaces SCR_lower_char()
inline constexpr int ascii_lower_char(const int ch)
{
    return (ch >= 'A' && ch <= 'Z') ? ch - 'A' + 'a' : ch;
}

/// Digit from 0 to 9 ? Replaces SCR_is_num()
inline constexpr bool is_digit_char(const int ch)
{
    return ch >= '0' && ch <= '9';
}

/// Letter (accented or not) ? Replaces SCR_is_alpha()
inline constexpr bool is_oem_alpha(const int ch)
{
    const int up = oem_upper_char(ch);
    return up >= 'A' && up <= 'Z';
}

/// Letter changed by oem_upper_char() ? Replaces SCR_is_lower(): true for a-z and for ALL the
/// accented letters, even the accented capitals
inline constexpr bool is_oem_lower(const int ch)
{
    return oem_upper_char(ch) != ch;
}

/// Letter (accented or not) or digit ? Replaces SCR_is_anum()
inline constexpr bool is_oem_alnum(const int ch)
{
    const int up = oem_upper_char(ch);
    return (up >= 'A' && up <= 'Z') || is_digit_char(ch);
}

/// Space, tab, end of line... ? Replaces SCR_is_space()
inline constexpr bool is_space_char(const int ch)
{
    return ch == ' ' || (ch >= '\t' && ch <= '\r');
}

/// Is ch in the string set ? Replaces U_is_in(): false if ch is 0 or EOF
inline bool is_char_in(const int ch, const char* set)
{
    return ch > 0 && std::strchr(set, ch) != nullptr;
}

/// Removes the trailing spaces and control characters of a text. Replaces SCR_strip()
inline std::string strip_end(std::string text)
{
    while(!text.empty() && (unsigned char) text.back() <= ' ') text.pop_back();
    return text;
}
