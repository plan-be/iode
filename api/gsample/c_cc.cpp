/**
 *  @header4iode
 *
 *  GSample compiler.
 *
 *  A GSample (or generalised Sample) defines groups of periods and files on which
 *  the tables formulas are to be calculated.
 *
 *  See https://iode.plan.be/doku.php?id=sample_d_impression for more details.
 *
 *  Formal definition of a GSample (tentative)
 *  ------------------------------------------
 *      gsample    ::= gsample_n[';'gsample_n...]
 *      gsample_n  ::= gsample_1[repetition['*'['-']increment]]
 *      repetition ::= integer
 *      increment  ::= integer
 *
 *      gsample_1  ::= period_ops [file_ops]
 *      period_ops ::= period_op | '(' period_op ';' period_op... ')'
 *      period_op  ::= period [opp period] ['>' shift] ['<' shift]
 *      period     ::= integer[periodicity period] |
 *                      'EOS' | 'BOS' | 'NOW' | 'EOS1' | 'BOS1' |'NOW1'
 *      shift      ::= 0 | integer
 *      opp        ::= '-' | '--' | '/' | '//' | '+' | '^' | '~' | '='
 *
 *      file_ops   ::= '[' file_op | file_op ';' file_op ']'
 *      file_op    ::= file [opf file]
 *      file       ::= integer
 *      opf        ::= '+' | '-' | '/' | '+' | '^'
 *
 *  Examples
 *  --------
 *  Various examples can be found here: https://iode.plan.be/doku.php?id=sample_d_impression or in Table_CALC.md.
 *
 *
 *  List of functions
 *  -----------------
 *      std::vector<COL> compile_gsample(char* gsample)                    GSample compiler
 *      std::string col_to_text(const COL& column, const std::string& str, int nb_names)  Constructs text for a table cell containing "#"
 *      void add_tbl_column(std::vector<COL>& columns)                    Adds a new COL to the vector
 *      int tbl_find_mode(const std::vector<COL>& columns, int* mode, int type)
 *
 */
#include "api/iode_scr4.h"
#include "scr4/date/s_prodt.h"

#include "api/pch.h"
#include "api/k_lang.h"
#include "api/utils/yy.h"
#include "api/objs/kdb.h"
#include "api/objs/variables.h"
#include "api/gsample/gsample.h"


// Function declarations
static void apply_file(COL* cl, const FIL& file);
static void calculate_period_now(Period *per);
static int read_long_period(YYTokenizer& tok);
static int read_period(YYTokenizer& tok, Period* per);
static std::vector<COL> read_yy_stream(YYTokenizer& tok);
static int calculate_sub_period();
static int read_repetition(YYTokenizer& tok, REP* rep);
static int read_one_file(YYTokenizer& tok, FIL& fil);
static bool read_files(YYTokenizer& tok, std::vector<FIL>& files);
static void shift_periods(std::vector<COL>& columns, int key, int nb);
static void construct_columns(std::vector<COL>& columns, const std::vector<COL>& columns_to_add, const std::vector<FIL>& files,
    REP* rep, int shiftdir, int shiftval);
static std::vector<COL> read_columns(YYTokenizer& tok);


// GSample tokens -- may be expanded
static const std::vector<TokenKeyword> COL_KEYWS =
{
    { "[",    COL_OBRACK },
    { "]",    COL_CBRACK },
    { "(",    COL_OPAR },
    { ")",    COL_CPAR },
    { ":",    COL_COLON },
    { ";",    COL_COMMA },
    { "*",    COL_DOT },
    { "<",    COL_SHIFTL },
    { ">",    COL_SHIFTR },

    { "-",    COL_DIFF },
    { "--",   COL_MDIFF },
    { "~",    COL_MEAN },  /* ^ */
    { "^",    COL_MEAN },  /* ^ */
    { "+",    COL_ADD },
    { "=",    COL_BASE },
    { "/",    COL_GRT },
    { "//",   COL_MGRT },

    { "EOS",   COL_EOS },
    { "EOSM",  COL_EOS },
    { "EOSQ",  COL_EOS },
    { "EOSW",  COL_EOS },

    { "EOS1",   COL_EOS1 },
    { "EOSM1",  COL_EOS1 },
    { "EOSQ1",  COL_EOS1 },
    { "EOSW1",  COL_EOS1 },

    { "BOS",   COL_BOS },
    { "BOSM",  COL_BOS },
    { "BOSQ",  COL_BOS },
    { "BOSW",  COL_BOS },

    { "BOS1",   COL_BOS1 },
    { "BOSM1",  COL_BOS1 },
    { "BOSQ1",  COL_BOS1 },
    { "BOSW1",  COL_BOS1 },

    { "NOW",   COL_NOW },
    { "NOWM",  COL_NOW },
    { "NOWQ",  COL_NOW },
    { "NOWW",  COL_NOW },

    { "NOW1",   COL_NOW1 },
    { "NOWM1",  COL_NOW1 },
    { "NOWQ1",  COL_NOW1 },
    { "NOWW1",  COL_NOW1 },

    { "PER",  COL_PER },
    { "P",    COL_PER },

    { "S",    COL_SUBPER },
    { "SUB",  COL_SUBPER }

};

/*
    Compile un GSample (définitions des colonnes à imprimer).

    Cette définition contient une liste de périodes, éventuellement affectées
    d'une opération (taux de croissance, différence...)  appliquées à des fichiers représentés
    ici  par  leurs  numéros d'ordre.

    Chaque période est séparée de la suivante par une virgule ou un point-virgule.
    Une colonne ou un groupe de colonnes peut Ûtre répétée : il suffit de placer après
    la  définition de la colonne ou du groupe de colonnes un double-point (":")
    suivi du nombre de répétitions souhaité.

    La définition des fichiers est optionnelle et est placée
    entre crochets. Elle s'applique à toute la définition de
    période  qui  précède.  Les opérations possibles sur les
    fichiers sont :

	- valeur absolue                        (1)
	- différence                            (1-2)
	- différence en pourcents               (1/2)
	- somme                                 (1+2)
	- moyenne                               (1^2)

    Les opérations sur les périodes sont :

	- valeur (75)
	- taux de croissance sur une ou plusieurs périodes (75/74, 75/70)
	- taux de croissance moyen (75//70)
	- différence (75-74, 75-70)
	- différence moyenne (75--70)
	- moyenne (75^74)
	- somme de période à période consécutives (70Q1+70Q4)
	- valeur en indice ou en base (76=70)

    La   répétition   peut  s'effectuer  avec  un  incrément
	supérieur à 1 ou < 0: il suffit de placer une étoile suivie du
    pas  après  le  nombre  de répétitions (70:3*5 = 70, 75,
    80).

	21-05-2012 : La   répétition   peut  s'effectuer  avec  un  incrément negatif.
	Dans ce cas, l'affichage se fait a l'envers (2000:3*-1 = 2000, 1999, 1998, ...)

    Exemples :
	    70, 75, 80:6  = 70:3*5, 81:5 =
			    70, 75, 80, 81, 82, 83, 84, 85

	    70/69:2       = 70/69, 71/70

	    (70, 70-69):2 = 70, 70-69, 71, 71-70,

	    70[1,2]:2*5   = 70[1], 70[2], 75[1], 75[2]

	    (70,75){1,2-1} = 70[1],75[1],70[2-1],75[2-1]

	    (70,75,(80, 80/79):2)[1,2] = 70[1], 70[2], 75[1], 75[2],
					 80[1], 80[2], 80/79[1], 80/79[2]
					 81[1], 81[2], 81/80[1], 81/80[2]

*/




/**
 *  Constructs a string based on a special table cell text value containing a "#".
 *
 *  Returns a string constructed from an atomic element
 *  of a table text cell containing the '#' character and adapted
 *  to the contents of a specific COL (periods and files).
 *
 *  col_to_string() is a sub function of col_to_text().
 *
 *  Examples
 *  --------
 *  Cell contents   ch   n  periods      files      Result
 *  #s              s    1  2020/2019    [1]        20/19[1]
 *  #T              T    1  2020/2019    [1]        2020/2019
 *  #y1             y    1  2020/2019    1          20
 *  #O              O    1  2020/2019    1          Taux de croissance
 *
 *  More details and the full syntax can be found in the IODE manual: see
 *  https://iode.plan.be/doku.php?id=tables#interpetation_des_cellules_de_texte
 *
 *
 *  @param [in] const COL& column       column containing the current periods, files and operations
 *  @param [in] int        ch           character following # in the cell definition (ex 'y' for "#y")
 *  @param [in] int        period_pos   position of the period to print (#y1 => 0, #y2 => 1)
 *  @param [in] int        nb_files     number of compared files in the current GSample
 *  @return std::string                 formatted table-cell text
 */
std::string col_to_string(const COL& column, int ch, int period_pos, int nb_files)
{
    char result[30] = {};
    const Period* period;

    if(U_is_in(ch, "yYpPrRnNmMoO"))
    {
        if(column.cl_opy == COL_NOP && period_pos == 1)
            return result;

        period = &column.cl_per[period_pos];
        if(U_is_in(ch, "PpMmRrNn") && period->periodicity == 'Y')
            return result;

        switch(ch)
        {
            case 'y':
                sprintf(result, "%02ld", period->year % 100L);
                break;
            case 'Y':
                sprintf(result, "%04ld", period->year);
                break;
            case 'p':
                result[0] = SCR_lower_char(period->periodicity);
                break;
            case 'P':
                result[0] = period->periodicity;
                break;
            case 'M':
            case 'm':
                if(period->periodicity != 'M')
                    goto Roman;
                strcpy(result, KLG_MONTHS[period->step - 1][K_LANG]);
                if(ch == 'm')
                    result[3] = 0;
                break;
Roman:
            case 'r':
            case 'R':
                if(!U_is_in(period->periodicity, "QM"))
                    goto Number;
                strcpy(result, KLG_ROM[period->step - 1]);
                if(SCR_is_lower(ch))
                    SCR_lower((unsigned char*) result);
                break;
Number:
            case 'n':
            case 'N':
                sprintf(result, "%ld", period->step);
                break;
            case 'o':
                if(column.cl_opy == COL_NOP)
                    return result;
                strcpy(result, COL_OPERS[column.cl_opy - COL_NOP]);
                break;
            case 'O':
                if(column.cl_opy == COL_NOP)
                    return result;
                strcpy(result, KLG_OPERS_TEXTS[column.cl_opy - COL_NOP][K_LANG]);
                break;
        }
        return result;
    }

    if(U_is_in(ch, "fF"))
    {
        if(nb_files < 2)
            return result;

        if(column.cl_opf == COL_NOP)
            sprintf(result, "[%d]", column.cl_fnb[0]);
        else
            sprintf(result, "[%d%s%d]", column.cl_fnb[0],
                    COL_OPERS[column.cl_opf - COL_NOP], column.cl_fnb[1]);
    }

    return result;
}

/**
 *  The recursive function col_to_text() returns a string
 *  constructed from a Table text cell containing the '#' character. The result
 *  depends on the contents of the specific COL (periods and files) passed as argument.
 *
 *
 *  @param [in] const COL& column       column containing the current periods, files and operations
 *  @param [in] const std::string& str  contents of a table cell of type "text"
 *  @param [in] int nb_names            number of files compared in the current GSample
 *  @return std::string                 expanded table-cell text
 *
 */

std::string col_to_text(const COL& column, const std::string& str, int nb_names)
{
    std::string result;

    for(size_t i = 0; i < str.size(); i++)
    {
        if(str[i] != '#')
        {
            result += str[i];
            continue;
        }

        int op = (i + 1 < str.size()) ? str[i + 1] : 0;
        int n = 0;
        if(!U_is_in(op, "yYpPrRnNmMfFoOtTsS"))
            continue;

        i++;
        if(i + 1 < str.size() && U_is_in(str[i + 1], "12"))
        {
            n = str[i + 1] - '1';
            i++;
        }

        if(U_is_in(op, "sStT"))
        {
            std::string replacement;
            if(op == 's')      replacement = "#t#f";
            else if(op == 'S') replacement = "#T#F";
            else if(op == 't') replacement = "#y1#P1#n1#o1#y2#P2#n2";
            else               replacement = "#Y1#P1#n1#o1#Y2#P2#n2";
            result += col_to_text(column, replacement, nb_names);
        }
        else
            result += col_to_string(column, op, n, nb_names);
    }

    return result;
}

/**
 *  Adds a new COL struct to the std::vector<COL> (list of periods in a GSample).
 *
 *  @param [in, out] std::vector<COL>& columns  vector receiving a new COL
 *
 */

void add_tbl_column(std::vector<COL>& columns)
{
    columns.emplace_back();
}


/**
 *  Copies the content of a FIL struct into a COL struct.
 *
 *  @param [in, out]  COL*  cl  COL to update
 *  @param [in]       FIL&  fil  FIL to copy to cl
 *  @return
 *
 */

static void apply_file(COL* cl, const FIL& file)
{
    if(cl->cl_fnb[0] != 0)
        return;

    cl->cl_fnb[0] = file.fl_1;
    cl->cl_fnb[1] = file.fl_2;
    cl->cl_opf = file.fl_op;
}


/**
 *  Constructs the Period corresponding to TODAY in the current workspace periodicity.
 *
 *  For example, if the periodicity is Q and the date of the day is 15/4/2022, the
 *  result will be equivalent to "2002Q2".
 *
 *  @param [in, out] Period*    per   constructed Period (not allocated in the function, must exist)
 *
 */

static void calculate_period_now(Period *per)
{
    memcpy(per, &(global_ws_var->get_sample()->start_period), sizeof(Period));
    per->year = current_date_to_long() / 10000L;
    switch(per->periodicity)
    {
        case 'M' :
            per->step = (current_date_to_long() / 100) % 100;
            break;
        case 'Q' :
            per->step = 1 + ((current_date_to_long() / 100) % 100 - 1) / 3;
            break;
        case 'W' :
            per->step = DT_week_number(current_date_to_long());
            if(per->step == 0)
            {
                per->year--;
                per->step = 53;
            }
            break;
        case 'Y' :
        default :
            break;
    }
}


// Lit un long ou P ou PER et retourne la valeur ou -1 en cas d'erreur

/**
 *  Reads "P", "PER", "S", "SUB" or a number on a YY stream and returns
 *  the sub period corresponding position.
 *
 *      P or PER -> number of sub periods in the current periodicity
 *      S or SUB -> sub period of the current date in the current periodicity
 *      number   -> indicates a sub period position
 *
 *  @param [in] YYTokenizer& tok YY stream
 *  @return     int             sub period position
 *
 */

static int read_long_period(YYTokenizer& tok)
{
    int     keyw = tok.lex();

    if(keyw == YY_LONG)
        return(tok.long_value());
    else if(keyw == COL_PER)
        return(get_nb_periods_per_year(global_ws_var->get_sample()->start_period.periodicity));
    else if(keyw == COL_SUBPER)
        return(calculate_sub_period());
    else
        return -1;
}


/**
 *  Reads a GSample valid period on the YY stream tok.
 *
 *  Syntax:  Period[Pppp][<n|>n]
 *  where
 *      Period ::= {yyyy | yy | EOS | EOS1 | BOS | BOS1 | NOW | NOW1} (year or position in sample)
 *      P      ::= {Y|Q|M|W}  (periodicity)
 *      ppp    ::= integer   (sub period)
 *      n      ::= integer   (shift)
 *
 *  @param [in] YYTokenizer& tok open YY stream
 *  @param [in] Period* per     pointer to the resulting period
 *  @return     int             0 on success, -1 on error
 *
 */

static int read_period(YYTokenizer& tok, Period* per)
{
    int     ch, ch1, pos, sign = 1, keyw, shiftval;

    per->periodicity = 'Y';
    per->year = 1970;
    per->step = 1;

    // Syntaxe : year[Pper][<n] ex 2000Y1<5  == 1995Y1
    //    ou     year[Pper][>n] ex 2000Y1>5  == 2005Y1

    // 1. year
    keyw = tok.lex();
    switch(keyw)
    {
        case YY_LONG :
            per->year = tok.long_value();
            if(per->year < 50) per->year += 2000;
            else if(per->year < 200) per->year += 1900;
            break;

        case COL_EOS :
            memcpy(per, &(global_ws_var->get_sample()->end_period), sizeof(Period));
            break;

        case COL_EOS1 :
            memcpy(per, &(global_ws_var->get_sample()->end_period), sizeof(Period));
            per->step = 1;
            break;

        case COL_BOS :
            memcpy(per, &(global_ws_var->get_sample()->start_period), sizeof(Period));
            break;

        case COL_BOS1 :
            memcpy(per, &(global_ws_var->get_sample()->start_period), sizeof(Period));
            per->step = 1;
            break;

        case COL_NOW :
            calculate_period_now(per);
            break;

        case COL_NOW1 :
            calculate_period_now(per);
            per->step = 1;
            break;

        default :
            return -1;
    }

    // 2. Pper
    ch1 = ch = tok.get_char();
    if(ch1 >= 'a' && ch1 <= 'z')
        ch1 += 'A' - 'a';

    pos = get_pos_in_char_array((char*) periodicities.c_str(), ch1);
    if(pos >= 0)
    {
        per->periodicity = ch1;
        if(tok.lex() != YY_LONG)
            return -1;

        per->step = tok.long_value();
        if(per->step < 1 || per->step > L_Period_NB[pos])
            return -1;

        tok.skip_spaces();
        ch = tok.get_char();       // read next char
    }

    // 3. <n ou >n avec possible répétition (<0>1 ou <0>N comptent pour la seule période courante)
nextshift:
    if(!U_is_in(ch, "<>"))
    {
        tok.unget_char(ch);
        return 0;
    }

    if(ch == '<')
        sign = -1;
    else
        sign = 1;

    shiftval = read_long_period(tok);
    if(shiftval < 0)
        return -1;

    if(shiftval == 0)
    {
        if(sign > 0)
            per->step = get_nb_periods_per_year(per->periodicity);
        else
            per->step = 1;
    }
    else
    {
        Period pertmp = per->shift(sign * shiftval);
        per->year = pertmp.year;
        per->periodicity = pertmp.periodicity;
        per->step = pertmp.step;
    }

    // Lit la suite des <> s'il y en a pour pouvoir écrire 2000Q5<0>1/2000Q5<0 => 2000Q2/2000Q1
    tok.skip_spaces();
    ch	= tok.get_char(); // Lit la suite
    goto nextshift;

    return 0;
}


/**
 *  Reads a period or an operation on 2 periods on an YY stream.
 *
 *  Syntax:  per1 [op per2]
 *  where
 *      per1 and per2 : see read_period()
 *      op : "" or one of "-" "--" "~" "^" "+" "=" "/" "//" (see iode manual)
 *
 *  @param [in, out] YYTokenizer& tok YY stream
 *  @return          std::vector<COL>           compiled column
 *
 */

static std::vector<COL> read_yy_stream(YYTokenizer& tok)
{
    Period  per;
    std::vector<COL> columns;
    int     op;

    if(read_period(tok, &per))
        return {};

    add_tbl_column(columns);
    columns[0].cl_opy = COL_NOP;
    memcpy(&(columns[0].cl_per[0]), &per, sizeof(Period));

    // do not consider '//' as the beginning of a comment but as the operator COL_MGRT
    // NOTE: as with the scr4 global YY_COMMENT2, the previous value is only restored
    //       if an operator is read
    bool double_slash_comments = tok.has_double_slash_comments();
    tok.set_double_slash_comments(false);

    op = tok.lex();
    if(op <= COL_NOP || op >= COL_LAST_OP)
    {
        tok.unread();
        return columns;
    }

    tok.set_double_slash_comments(double_slash_comments);

    columns[0].cl_opy = op;

    if(read_period(tok, &per))
        return {};
    memcpy(&(columns[0].cl_per[1]), &per, sizeof(Period));
    return columns;
}


/**
 *  Calculates the sub period corresponding to the current date in the
 *  workspace periodicity.
 *
 *  @return int    current sub period
 *
 */

static int calculate_sub_period()
{
    Period  *per;
    int     p;

    per = &(global_ws_var->get_sample()->start_period);

    switch(per->periodicity)
    {
        case 'M' :
            return((current_date_to_long() / 100) % 100);
        case 'Q' :
            return(1 + ((current_date_to_long() / 100) % 100 - 1) / 3);
        case 'W' :
            p = DT_week_number(current_date_to_long());
            if(p == 0)
                p = 53;
            return(p);
        case 'Y' :
        default :
            return(1);
    }
}



/**
 *  Reads an optional repetition factor in a GSample.
 *
 *  Syntax : [:n[*[-]incr]]
 *
 *  @param [in]  YYTokenizer& tok YY stream
 *  @param [out] REP*    rep    number of repetitions (n) and increment (incr)
 *  @return      int            0 on success, -1 on syntax error
 *
 */

static int read_repetition(YYTokenizer& tok, REP* rep)
{
    int	sign = 1;
    int	keyw;

    rep->r_incr = 1;

    // Syntax : [:n[*[-]incr]]
    // 1. partie (optionnelle) n
    rep->r_nb = read_long_period(tok);
    if(rep->r_nb < 0)
        return -1;

    // 2. partie optionnelle :[-]incr
    if(tok.lex() != COL_DOT)
    {
        tok.unread();
        return 0;
    }

    keyw = tok.lex();
    // incrément négatif si -
    if(keyw == COL_DIFF)
        sign = -1;
    else
        tok.unread();

    rep->r_incr = read_long_period(tok);
    if(rep->r_incr < 0)
        return -1;

    rep->r_incr *= sign;
    return 0;
}


/**
 *  Reads one FILE operation in a GSample (containing optionnaly an operator and a second file).
 *
 *  Syntax:
 *      file_op ::= file1 [op file2]
 *      where
 *           op is +, -, /, ~, ^ or =
 *           file1 and file2 are integers
 *
 *  Example:  1/2
 *
 *  @param [in] YYTokenizer& tok YY stream
 *  @param [in] FIL*        fil  struct containing the file numbers and an opt. operator
 *  @return     int         0 on success, -1 on syntax error
 *
 */

static int read_one_file(YYTokenizer& tok, FIL& file)
{
    file.fl_op = COL_NOP;
    file.fl_2  = 0;
    if(tok.lex() != YY_LONG)
        return -1;

    if(tok.long_value() < 1 || tok.long_value() > 10)
        return -1;

    file.fl_1 = (short) tok.long_value();
    int op = tok.lex();
    if(op != COL_ADD && op != COL_DIFF && op != COL_GRT && op != COL_MEAN && op != COL_BASE)
    {
        tok.unread();
        return 0;
    }

    file.fl_op = op;
    if(tok.lex() != YY_LONG)
        return -1;

    file.fl_2 = (short)tok.long_value();
    return 0;
}


/**
 *  Reads in a GSample a list of FILE operations surrounded by brackets [].
 *
 *  Syntax:
 *      file_op_1;file_op_2...]
 *      where
 *           file_op_1 is defined in read_one_file()
 *
 *  Example:  [1/2;1;2]
 *
 *  @note The opening bracket is read before the call but the closing bracket
 *  is read by the function.
 *
 *  @param [in] YYTokenizer& tok YY stream
 *  @param [out] std::vector<FIL>& fils  file references and operators
 *  @return      int                    0 on success, -1 on error
 */

static bool read_files(YYTokenizer& tok, std::vector<FIL>& files)
{
    while(1)
    {
        FIL file;
        if(read_one_file(tok, file))
        {
            files.clear();
            return false;
        }
        files.push_back(file);

        switch(tok.lex())
        {
            case COL_COMMA :
                break;
            case COL_CBRACK :
                return true;
            default :
                files.clear();
                return false;
        }
    }
}


/**
 *  Modifies a partial GSample by shifting all periods by nb positions
 *  to the left (COL_SHIFTL)or the right (COL_SHIFTR) according to the value of key.
 *
 *  Examples
 *      2000Q3/2000Q1<2              === 2000Q1/1999Q3
 *      2000Q3/2000Q1>1              === 2000Q4/2000Q2
 *      2000Q1<0 or 2000Q3<0 or ...  === 2000Q1
 *      2000Q3>0 or 2000Q4>0 or ...  === 2000Q4
 *
 *  @param [in, out] std::vector<COL>& columns  partial compiled GSample
 *  @param [in]      int     key    period shift direction: COL_SHIFTL or COL_SHIFTR
 *  @param [in]      in      nb     if not 0: nb of period to shift
 *                                  if 0 and key == COL_SHIFTL: shift to the 1st period of the year
 *                                  if 0 and key == COL_SHIFTR: shift to the last period of the year
 *
 */

static void shift_periods(std::vector<COL>& columns, int key, int nb)
{
    Period  per;

    for(COL& column : columns)
    {
        if(nb == 0)
        {
            if(key == COL_SHIFTR)
                column.cl_per[0].step = column.cl_per[1].step = get_nb_periods_per_year(column.cl_per[0].periodicity);
            else
                column.cl_per[0].step = column.cl_per[1].step = 1;
        }
        else
        {
            if(key == COL_SHIFTL)
                nb = -nb;
            per = column.cl_per->shift(nb);
            column.cl_per[0] = per;
            if(column.cl_opy != COL_NOP)
            {
                per = column.cl_per[1].shift(nb);
                column.cl_per[1] = per;
            }
        }
    }
}


/**
 *  Completes the construction of a GSample compiled form.
 *
 *  Given columns_to_add (result of a partial GSample compilation,
 *  for ex. "2000:5[1;2]" in "2000:5[1;2];2000/1999:5"), adds it to the global GSample
 *  compiled struct cls.
 *
 *  The cltmp is added to cols rep->r_nb times * fils.size() times.
 *  If cltmp comes from "2000:5[1;2]", adds 5 * 2 the std::vector<COL> in cltmp to the global cols.
 *
 *  See more examples in read_columns().
 *
 *  @param [in, out] std::vector<COL>& columns         resulting columns
 *  @param [in]      const std::vector<COL>& columns_to_add  compiled GSample to append
 *  @param [in]      std::vector<FIL>& fils  file operations on which cltmp must be applied
 *  @param [in]      REP*   rep         repetition format (n * m)
 *  @param [in]      int    shiftdir    unused ? Replaced by shift_periods() ?
 *  @param [in]      int    shiftval    unused ? id.
 *
 */

static void construct_columns(std::vector<COL>& columns, const std::vector<COL>& columns_to_add,
    const std::vector<FIL>& files,
    REP* rep, int shiftdir, int shiftval)
{
    Period  per;

    // if no file operation was specified, use a default value
    std::vector<FIL> file_operations;
    if(files.empty())
        file_operations.push_back(FIL());
    else
        file_operations = files;

    if(rep->r_nb == 0)
    {
        rep->r_nb   = 1;
        rep->r_incr = 1;
    }

    // Repetitions
    for(int i = 0; i < rep->r_nb; i++)
    {
        for(const COL& source_column : columns_to_add)
        {
            for(const FIL& file : file_operations)
            {
                columns.push_back(source_column);
                COL& column = columns.back();
                column.cl_per[0] = column.cl_per[0].shift(i * rep->r_incr);
                if(column.cl_opy != COL_NOP && column.cl_opy != COL_BASE)
                    column.cl_per[1] = column.cl_per[1].shift(i * rep->r_incr);
                if(column.cl_fnb[0] == 0)
                    apply_file(&column, file);
                else
                    break;
            }
        }
    }

    // Shift
    if(shiftdir)
    {
        for(COL& column : columns)
        {
            if(shiftval == 0)
            {
                if(shiftdir == COL_SHIFTR)
                    column.cl_per[0].step = column.cl_per[1].step = get_nb_periods_per_year(column.cl_per[0].periodicity);
                else
                    column.cl_per[0].step = column.cl_per[1].step = 1;
            }
            else
            {
                if(shiftdir == COL_SHIFTL)
                    shiftval = -shiftval;
                per = column.cl_per[0].shift(shiftval);
                column.cl_per[0] = per;
                if(column.cl_opy != COL_NOP)
                {
                    per = column.cl_per[1].shift(shiftval);
                    column.cl_per[1] = per;
                }
            }
        }
    }
}


/**
 *  Recursive function to compile a GSample.
 *  Returns a vector containing the column definitions.
 *
 *  @param [in, out] YYTokenizer& tok YY stream
 *  @return          std::vector<COL>           compiled columns
 *
 *  Example 1
 *  ---------
 *  Compile the GSample
 *      "2000:5[1;2];2000/1999:2"
 *
 *  There are 2 sub GSample's separated by a ';'
 *      "2000:5[1;2]"
 *      "2000/1999:2"
 *
 *  First, read_columns() will read the string until reaching ';' or the end of the string, in this case "2000:5[1;2]".
 *  It will create during the process:
 *      - cltmp : period(s) + operation on period
 *      - fils  : file(s) + operation on files
 *      - rep   : repetition factor + increment
 *
 *  Next, fils and rep having been read, construct_columns() is called to add
 *  columns_to_add to the final columns vector.
 *  In this case, cltmp is repeated 5 times (rep.r_nb) x 2 (fils.size())
 *  and these columns are stored in cls.
 *
 *  Next, the remaining string "2000/1999;5" is compiled and added to cls the same way.
 *  This time however, there are only 2 new columns added to cltmp (1 file x 2 periods).
 *
 *  The final result contains 7 columns.
 *
 *  Example 2
 *  ---------
 *  GSample : "(99Y1;2000Y1;2000Y1/1999Y1)[1;2]:2"
 *
 *  In this case, read_columns() is called recursively and the total number
 *  of columns will be 3 x 2 x 2 = 12.
 *
 *  Example 3
 *  ---------
 *  GSample : "(99:3;2000/99:3)[1;2]:2"
 *
 *  Again, read_columns() is called recursively and the total number
 *  of columns will be (3 + 3) x 2 x 2 = 24.
 *
 */

static std::vector<COL> read_columns(YYTokenizer& tok)
{
    std::vector<COL> columns;
    std::vector<COL> columns_to_add;
    int     key, sign = 1, shiftdir = 0, shiftval;
    REP     rep;
    std::vector<FIL> files;

    rep.r_nb = 0;
    while(1)
    {
        key = tok.lex();
        switch(key)
        {
            case YY_LONG :      // -2
            case COL_BOS:       // 8
            case COL_EOS:       // 9
            case COL_NOW:       // 10
            case COL_BOS1:      // 11
            case COL_EOS1:      // 12
            case COL_NOW1:      // 13
                if(!columns_to_add.empty())
                    goto err;
                tok.unread();
                // Reads a period or an operation on 2 periods
                columns_to_add = read_yy_stream(tok);
                if(columns_to_add.empty())
                    goto err;
                break;

            case COL_OPAR :     // 3 '('
                if(!columns_to_add.empty())
                    goto err;
                // read_columns() -> recursive function to compile a GSample
                columns_to_add = read_columns(tok);
                if(columns_to_add.empty())
                    goto err;
                break;

            case COL_COLON :    // 5 ':'
                if(columns_to_add.empty())
                    goto err;
                if(rep.r_nb > 0)
                    goto err;
                // Reads a repetition factor
                if(read_repetition(tok, &rep))
                    goto err;
                break;

            case COL_OBRACK :   // 1 '['
                if(columns_to_add.empty())
                    goto err;
                if(!files.empty())
                    goto err;
                // Reads in a GSample a list of FILE operations surrounded by brackets []
                if(!read_files(tok, files))
                    goto err;
                break;

            case COL_COMMA :    // 6 ';'
            case COL_CPAR :     // 4 ')'
            case YY_EOF :       // -1
                if(columns_to_add.empty())
                    goto err;
                // Given a partial GSample compilation,
                //  adds it to the global GSample compiled struct cls.
                //  The cltmp is added to cols rep->r_nb times * fils.size() times.
                construct_columns(columns, columns_to_add, files, &rep, 0, 0);
                files.clear();
                rep.r_nb = 0;
                columns_to_add.clear();
                shiftdir = 0;
                if(key != COL_COMMA)
                    return columns;
                break;

            case COL_SHIFTL:    // 29 '<'
            case COL_SHIFTR:    // 30 '>'
                if(columns_to_add.empty())
                    goto err;
                // Reads "P", "PER", "S", "SUB" or a number returns the sub period
                // corresponding position
                shiftval = read_long_period(tok);
                if(shiftval < 0)
                    goto err;
                shiftdir = key;
                // Modifies a partial GSample by shifting all periods by nb positions
                shift_periods(columns_to_add, shiftdir, shiftval);
                break;

            default :
                goto err;
        }
    }

err:
    return {};
}


/**
 *  GSample compiler.
 *
 *  @param [in]     char*   gsample text representing a GSample
 *  @return         std::vector<COL>            compiled columns; empty on error
 *
 */

std::vector<COL> compile_gsample(char* gsample)
{
    if(gsample == nullptr)
        return {};

    YYTokenizer tok(gsample, YY_MEM, COL_KEYWS);
    if(!tok.is_open())
        return {};
    tok.set_case_sensitive(true);

    std::vector<COL> columns = read_columns(tok);

    // When no file is specified in a COL, force file nb 1 (i.e. workspace) and no operation on files
    for(COL& column : columns)
    {
        if(column.cl_fnb[0] != 0)
            continue;
        column.cl_fnb[0] = 1;
        column.cl_fnb[1] = 0;
        column.cl_opf = COL_NOP;
    }

    return columns;
}


/**
 *  Analyses the columns and sets 1 in the vector mode (normally tbl_mode)
 *  for each operation found in cls. Only the operations between COL_DIFF and COL_BASE
 *  are saved.
 *
 *  The aim is to prepare the texts to be printed below a table in the "MODE" TableLine's.
 *
 *  @note The same vector is used for the operations on periods and on files (TODO: check why)
 *
 *  @param [in]      const std::vector<COL>& columns  compiled GSample
 *  @param [in, out] int*    mode    boolean vector containing a 1 for each operation found in cls (COL_DIFF, COL_GRT...)
 *  @param [in]      int     type    0: search in period operations,
 *                                   1: search in file operations
 *                                   2: search in both
 *  @return          int             0 if no operation found, 1 else
 *
 */

int tbl_find_mode(const std::vector<COL>& columns, int* mode, int type)
{
    int nb = 0;

    memset(mode, 0,  MAX_MODE * sizeof(int));
    for(const COL& column : columns)
    {
        /* 0 ou 2 ==> years */
        if(type % 2 == 0)
        {
            if(column.cl_opy >= COL_DIFF && column.cl_opy <= COL_BASE)
                mode[column.cl_opy - COL_DIFF] = 1;
            nb = 1;
        }

        /* 1 ou 2 ==> files */
        if(type > 0)
        {
            if(column.cl_opf >= COL_DIFF && column.cl_opf <= COL_BASE)
                mode[column.cl_opf - COL_DIFF] = 1;
            nb = 1;
        }
    }

    /* nb = 0 : pas d'opération, = 1 : ops */
    return(nb);
}
