#pragma once
#include "api/pch.h"
#include "api/time/period.h"
#include "api/time/sample.h"
#include "api/utils/tokenizer.h"
#include "api/objs/kdb.h"
#include "api/objs/comments.h"
#include "api/objs/equations.h"
#include "api/objs/identities.h"
#include "api/objs/lists.h"
#include "api/objs/scalars.h"
#include "api/objs/tables.h"
#include "api/objs/variables.h"


/*---------------- FUNCS ------------------ */

/**
 *  Opens an IODE ascii file for reading with a case sensitive Tokenizer. 
 *  If filename is empty or starts with '-', the standard input is read.
 *  
 *  @param [in] filename    const std::string&          name of the file (already trimmed)
 *  @param [in] keywords    std::vector<TokenKeyword>      keywords recognized by lex()
 *  @return                 std::unique_ptr<Tokenizer> open tokenizer or nullptr if the file 
 *                                                       cannot be opened
 */
inline std::unique_ptr<Tokenizer> open_ascii(const std::string& filename, 
                                               const std::vector<TokenKeyword>& keywords = {})
{
    int type = K_ISFILE(filename.c_str()) ? TOKEN_FILE : TOKEN_STDIN;
    auto tok = std::make_unique<Tokenizer>(filename, type, keywords);
    if(!tok->is_open()) 
        return nullptr;
    tok->set_case_sensitive(true);
    return tok;
}

/*---------------- GLOBALS ------------------ */

/**
 * Keywords recognized by Tokenizer::lex() in a Tables ascii file (.at).
 */
inline const std::vector<TokenKeyword> TABLE_KEYWORDS = {
    { "BOLD",         TABLE_CELL_BOLD },
    { "UNDERLINE",    TABLE_CELL_UNDERLINE },
    { "CENTER",       TABLE_CELL_CENTER },
    { "DATE",         TABLE_ASCII_LINE_DATE },
    { "DECIMAL",      TABLE_CELL_DECIMAL },
    { "DIM",          TABLE_ASCII_DIM },
    { "DIV",          TABLE_ASCII_DIVIDER },
    { "DUTCH",        TABLE_ASCII_DUTCH },
    { "ENGLISH",      TABLE_ASCII_ENGLISH },
    { "FILES",        TABLE_ASCII_LINE_FILES },
    { "FRENCH",       TABLE_ASCII_FRENCH },
    { "ITALIC",       TABLE_CELL_ITALIC },
    { "LEC",          TABLE_ASCII_CELL_LEC },
    { "LEFT",         TABLE_CELL_LEFT },
    { "LINE",         TABLE_ASCII_LINE_SEP },
    { "LINE BOLD",    TABLE_ASCII_BOLD_LINE },
    { "MODE",         TABLE_ASCII_LINE_MODE },
    { "NORMAL",       TABLE_CELL_NORMAL },
    { "RIGHT",        TABLE_CELL_RIGHT },
    { "TITLE",        TABLE_ASCII_LINE_TITLE },
    { "{",            TABLE_ASCII_OPEN },
    { "}",            TABLE_ASCII_CLOSE },
    { "-",            TABLE_ASCII_BREAK },
    { "YMIN",         TABLE_ASCII_YMIN },
    { "YMAX",         TABLE_ASCII_YMAX },
    { "ZMIN",         TABLE_ASCII_ZMIN },
    { "ZMAX",         TABLE_ASCII_ZMAX },
    { "XGRID",        TABLE_ASCII_XGRID },
    { "YGRID",        TABLE_ASCII_YGRID },
    { "BOX",          TABLE_ASCII_BOX },
    { "AXIS",         TABLE_ASCII_AXIS },
    { "ALIGN",        TABLE_ASCII_ALIGN },
    { "LAXIS",        TABLE_ASCII_LEFT_AXIS },
    { "RAXIS",        TABLE_ASCII_RIGHT_AXIS },
    { "GRLINE",       TABLE_ASCII_GRAPH_LINE },
    { "GRBAR",        TABLE_ASCII_GRAPH_BAR },
    { "GRSCATTER",    TABLE_ASCII_GRAPH_SCATTER }
};

#define SMPL 1

/**
 * Keywords recognized by Tokenizer::lex() in a Variables ascii file (.av).
 */
inline const std::vector<TokenKeyword> VARIABLE_KEYWORDS = {
    { "sample",       SMPL }
};
