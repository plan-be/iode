#pragma once
#include "api/iode_scr4.h"

#include "api/pch.h"
#include "api/utils/yy.h"
#include "api/b_errors.h"
#include "api/time/period.h"
#include "api/time/sample.h"
#include "api/objs/kdb.h"
#include "api/objs/comments.h"
#include "api/objs/variables.h"
#include "api/io/dif.h"


/*---------------- DEFINE -------------------------*/

#define ASC_SMPL    1

/*---------------- ENUMS -------------------------*/

enum IodeImportFormat
{
    IMPORT_ASCII,
    IMPORT_ROT_ASCII,
    IMPORT_DIF,
    IMPORT_BISTEL,
    IMPORT_NIS,
    IMPORT_GEM,
    IMPORT_PRN,
    IMPORT_TXT
};

const static int IODE_NB_IMPORT_FORMATS = 8;

/*---------------- GLOBALS -------------------------*/

inline std::vector<std::string> IMP_rule;   // Rules read in a rule file
inline std::vector<std::string> IMP_pat;    // Patterns read in a rule file (// to IMP_rule)
inline int IMP_trace = 0;                   // If not null, saves a trace of the object name modifications

// Keywords recognized by YYTokenizer::lex() in the ASCII and rotated ASCII variable files
inline const std::vector<TokenKeyword> ImportObjsASCII_KEYS = {
    { "sample",   ASC_SMPL }
};

// Keywords recognized by YYTokenizer::lex() in the DIF (and Bistel) files
inline const std::vector<TokenKeyword> ImportObjsDIF_KEYS = {
    { "EOD",           DIF_EOD },
    { "TABLE",         DIF_TABLE },
    { "VECTORS",       DIF_VECTORS },
    { "TUPLES",        DIF_TUPLES },
    { "DATA",          DIF_DATA },
    { "BOT",           DIF_BOT },
    { ",",             DIF_COMMA },
    { "V",             DIF_V }
};

/*---------------- CLASSES ------------------ */

// ---- Import Variables ----

struct ImportVarFromFile {
    std::vector<TokenKeyword> imp_keys;                                                // keywords recognized by YYTokenizer::lex()
    bool read_variable_implemented = true;                                          // true: read_variable() is used, false: read_numerical_value()
    virtual ~ImportVarFromFile() = default;
    virtual int read_header(YYTokenizer& tok, Sample* smpl) { return 0; }                          // method to read the header of the input file
    virtual int read_variable(YYTokenizer& tok, char* iname, int nb, double* vector) { return 0; }           // method to read full variable (i.e. a name + a series of values)
    virtual int read_numerical_value(YYTokenizer& tok, char* iname, int* shift, double* value) { return 0; }   // method to read a single numerical value (a double)
    virtual int close(void) { return 0; }                                           // method to close the input file
};


/* k_iasc.c */
struct ImportObjsASCII : public ImportVarFromFile 
{
    ImportObjsASCII() 
    {
        imp_keys = ImportObjsASCII_KEYS;
        read_variable_implemented = true;
    }

    int read_header(YYTokenizer& tok, Sample* smpl) override;
    int read_variable(YYTokenizer& tok, char* iname, int nb, double* vector) override;
};

/* k_irasc.c */
class ImportObjsRevertASCII : public ImportVarFromFile 
{
    std::vector<std::string> RASC_toc;  // List of VARs in the rotated ASCII file (following the sample defn).
    int RASC_cv = 0;        // current variable
    int RASC_cy = 0;        // current period

public:
    ImportObjsRevertASCII()
    {
        imp_keys = ImportObjsASCII_KEYS;
        read_variable_implemented = false;
    }

    int read_header(YYTokenizer& tok, Sample* smpl) override;
    int read_numerical_value(YYTokenizer& tok, char* iname, int* shift, double* value) override;
    int close(void) override;
};

/* k_idif.c */
class ImportObjsDIF : public ImportVarFromFile 
{
    Sample* DIF_smpl;
    char    DIF_freq;
    int     DIF_nl; 
    int     DIF_ny;

public:
    ImportObjsDIF()
    {
        imp_keys = ImportObjsDIF_KEYS;
        DIF_smpl = NULL;
        DIF_freq = 0;
        DIF_nl = 0; 
        DIF_ny = 0;
        read_variable_implemented = true;
    }

    int read_header(YYTokenizer& tok, Sample* smpl) override;
    int read_variable(YYTokenizer& tok, char* iname, int nb, double* vector) override;
    int close(void) override;
};

/* k_ibst.c */
class ImportObjsBST : public ImportObjsDIF 
{
    Sample  BST_smpl;
    char    BST_freq = 0;
    int     BST_nbper = 0;

public:
    ImportObjsBST() { read_variable_implemented = false; }
    int read_header(YYTokenizer& tok, Sample* smpl) override;
    int read_numerical_value(YYTokenizer& tok, char* iname, int* shift, double* value) override;
};

/* k_inis.c */
struct ImportObjsNIS : public ImportVarFromFile 
{
    ImportObjsNIS() { read_variable_implemented = true; }
    int read_header(YYTokenizer& tok, Sample* smpl) override;
    int read_variable(YYTokenizer& tok, char* iname, int nb, double* vector) override;
};

/* k_igem.c */
class ImportObjsGEM : public ImportVarFromFile 
{
    Sample  GEM_smpl;
    char    GEM_freq = 0;
    int     GEM_nbper = 0;
    char    GEM_rubr[81];
    int     GEM_nser = 0; 
    int     GEM_cser = 0; 
    int     GEM_nobs = 0;
    double* GEM_mat = NULL;

public:
    ImportObjsGEM() { read_variable_implemented = true; }
    int read_header(YYTokenizer& tok, Sample* smpl) override;
    int read_variable(YYTokenizer& tok, char* iname, int nb, double* vector) override;
    int close(void) override;
    
private:
    int GEM_name(char *);
    double GEM_read_real(YYTokenizer& tok);
    int GEM_readrubr(YYTokenizer& tok);
};

/* k_iprn.c */
struct ImportObjsPRN : public ImportVarFromFile 
{
    ImportObjsPRN() { read_variable_implemented = true; }
    int read_variable(YYTokenizer& tok, char* iname, int nb, double* vector) override;

private:
    double read_real(YYTokenizer& tok);
};

class ImportObjsTXT : public ImportVarFromFile 
{
    std::shared_ptr<std::FILE> TXT_fd;          // shared with the tokenizer (YYTokenizer::file())
    Sample  TXT_smpl;
    char    TXT_freq = 0;
    int     TXT_nbper = 0;
    int     TXT_lang = 0;

public:
    ImportObjsTXT() { read_variable_implemented = false; }
    int read_header(YYTokenizer& tok, Sample* smpl) override;
    int read_numerical_value(YYTokenizer& tok, char* iname, int* shift, double* value) override;
    int close(void) override { TXT_fd.reset(); return 0; }

private:
    int read_value(char* date, int* shift, char* tval, double* dval);
};

inline std::array<std::unique_ptr<ImportVarFromFile>, IODE_NB_IMPORT_FORMATS> import_variables = 
{
    std::make_unique<ImportObjsASCII>(),
    std::make_unique<ImportObjsRevertASCII>(),
    std::make_unique<ImportObjsDIF>(),
    std::make_unique<ImportObjsBST>(),
    std::make_unique<ImportObjsNIS>(),
    std::make_unique<ImportObjsGEM>(),
    std::make_unique<ImportObjsPRN>(),
    std::make_unique<ImportObjsTXT>()
};

// ---- Import Comments ----

struct ImportCmtFromFile
{
    std::vector<TokenKeyword> imp_keys;                                                // keywords recognized by YYTokenizer::lex()
    virtual ~ImportCmtFromFile() = default;
    virtual int read_header(char* file, int lang) { return 0; }           // method to open the input file and to read its header
    virtual int read_comment(char* name, char** cmt) { return 0; }                           // method to read full comment
    virtual int close(void) { return 0; }                                           // method to close the input file
};

class ImportCommentsASCII : public ImportCmtFromFile 
{
    std::unique_ptr<YYTokenizer> AYY;

public:
    int read_header(char* file, int lang) override;
    int read_comment(char* name, char** cmt) override;
    int close() override { AYY.reset(); return 0; }
};

class ImportCommentsBST : public ImportCmtFromFile 
{
    std::unique_ptr<YYTokenizer> FYY;
    std::unique_ptr<YYTokenizer> RYY;
    std::unique_ptr<YYTokenizer> SYY;
    KDBCommentsPtr kdb_cmt = nullptr;

public:
    ImportCommentsBST() 
    {
        imp_keys = ImportObjsDIF_KEYS;
    }

    int read_header(char* file, int lang) override;
    int read_comment(char* name, char** cmt) override;
    int close() override;

private:
    std::unique_ptr<YYTokenizer> open_file(const std::vector<TokenKeyword>& keys, char* name, char* suffix);
    char* add_ftr(char* cmt, long rubr, int lang);
    int sub_read_header(int lang);
    int DIF_long(YYTokenizer& tok, long* l_val);
    int get_niv(char* name);
};

class ImportCommentsPRN : public ImportCmtFromFile 
{
    std::unique_ptr<YYTokenizer> PYY;

public:
    int read_header(char* file, int lang) override;
    int read_comment(char* name, char** cmt) override;
    int close() override { PYY.reset(); return 0; }
};

class ImportCommentsTXT : public ImportCmtFromFile 
{
    std::unique_ptr<std::FILE, FileCloser> TXT_fd;
    Sample  TXT_smpl;
    char    TXT_freq = 0;
    int     TXT_nbper = 0;
    int     TXT_lang = 0;

public:
    int read_header(char* file, int lang) override;
    int read_comment(char* name, char** cmt) override;
    int close() override;
};

inline std::array<std::unique_ptr<ImportCmtFromFile>, IODE_NB_IMPORT_FORMATS> import_comments = 
{
    std::make_unique<ImportCommentsASCII>(),
    nullptr,                                    // No comments for ROT_ASCII
    nullptr,                                    // No comments for DIF
    std::make_unique<ImportCommentsBST>(),
    nullptr,                                    // No comments for NIS
    nullptr,                                    // No comments for GEM
    std::make_unique<ImportCommentsPRN>(),
    std::make_unique<ImportCommentsTXT>()
};

/*---------------- FUNCS -------------------------*/

/* k_imain.c */
KDBVariablesPtr IMP_InterpretVar(const std::unique_ptr<ImportVarFromFile>& impdef, char* rulefile, char* vecfile, Sample* smpl);
KDBCommentsPtr IMP_InterpretCmt(const std::unique_ptr<ImportCmtFromFile>& impdef, char* rulefile, char* cfile, int lang);
int IMP_RuleImport(int type, char* trace, char* rule, char* ode, char* asc, char* from, char* to, int fmt, int lang);

/* k_rules.c */
int IMP_readrule(char* filename);
int IMP_change(const std::vector<std::string>& rule, const std::vector<std::string>& pat, char* in, char* out);

/* k_idif.c */
int dif_read_cell(YYTokenizer& tok, char** str, double* value);
int dif_skip_to(YYTokenizer& tok, int skey);
