#pragma once
/**
 *  Characters and texts encoded in CP850 (OEM), as the internal texts of IODE.
 *
 *  This header only depends on the standard library: it can be used by the libraries that must not
 *  depend on iode_c_api (see legacy/a2m).
 *
 *  The characters are passed as int: 0 to 255 (a char > 127 must be converted to unsigned char first)
 *  or EOF, which does not belong to any class of characters.
 */
#include <cstring>      // for std::strchr
#include <string>


/// ANSI character of each OEM character from 128 to 255 (same table as SCR_OemToAnsiChar())
/// WARNING: this is neither the conversion CP850 -> Windows-1252 nor a bijection: several box drawing
///          characters have the same ANSI character.
inline constexpr unsigned char OEM_TO_ANSI_TABLE[128] =
{
    0xc7, 0xfc, 0xe9, 0xe2, 0xe4, 0xe0, 0xe5, 0xe7, 0xea, 0xeb, 0xe8, 0xef, 0xee, 0xec, 0xc4, 0xc5,
    0xc9, 0xe6, 0xc6, 0xf4, 0xf6, 0xf2, 0xfb, 0xf9, 0xff, 0xd6, 0xdc, 0xa2, 0xa3, 0xa5, 0xa0, 0xa4,
    0xe1, 0xed, 0xf3, 0xfa, 0xf1, 0xd1, 0xaa, 0xba, 0xbf, 0xa6, 0xac, 0xbd, 0xbc, 0xa1, 0xab, 0xbb,
    0xa7, 0xa8, 0xa9, 0xad, 0xc0, 0xc1, 0xc2, 0xc0, 0xb8, 0xb9, 0xbe, 0xc0, 0xc1, 0xc2, 0xc3, 0xc8,
    0xcb, 0xb5, 0xcd, 0xce, 0x97, 0xcf, 0xd2, 0xd3, 0xd4, 0xd5, 0xd7, 0xd8, 0xd9, 0xaf, 0xdb, 0xdd,
    0xde, 0xe3, 0xca, 0xcb, 0xc8, 0xf7, 0xcd, 0xce, 0xcf, 0x80, 0x81, 0x82, 0x83, 0x84, 0xcc, 0xda,
    0xd3, 0xdf, 0xd4, 0xd2, 0x89, 0x8a, 0xb5, 0x8b, 0x8c, 0xda, 0xdb, 0xd9, 0xfd, 0xdd, 0x92, 0x93,
    0x94, 0xb1, 0x95, 0x96, 0x97, 0xa7, 0x99, 0x9a, 0xb0, 0x9b, 0xb7, 0x9c, 0xb3, 0xb2, 0x9d, 0x9e
};

/// Converts an OEM character to ANSI (Latin 1). Replaces SCR_OemToAnsiChar()
inline constexpr int oem_to_ansi_char(const int ch)
{
    return ch < 128 ? ch : OEM_TO_ANSI_TABLE[ch - 128];
}

/// Converts an ANSI character to OEM. Replaces SCR_AnsiToOemChar(): if several OEM characters have the
/// same ANSI character, returns the last one. The characters without OEM character are not changed.
inline constexpr int ansi_to_oem_char(const int ch)
{
    if(ch < 128) return ch;
    for(int i = 127; i >= 0; i--)
        if(OEM_TO_ANSI_TABLE[i] == ch) return i + 128;
    return ch;
}

/// Converts an OEM text to ANSI. Replaces SCR_OemToAnsi()
inline std::string oem_to_ansi(std::string text)
{
    for(char& c : text) c = (char) oem_to_ansi_char((unsigned char) c);
    return text;
}

/// Converts an ANSI text to OEM. Replaces SCR_AnsiToOem()
inline std::string ansi_to_oem(std::string text)
{
    for(char& c : text) c = (char) ansi_to_oem_char((unsigned char) c);
    return text;
}

/// Unicode code point of each OEM character from 128 to 255 (same table as SCR_OemToUTF8Char()), 0 = none
/// WARNING: this is NOT the conversion CP850 -> Unicode: the accented letters are right, but most of the
///          box drawing characters (176 to 223) give the Latin 1 character of the same code, and some
///          symbols are those of the code page 437. See oem_to_utf8() (utils.h) for the real conversion.
inline constexpr unsigned short OEM_TO_UNICODE_TABLE[128] =
{
    0x00c7, 0x00fc, 0x00e9, 0x00e2, 0x00e4, 0x00e0, 0x00e5, 0x00e7, 0x00ea, 0x00eb, 0x00e8, 0x00ef,
    0x00ee, 0x00ec, 0x00c4, 0x00c5, 0x00c9, 0x00e6, 0x00c6, 0x00f4, 0x00f6, 0x00f2, 0x00fb, 0x00f9,
    0x00ff, 0x00d6, 0x00dc, 0x00a2, 0x00a3, 0x00a5, 0x00a0, 0x00a4, 0x00e1, 0x00ed, 0x00f3, 0x00fa,
    0x00f1, 0x00d1, 0x00a7, 0x00b0, 0x00bf, 0x00ac, 0x0000, 0x00bd, 0x00bc, 0x00a1, 0x00ab, 0x00bb,
    0x00b0, 0x00b1, 0x00b2, 0x00b3, 0x00b4, 0x00c1, 0x00c2, 0x00c0, 0x00b8, 0x00b9, 0x00ba, 0x00bb,
    0x00bc, 0x00bd, 0x00be, 0x00bf, 0x00c0, 0x00c1, 0x00c2, 0x00c3, 0x00c4, 0x00c5, 0x00c6, 0x00c7,
    0x00c8, 0x00c9, 0x00ca, 0x00cb, 0x00cc, 0x00cd, 0x00ce, 0x00cf, 0x00d0, 0x00d1, 0x00ca, 0x00cb,
    0x00c8, 0x00d5, 0x00cd, 0x00ce, 0x00cf, 0x00d9, 0x00da, 0x00db, 0x00dc, 0x00dd, 0x00cc, 0x00df,
    0x00d3, 0x03b2, 0x00d4, 0x00d2, 0x03a3, 0x03c3, 0x03bc, 0x03b3, 0x03a6, 0x00da, 0x00db, 0x00d9,
    0x221e, 0x221e, 0x2208, 0x00b4, 0x2261, 0x2229, 0x2265, 0x2264, 0x00a7, 0x00a7, 0x00f7, 0x2248,
    0x00b0, 0x00a8, 0x2229, 0x221a, 0x2229, 0x00b2, 0x220e, 0x0000
};

/// Converts an OEM or ANSI text to UTF-8. Same tables as SCR_OemToUTF8Char() (from_ansi = false) and
/// SCR_AnsiToUTF8Char() (from_ansi = true). The OEM characters 170 and 255, and the ANSI character 170,
/// have no UTF-8 character: they are removed.
/// WARNING: SCR_AnsiToUTF8Char() is only right for the ANSI characters from 176 to 255 (accented letters):
///          from 130 to 175, it converts them as OEM characters (e.g. 0xa3, the pound sign, gives U+00FA).
/// Difference with scr4: the ANSI character 149 gives U+00F2 (scr4 wrote the invalid bytes C3 F2).
inline std::string oem_ansi_to_utf8(const std::string& text, const bool from_ansi)
{
    std::string res;
    res.reserve(text.size());
    for(const char c : text)
    {
        const unsigned int ch = (unsigned char) c;
        if(ch < 128)
        {
            res += c;
            continue;
        }

        unsigned int code = OEM_TO_UNICODE_TABLE[ch - 128];
        if(from_ansi)
        {
            if(ch < 130)       code = 0x220e;
            else if(ch >= 176) code = ch;
        }

        if(code == 0)
            continue;
        if(code < 0x800)
            res += (char) (0xc0 | (code >> 6));
        else
        {
            res += (char) (0xe0 | (code >> 12));
            res += (char) (0x80 | ((code >> 6) & 0x3f));
        }
        res += (char) (0x80 | (code & 0x3f));
    }
    return res;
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
