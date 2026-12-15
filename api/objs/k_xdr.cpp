/**
 * @header4iode
 * 
 * Functions to translate big-endian (b-e) data, used by processors like RISC, into little-endian (l-e) format (x86,...) and vice-versa.
 * 
 * Little-endian (l-e) processors order bytes in memory with the least significant byte in the lowest-numbered memory location. 
 * Big-endian (b-e) architectures instead arrange bytes with the most significant byte at the lowest-numbered address.
 *
 * In memory, the data must always be kept in the current processor architecture for obvious reasons.
 * 
 * On disk, IODE always stores the objects in the little-endian format even if the current executable uses big-endian data
 * representation. The data is thus converted when the file is loaded into memory or saved to disk. 
 *
 * These function make use of scr4 s_xdr group of functions. See http://xon.be/scr4/libs1/libs1340.htm.
 *
 * Functions
 * ---------
 *       void K_xdrPINT(unsigned char* a)           Translates un short int from l-e to b-e and vice-versa
 *       void K_xdrPLONG(unsigned char* a)          Translates un long int from l-e to b-e and vice-versa
 *
 * Vars
 * ----
 *      int (*K_xdrobj[])()                         Table of function pointers, one function for each object type, for translating
 *                                                  big-endian to little-endian and vice-versa
 */
#include "api/pch.h"
#include "api/time/period.h"
#include "api/time/sample.h"
#include "api/lec/lec.h"
#include "api/objs/pack.h"
#include "api/objs/xdr.h"
#include "api/objs/comments.h"
#include "api/objs/equations.h"
#include "api/objs/identities.h"
#include "api/objs/lists.h"
#include "api/objs/scalars.h"
#include "api/objs/tables.h"
#include "api/objs/variables.h"


#ifdef INTEL
//  Little-endian Architecture
//
// This is the default architecture and the architecture used to store the data on disk.
// Therefore, most of the functions don't do anything (like K_xdrPINT) or are the same for different objects (like K_cxdr).
// Nevertheless, these fns need to be defined because their pointers are stored in a global table K_xdrobj[] share in both architectures.

/**
 *  Function created for compatibility with the big-endian version. 
 *  Translates a packed object from one architecture to another in an allocated pack.
 *  If xdr_ptr is null, nothing is done. 
 *  For compatibility with big-endian architecture (where the result must be allocated),
 *  this function allocates a new buffer and makes a simple copy into it.
 *  
 *  @param [in]     ptr     unsigned char*       pointer to the input packed object
 *  @param [out]    xdr_ptr unsigned char**      NULL or pointer to a pointer where the pointer to the allocated copy is to be stored
 *  @return                 int                  -1 if xdr_ptr is NULL, 
 *                                               0 otherwise 
 *  
 */
static int K_oxdr(unsigned char* ptr, unsigned char** xdr_ptr)
{
    int     len;

    if(xdr_ptr == NULL) return -1;

    len = P_len(ptr);
    *xdr_ptr = (unsigned char*) new char[len]();     // freed with P_free()
    memcpy(*xdr_ptr, ptr, len);
    return 0;
}

//// non-static functions ////

/**
 *  Translates a **short int** in the current processor representation into a little-endian **short int**. 
 *  (Does nothing in the x86 architecture).
 *  
 *  @param [in, out]    a   unsigned char*  pointer to a buffer containing a short int
 *  
 */
void K_xdrPINT(unsigned char* a)
{
}


/**
 *  Translates a **long int** in the current processor representation into a little-endian **long int**. 
 *  (Does nothing in the x86 architecture).
 *  
 *  @param [in, out]    a   unsigned char*  pointer to a buffer containing a long int
 *  
 */
void K_xdrPLONG(unsigned char* a)
{
}


/**
 *  Table of function pointers, one function for each object type. 
 *  Each function converts an IODE packed object from little-endian architecture to little-endian architecture.
 *  In the case of little-endian architecture, the same function is used for all types.
 *    
 */
 
int (*K_xdrobj[])(unsigned char* ptr, unsigned char** xdr_ptr) = 
{
    K_oxdr,
    K_oxdr,
    K_oxdr,
    K_oxdr,
    K_oxdr,
    K_oxdr,
    K_oxdr,
    K_oxdr
};


#else 

// Architecture big-endian (RISC, SPARC...)
// ----------------------------------------
// Not tested since the 90s and the SUN Sparc workstations. -:)

/**
 *  Translates a Period struct from little-endian to big-endian or the other way round.
 *  
 *  @param [in, out]    a   unsigned char*  pointer to a Period. 
 *                                          in: little-endian, out:big-endian
 */
static void K_xdrPeriod(unsigned char* a)
{
    XDR_rev(a, 2, sizeof(long));    /* Period LONG */
}


/**
 *  Translates a Sample struct from little-endian to big-endian or the other way round.
 *  
 *  @param [in, out]    a   unsigned char*  pointer to a Period. 
 *                                          in: little-endian, out:big-endian
 */
void K_xdrSMPL(unsigned char* a)
{
    K_xdrPeriod(a);
    a += sizeof(Period);
    K_xdrPeriod(a);
    a += sizeof(Period);
    K_xdrSHORT(a);
}


/**
 *  Switches the architecture of a packed object (little-endian to big-endian or the other way round). 
 *  The parameter mode indicates the arch of ptr.
 *  
 *  @param [in, out]    ptr     unsigned char*  pointer to a IODE packed object 
 *                                              in: little-endian, out:big-endian
 *  @param [in]         mode    int             0 : the input packed object is little-endian (when reading a file)
 *                                              1 : the input packed object is big-endian (when in memory)
 */

static void K_xdrPACK(unsigned char* ptr, int mode)
{
    OSIZE   *pos, nb;
    int     i;

    pos = (OSIZE *) ptr;
    nb = pos[1];

    if(mode == 0) {
        /* ptr in little-endian arch => nb must be inverted for use in current big-endian program */
        K_xdrPINT(&nb);
    }
    /* pack = 2 + nb elements + data */
    for(i = 0; i < nb + 2; i++) K_xdrPLONG(pos + i);
}

//// Table transformation ////

/**
 *  Translates a table CELL from little-endian to big-endian or the other way round.
 *  
 *  @param [in, out]    ptr     unsigned char*      pointer to the CELL contents (LEC or text)
 *  @param [in]         type    char                type of the CELL: 0 for LEC, 1 for text
 *  @param [in]         mode    int                 0 if ptr is in little-endian format, 1 otherwise
 *  
 */
static void K_xdrCELL(unsigned char* ptr, char type, int mode)
{
    if(type == TABLE_CELL_LEC) 
    {
        if(mode == 0) 
        {
            K_xdrPACK(ptr, mode);
            K_xdrCLEC(P_get_ptr(ptr, 1), mode);
        }
        else 
        {
            K_xdrCLEC(P_get_ptr(ptr, 1), mode);
            K_xdrPACK(ptr, mode);
        }
    }
}

/**
 *  Translates a table CELL from little-endian to big-endian or the other way round.
 *  
 *  @param [in, out]    ptr     unsigned char*      pointer to the CELL contents (LEC or text)
 *  @param [in]         type    char                type of the CELL: 0 for LEC, 1 for text
 *  @param [in]         mode    int                 0 if ptr is in little-endian format, 1 otherwise
 *  
 */

static void K_xdrTable(unsigned char* pack, int mode)
{
    int             i, j, p, len;
    short           nc, nl;
    unsigned char   *pdiv;
    Table             *tbl;
    TableCell           *cell, *pcell;
    TableLine           *line, *pline;

    /* Table:0 */
    tbl = P_get_ptr(pack, 0);
    nc = tbl->nb_columns;
    nl = tbl->lines.size();
    if(mode == 0) { /* intel read */
        K_xdrSHORT(&nc);
        K_xdrSHORT(&nl);
    }
    XDR_rev(tbl, 4, sizeof(short));
    XDR_rev(&(tbl->z_min), 4, sizeof(double));

    /* div:1  TableCell machine independent */
    len = P_get_len(pack, 1);
    pcell = (TableCell *) P_get_ptr(pack, 1);
    cell = (TableCell*) new char[len]();
    memcpy((char *) cell, (char *) pcell, len);

    /* div:2..nc + 2 */
    for(j = 0, p = 2; j < nc; j++)
        if(!cell[j].is_null()) 
        {
            K_xdrCELL(P_get_ptr(pack, p), cell[j].type, mode);
            p++;
        }
    delete[] (char*) cell;

    /* lines */
    len = P_get_len(pack, p);
    pline = (TableLine *) P_get_ptr(pack, p);
    line = (TableLine*) new char[len]();
    memcpy((char *) line, (char *) pline, len);
    p++;

    for(i = 0; i < nl; i++) 
    {
        switch(line[i].type) 
        {
            case TABLE_LINE_CELL :
                len = P_get_len(pack, p);
                pcell = P_get_ptr(pack, p);
                cell = (TableCell*) new char[len]();
                memcpy(cell, pcell, len);
                p++;

                for(j = 0; j < nc; j++)
                    if(!cell[j].is_null()) 
                    {
                        K_xdrCELL(P_get_ptr(pack, p), cell[j].type, mode);
                        p++;
                    }
                delete[] (char*) cell;
                break;

            case TABLE_LINE_TITLE :
                len = P_get_len(pack, p);
                pcell = P_get_ptr(pack, p);
                cell = (TableCell*) new char[len]();
                memcpy(cell, pcell, len);
                p++;

                if(!cell[j].is_null()) 
                {
                    K_xdrCELL(P_get_ptr(pack, p), cell->type, mode);
                    p++;
                }
                delete[] (char*) cell;
                break;
        }
    }
    delete[] (char*) line;
}

/**
 *  Translates a packed object between little- and big-endian architectures.
 *  
 *  If xdr_ptr is null, the input is little-endian and the output is big-endian. 
 *  This is the case when we read a file (always little-endian). The transformation is done in-place, without allocation.
 *  
 *  If xdr_ptr is not null, the input is big-endian and the output is little-endian (used when saving the data into a file). 
 *  A new pack is allocated (new char[]) and must be freed with P_free() after writing to the file.
 *  
 *  @param [in]     ptr         unsigned char*      pointer to a pack object
 *  @param [out]    xdr_ptr     unsigned char**     if not null, pointer to the resulting allocated copy of the packed object
 *  @return                     int                 0 (for compatibility reason)
 *  
 *  @details 
 */

static int K_oxdr(unsigned char* ptr, unsigned char** xdr_ptr)
{
    int     len;
    unsigned short    *pos;

    if(xdr_ptr == NULL) {
        /* intel read */
        K_xdrPACK(ptr, 0);
    }
    else {
        /* intel write */
        len = P_len(ptr);
        *xdr_ptr = (unsigned char*) new char[len]();
        memcpy(*xdr_ptr, ptr, len);
        K_xdrPACK(*xdr_ptr, len);
    }
    return 0;
}


/**
 *  Translates a little-endian packed CMT into a big-endian packed CMT or the opposite. See K_oxdr() for more information.
 *  
 *  @param [in]     ptr     unsigned char*      pointer to a packed object
 *  @param [out]    xdr_ptr unsigned char**     if null, the input is l-e and the replacement is done in-place
 *                                              if not null, the input is b-e and the resulting allocated copy of the 
 *                                              packed object is stored in *xdr_ptr
 *  @return                 int                 0 always (for compatibility with other functions of the same type)
 *
 */

static int K_cxdr(unsigned char* ptr, unsigned char** xdr_ptr)
{
    return(K_oxdr(ptr, xdr_ptr));
}


/**
 *  Translates a little-endian packed EQ into a big-endian packed EQ or the opposite.
 *  Same behaviour as K_cxdr().
 */

static int K_exdr(unsigned char* ptr, unsigned char** xdr_ptr)
{
    int     len = 0;

    if(xdr_ptr == NULL) {
        /* intel read */
        K_xdrPACK(ptr, 0);
        K_xdrCLEC(P_get_ptr(ptr, 1), 0);
        K_xdrSMPL(P_get_ptr(ptr, 4));
        K_xdrLONG(P_get_ptr(ptr, 8));
        XDR_rev(P_get_ptr(ptr, 9), 20, sizeof(double));
    }
    else {
        /* intel write */
        len = P_len(ptr);
        *xdr_ptr = (unsigned char*) new char[len]();
        memcpy(*xdr_ptr, ptr, len);

        K_xdrCLEC(P_get_ptr(*xdr_ptr, 1), 1);
        K_xdrSMPL(P_get_ptr(*xdr_ptr, 4));
        K_xdrLONG(P_get_ptr(*xdr_ptr, 8));
        XDR_rev(P_get_ptr(*xdr_ptr, 9), EQS_NBTESTS, sizeof(float)); /* FLOAT 12-04-98 */

        K_xdrPACK(*xdr_ptr, 1);
    }
}


/**
 *  Translates a little-endian packed IDT into a big-endian packed IDT or the opposite.
 *  Same behaviour as K_cxdr().
 */
 
static int K_ixdr(unsigned char* ptr, unsigned char** xdr_ptr)
{
    int     len = 0;

    if(xdr_ptr == NULL) {
        /* intel read */
        K_xdrPACK(ptr, 0);
        K_xdrCLEC(P_get_ptr(ptr, 1), 0);
    }
    else {
        /* intel write */
        len = P_len(ptr);
        *xdr_ptr = (unsigned char*) new char[len]();
        memcpy(*xdr_ptr, ptr, len);
        len = P_get_len(ptr, 1);
        K_xdrCLEC(P_get_ptr(*xdr_ptr, 1), len);

        K_xdrPACK(*xdr_ptr, len);
    }
}


/**
 *  Translates a little-endian packed LST into a big-endian packed LST or the opposite.
 *  Same behaviour as K_cxdr().
 */
 
static int K_lxdr(unsigned char* ptr, unsigned char** xdr_ptr)
{
    return(K_oxdr(ptr, xdr_ptr));
}


/**
 *  Translates a little-endian packed Scalar into a big-endian packed Scalar or the opposite.
 *  Same behaviour as K_cxdr().
 */
 
static int K_sxdr(unsigned char* ptr, unsigned char** xdr_ptr)
{
    int     len;

    if(xdr_ptr == NULL) {
        /* intel read */
        K_xdrPACK(ptr, 0);
        XDR_rev(P_get_ptr(ptr, 0), 3, sizeof(double));
    }
    else {
        /* intel write */
        len = P_len(ptr);
        *xdr_ptr = (unsigned char*) new char[len]();
        memcpy(*xdr_ptr, ptr, len);
        len = P_get_len(ptr, 0);
        XDR_rev(P_get_ptr(*xdr_ptr, 0), 3, sizeof(double));

        K_xdrPACK(*xdr_ptr, len);
    }
}


/**
 *  Translates a little-endian packed Table into a big-endian packed Table or the opposite.
 *  Same behaviour as K_cxdr().
 */
 
static int K_txdr(unsigned char* ptr, unsigned char** xdr_ptr)
{
    int     len = 0;

    if(xdr_ptr == NULL) {
        /* intel read */
        K_xdrPACK(ptr, 0);
        K_xdrTable(ptr, 0);
    }
    else {
        /* intel write */
        len = P_len(ptr);
        *xdr_ptr = (unsigned char*) new char[len]();
        memcpy(*xdr_ptr, ptr, len);

        K_xdrTable(*xdr_ptr, 1);
        K_xdrPACK(*xdr_ptr, 1);
    }
}


/**
 *  Translates a little-endian packed VAR into a big-endian packed VAR or the opposite.
 *  Same behaviour as K_cxdr().
 */
 
static int K_vxdr(unsigned char* ptr, unsigned char** xdr_ptr)
{
    int     len;
    unsigned short    *pos;

    if(xdr_ptr == NULL) {
        /* intel read */
        K_xdrPACK(ptr, 0);

        pos = (unsigned short *) ptr;
        len = P_get_len(ptr, 0);
        XDR_rev(P_get_ptr(ptr, 0), len/sizeof(double), sizeof(double));
    }
    else {
        /* intel write */
        len = P_len(ptr);
        *xdr_ptr = (unsigned char*) new char[len]();
        memcpy(*xdr_ptr, ptr, len);
        len = P_get_len(ptr, 0);
        XDR_rev(P_get_ptr(*xdr_ptr, 0), len/sizeof(double), sizeof(double));

        K_xdrPACK(*xdr_ptr, len);
    }
}

//// non-static functions ////

/**
 *  Translates a short int from little-endian to big-endian or the other way round (the translation is symmetrical ?).
 *  
 *  @param [in, out]    a   unsigned char*  pointer to a short int
 *  
 */
void K_xdrPINT(unsigned char* a)
{
    XDR_rev(a, 1, sizeof(unsigned short));
}


/**
 *  Translates a long int from little-endian to big-endian or the other way round.
 *  
 *  @param [in, out]    a   unsigned char*  pointer to a long int. 
 *                                          in: little-endian, out:big-endian
 */
void K_xdrPLONG(unsigned char* a)
{
    XDR_rev(a, 1, sizeof(long));
}

/**
 *  Table of function pointers, one function for each object type. 
 *  Each function converts an IODE packed object from little-endian architecture to big-endian architecture and vice-versa.
 *    
 */

int (*K_xdrobj[])(unsigned char*, unsigned char**) = {
    K_cxdr,
    K_exdr,
    K_ixdr,
    K_lxdr,
    K_sxdr,
    K_txdr,
    K_vxdr,
    K_oxdr
};

#endif
