#pragma once
#include "api/iode_scr4.h"
#include "api/utils/tokenizer.h"

#include "api/lec/l_common.h"
#include "api/lec/l_exec_fns.h"
#include "api/lec/l_exec_ops.h"
#include "api/lec/l_exec_tfn.h"
#include "api/lec/l_exec_val.h"
#include "api/lec/l_exec_mtfn.h"


#define L_MAX_NAME  K_MAX_NAME

struct TOKEN 
{
    int     type;
    float   real_value;
    long    long_value;
    Period  period;
    char    name[L_MAX_NAME + 1];
};

// --- LEC tokens ---
inline const std::vector<TokenKeyword> L_TABLE = 
{
    { "!",            L_NOT },
    { "!=",           L_NE },
    { "(",            L_OPENP },
    { "()",           L_OCPAR },
    { ")",            L_CLOSEP },
    { "*",            L_TIMES },
    { "**",           L_EXP },
    { "+",            L_PLUS },
    { "+ ",           L_UPLUS },
    { ",",            L_COMMA },
    { "/",            L_DIVIDE },
    { ":",            L_COLON },
    { ";",            L_EOE },
    { "<",            L_LT },
    { ">=",           L_GE },
    { "<=",           L_LE },
    { "<>",           L_NE },
    { "=",            L_EQ },
    { ">",            L_GT },
    { "-",            L_MINUS },
    { "- ",           L_UMINUS },
    { "abs",          L_ABS },
    { "acf",          L_ACF },
    { "acos",         L_ACOS },
    { "and",          L_AND },
    { "app",          L_APP },
    { "appdif",       L_DAPP },
    { "asin",         L_ASIN },
    { "atan",         L_ATAN },
    { "ceil",         L_CEIL },
    { "cos",          L_COS },
    { "cosh",         L_COSH },
    { "corr",         L_CORR },
    { "covar",        L_COVAR },
    { "covar0",       L_COVAR0 },
    { "d",            L_DIFF },
    { "dapp",         L_DAPP },
    { "dlag",         L_DLAG },
    { "dln",          L_DLN },
    { "e",            L_E },
    { "euro",         L_EURO },
    { "exp",          L_EXPN },
    { "gamma",        L_GAMMA },
    { "div0",         L_DIV0 },
    { "grandom",      L_GRANDOM },
    { "grt",          L_GRT },
    { "hp",           L_HP },
    { "hpstd",        L_HPSTD },
    { "if",           L_IF },
    { "index",        L_INDEX },
    { "int",          L_INT },
    { "interpol",     L_INTERPOL },
    { "isan",         L_FNISAN },
    { "floor",        L_FLOOR },
    { "l",            L_LAG },
    { "lastobs",      L_LASTOBS },
    { "ln",           L_LN },
    { "lcount",       L_LCOUNT },
    { "lmean",        L_LMEAN },
    { "log",          L_LOG },
    { "lprod",        L_LPROD },
    { "lstderr",      L_LSTDERR },
    { "lsum",         L_LSUM },
    { "ma",           L_MAVG },
    { "mavg",         L_MAVG },
    { "max",          L_MAX },
    { "mean",         L_MEAN },
    { "min",          L_MIN },
    { "not",          L_NOT },
    { "or",           L_OR },
    { "pi",           L_PI },
    { "prod",         L_PROD },
    { "r",            L_RAPP },
    { "rad",          L_RAD },
    { "random",       L_RANDOM },
    { "round",        L_ROUND },
    { "sign",         L_SIGN },
    { "sin",          L_SIN },
    { "sinh",         L_SINH },
    { "sqrt",         L_SQRT },
    { "stddev",       L_STDDEV },
    { "stderr",       L_STDERR },
    { "sum",          L_SUM },
    { "t",            L_TIME },
    { "tan",          L_TAN },
    { "tanh",         L_TANH },
    { "urandom",      L_URANDOM },
    { "var",          L_VARIANCE },
    { "vmax",         L_VMAX },
    { "vmin",         L_VMIN },
    { "[",            L_OPENB },
    { "]",            L_CLOSEB },
    { "^",            L_EXP },
    { "i",            L_I }
};

/**
 * @brief Get total number of registered tokens.
 * 
 * @return int 
 */
inline int nb_tokens()
{
    return (int) L_TABLE.size();
}

/*---------------- CLASS LECPARSER -------------------*/

struct LecParser
{
private:
    // Private helper methods
    int lex();
    int read();
    void unread();
    int macro();
    std::string read_string();
    int getc();
    void ungetc(int ch);
    int get_int(TOKEN& token);
    int string();
    void skip();

public:
    /**
     * Opens a file or a string for reading and assigns the open stream to L_YY.
     * 
     * @param [in] filename  char*   pointer to the filename or to the string to be opened
     * @param [in] type      int     TOKEN_MEM if the LEC expression is in the string pointed to by filename
     *                               TOKEN_FILE if filename is the name of the file containing the LEC expression
     * @return               int     0 on success, -1 if the file cannot be opened
     */
    int open_all(char* filename, int type);

    /**
     * Close the current stream.
     */
    void close();

    /**
     * Main function to browse a LEC expression token by token.
     * 
     * @param[in, out]  group   - group the token read belongs to (L_FN, L_OP...) or specific token type
     *                          - L_SYNTAX_ERR if the token is not valid
     *                          - L_MACRO_ERR if the next token was an incorrect macro
     * @return          TOKEN   the token read from the stream
     */
    TOKEN read_next_token(int& group);

    /**
     * Convenience method to open a file for reading.
     * @param [in] filename  char*  name of the file to open
     * @return               int    0 on success, -1 on error
     */
    int open_file(char* filename)
    {
        return open_all(filename, TOKEN_FILE);
    }

    /**
     * Convenience method to open a string for reading.
     * @param [in] text  char*  string to parse
     * @return           int    0 on success, -1 on error
     */
    int open_string(char* text)
    {
        return open_all(text, TOKEN_MEM);
    }

    /**
     * Convenience method to open stdin for reading.
     * @return  int  0 on success, -1 on error
     */
    int open_stdin()
    {
        return open_all((char*) 0, TOKEN_STDIN);
    }
};
