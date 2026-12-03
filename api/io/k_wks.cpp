/**
 *  @header4iode
 * 
 *  Basic functions to create a WKS (Lotus 123) file (obsolete format).
 *  
 *  List of functions 
 *  -----------------
 *      int wks_init(char* file, int c, int r)
 *      int wks_cwidth(int c, int w)
 *      int wks_end()
 *      void wks_string(char* label, int c, int r)
 *      void wks_value(double value, int c, int r)
 *      void wks_name(char* str, int c1, int r1, int c2, int r2)
 *  
 */
#include "api/iode_scr4.h"

#include "api/io/import.h"
#include "api/io/export.h"

#include <bit>          // for std::bit_cast (C++20)
#include <cstdint>
#include <cstdio>
#include <limits>


FILE*            WKS_FD;
unsigned char    WKS_BOF[6]     = {0, 0, 2, 0, 4, 4};
unsigned char    WKS_CW[4]      = {8, 0, 3, 0};
unsigned char    WKS_NAN[8]     = {0, 0, 0, 0, 0, 0, 240, 255};
unsigned char    WKS_RANGE[8]   = {6, 0, 8, 0, 0, 0, 0, 0};
unsigned char    WKS_LABEL[5]   = {15, 0, 0, 0, 245};
unsigned char    WKS_NM[4]      = {11, 0, 24, 0};
unsigned char    WKS_DOUBLE[5]  = {14, 0, 13, 0, 241};
unsigned char    WKS_EOF[4]     = {1,0,0,0};


#ifndef __GNUC__    // the WKS functions below are only compiled with MSVC
/**
 *  Integers and doubles are stored in little-endian byte order in a WKS file.
 *  The functions below write them in that order, whatever the byte order of the machine
 *  (the bytes are extracted with shifts, not copied from the memory).
 */

/**
 *  Stores a 16-bit integer in little-endian byte order in bytes[0] and bytes[1].
 *
 *  @param [out] unsigned char* bytes   buffer of at least 2 bytes
 *  @param [in]  short          value   value to store
 */
static void wks_short_to_bytes(unsigned char* bytes, short value)
{
    std::uint16_t u = static_cast<std::uint16_t>(value);
    bytes[0] = static_cast<unsigned char>(u & 0xFF);
    bytes[1] = static_cast<unsigned char>(u >> 8);
}

/**
 *  Writes a 16-bit integer in little-endian byte order in the WKS file.
 *
 *  @param [in] short   value   value to write
 */
static void wks_write_short(short value)
{
    unsigned char bytes[2];
    wks_short_to_bytes(bytes, value);
    std::fwrite(bytes, sizeof(bytes), 1, WKS_FD);
}

/**
 *  Writes a double (IEEE 754, 64 bits) in little-endian byte order in the WKS file.
 *
 *  @param [in] double  value   value to write
 */
static void wks_write_double(double value)
{
    static_assert(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559,
                  "the WKS format requires 64-bit IEEE 754 doubles");
    std::uint64_t bits = std::bit_cast<std::uint64_t>(value);
    unsigned char bytes[8];
    for(int k = 0; k < 8; k++)
        bytes[k] = static_cast<unsigned char>((bits >> (8 * k)) & 0xFF);
    std::fwrite(bytes, sizeof(bytes), 1, WKS_FD);
}
#endif


/*

main(argc, argv)
int     argc;
char    *argv[];
{
    double  a = 1, b = 2.034;

    wks_init("brol.wks", 1, 4);
    wks_cwidth(1, 9);
    wks_cwidth(2, 9);

    wks_value(a, 1, 1);
    wks_value(b, 2, 1);
    wks_string("test", 3, 1);
    wks_end();
}
*/

int wks_init(char* file, int c, int r)
{
#ifndef __GNUC__
    short     i = c - 1, j = r - 1;

    WKS_FD = fopen(file, "wb+");
    if(WKS_FD == NULL) return -1;

    fwrite(WKS_BOF, sizeof(WKS_BOF), 1, WKS_FD);
    if(c != 0 && r != 0) {
        fwrite(WKS_RANGE, sizeof(WKS_RANGE), 1, WKS_FD);
        wks_write_short(i);
        wks_write_short(j);
    }

    return 0;
#else
    return -1;
#endif
}

int wks_cwidth(int c, int w)
{
#ifndef __GNUC__
    short     i = c - 1;
    char    width = w;

    fwrite(WKS_CW, sizeof(WKS_CW), 1, WKS_FD);
    wks_write_short(i);
    fwrite(&width, sizeof(char), 1, WKS_FD);

    return 0;
#else
    return -1;
#endif
}

int wks_end()
{
#ifndef __GNUC__
    fwrite(WKS_EOF, sizeof(WKS_EOF), 1, WKS_FD);
    fclose(WKS_FD);
    return 0;
#else
    return -1;
#endif
}

void wks_string(char* label, int c, int r)
{
#ifndef __GNUC__
    short     i = c - 1, j = r - 1,
              lg;

    lg = (short)strlen(label);
    if(lg + 5 > 240) label[234] = 0;
    lg = (short)strlen(label) + 7;
    wks_short_to_bytes(WKS_LABEL + 2, lg);
    fwrite(WKS_LABEL, sizeof(WKS_LABEL), 1, WKS_FD);

    wks_write_short(i);
    wks_write_short(j);
    fwrite("'", 1, 1, WKS_FD);
    fwrite(label, strlen(label) + 1, 1, WKS_FD);
#endif
}

void wks_value(double value, int c, int r)
{
#ifndef __GNUC__
    short     i = c - 1, j = r - 1;

    fwrite(WKS_DOUBLE, sizeof(WKS_DOUBLE), 1, WKS_FD);
    wks_write_short(i);
    wks_write_short(j);
    if(value <= -1.0e37)
        fwrite(WKS_NAN, sizeof(WKS_NAN), 1, WKS_FD);
    else
        wks_write_double(value);
#endif
}

void wks_name(char* str, int c1, int r1, int c2, int r2)
{
#ifndef __GNUC__
    int     i;
    char    name[20];                           /* JMP 13-02-2013 */
    short   i1 = c1 - 1, j1 = r1 - 1,
            i2 = c2 - 1, j2 = r2 - 1;

    fwrite(WKS_NM, sizeof(WKS_NM), 1, WKS_FD);
    SCR_strlcpy((unsigned char*) name, (unsigned char*) str, 17);                 /* JMP 13-02-2013 */
    name[15] = 0;
    for(i = (int)strlen(name); i < 16; i++) name[i] = 0;
    fwrite(name, 16, 1, WKS_FD);
    wks_write_short(i1);
    wks_write_short(j1);
    wks_write_short(i2);
    wks_write_short(j2);
#endif
}
