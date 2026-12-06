/**
 *  @header4iode
 * 
 *  IODE report internal commands 
 *  -----------------------------
 *  Functions  related to the control flow of the reports ($msg, $return, $goto...).
 *  They are not directly acting on IODE objects or files. 
 *  
 *  They are grouped in the table B_FNS and called by RP_exec_fn().
 *  Each element of B_FNS contains for the command $goto:
 *      - the function name in CamelCase (eg. "DataCompare")
 *      - the function pointer in *non GUI* mode (RP_goto)
 *      - the function pointer in *GUI* mode (NULL because if there is no "GUI" version of $goto)
 *      - the suffix allowed or required after the function name
 *  
 *  The syntax of each function can be found in the online manual:
 *       https://iode.plan.be/doku.php?id=les_commandes_d_execution_des_rapports.
 *      
 *  All functions have the same syntax:
 *  
 *      int <function>(const std::string& arg, int unused)
 *
 *      @param [in] const std::string&  arg     parameters of the function
 *      @return     int                         return code: 0 on success
 *      
 *  Note that RP_exec_fn() calls the function with a second parameter "type" which, being
 *  not needed by these functions, is ignored. 
 */
#include "api/iode_scr4.h"
#include "scr4/scr4.h"

#include "api/pch.h"
#include "api/b_args.h"
#include "api/b_errors.h"
#include "api/k_super.h"

#include "api/report/engine/engine.h"

#ifdef _MSC_VER
    #include <direct.h>
#endif 

extern "C" int  SCR_sleep(int);


// $vseps <seps> 
int RP_vseps(const std::string& seps, int unused)
{
    std::string new_seps = seps.empty() ? std::string(";, ") : seps;
    SCR_free(RP_VSEPS);
    RP_VSEPS = (char*) SCR_stracpy((unsigned char*) new_seps.c_str());
    return 0;
}


// $repeatstring <string>
int RP_repeatstring(const std::string& buf, int unused)   /* JMP 06-06-99 */
{
    // removes the spaces (as SCR_sqz())
    std::string rpt_str = buf;
    rpt_str.erase(std::remove(rpt_str.begin(), rpt_str.end(), ' '), rpt_str.end());
    if(rpt_str.empty())
        rpt_str = "_";
    SCR_free(RP_RPTSTR);
    RP_RPTSTR = (char*) SCR_stracpy((unsigned char*) rpt_str.c_str());
    return 0;
}

// $repeat <command>
// Nouvelle version améliorée pour les allocs JAN 2009
int RP_repeat(const std::string& buf, int unused)
{    
    std::string expanded;
    int rc = RP_expand(expanded, buf);
    if(rc)
        return rc;
    unsigned char* line = SCR_stracpy((unsigned char*) expanded.c_str());

    int pos1 = U_pos('"', line); // Position du premier " dans line
    if(pos1 < 0) 
    {
        SCR_free(line);
        return -1;
    }
    int pos2 = pos1 + 1 + U_pos('"', line + pos1 + 1); // Position du second " dans line
    line[pos2] = 0; // line + pos1  devient la commande ($repeat "$DatadeleteVar _ _" donne dans line + pos 1 = [$DataDeleteVar _ _] par exemple)
    std::vector<std::string> v_args = expand_args(((char*) line) + pos2 + 1, 0); // Arguments sur lesquels il faut boucler

    if(v_args.empty()) 
    {
        SCR_free(line);
        return -1;
    }

    if(RP_RPTSTR == 0) 
        RP_repeatstring("_");

    // Calcule la longueur max d'un arg et alloue une commande assez longue
    int i, maxlg, lg;
    for(maxlg = i = 0; i < v_args.size(); i++) 
    {
        lg = (int) v_args[i].size();
        if(lg > maxlg) 
            maxlg = lg;
    }

    //cmd = SCR_malloc(strlen(line + pos1 + 1) + 10 * maxlg + 64);
    unsigned char* cmd = (unsigned char*) RP_alloc((int) strlen(((char*) line) + pos1 + 1) + 10 * maxlg + 64);

    // Démarre la boucle
    for(i = 0; i < v_args.size(); i++) 
    {
        strcpy((char*) cmd, ((char*) line) + pos1 + 1); // Commande
        SCR_replace(cmd, (unsigned char*) RP_RPTSTR, (unsigned char*) v_args[i].c_str());
        rc = B_ReportLine((char*) cmd, 1);
        if(rc) break;
    }

    //SCR_free(cmd);
    RP_free((char*) cmd);
    SCR_free(line); //GB 20/08/2012 solved memory leak
    return 0;
}

/** Sub function of RP_onerror() which assigns the 2 global variables RP_RT and RP_PRINT.
 *  See b_rep_engine.c for their definitions.
 *  - RP_RT indicates what to do on error (ignore, return...)
 *  - RP_PRINT indicates how to use error messages (print, display...)
 */
int RP_onerror_1(const std::string& arg)
{
    std::string option = arg;
    SCR_upper((unsigned char*) option.data());

    if(option == "IGNORE")          RP_RT = 0;
    else    if(option == "RETURN")  RP_RT = -2;
    else    if(option == "ABORT")   RP_RT = -3;
    else    if(option == "QUITODE") RP_RT = -4;
    else    if(option == "DISPLAY") RP_PRINT = 2;
    else    if(option == "PRINT")   RP_PRINT = 1;
    else    if(option == "NOPRINT") RP_PRINT = 0;
    return 0;
}

// $onerror [{return|abort|quitode}] [{display|print|noprint}]
int RP_onerror(const std::string& arg, int unused)
{
    return(B_ainit_loop(arg, RP_onerror_1));
}

// $abort 
// Quits the current report execution stack.
int RP_abort(const std::string& arg, int unused)
{
    return(-3);
}

// $quitode or $quit
// Exits the program. 
//
// Note that "ODE" is the original name of IODE. 
// ODE stands for "Outils de Développements Econométriques"
// IODE for "Intégrateur d'Outils de Développements Econométriques".

int RP_quitode(const std::string& arg, int unused)
{
    SCR_APP_ABORT = ACT_APPL_QUIT;
    //K_end_ws(0);
    ODE_end(1);
    exit(0);
    /*    return(-4); */
}

// $return
// Quits the current report and goes up one level in the report stack (depth decreased by 1).
int RP_return(const std::string& arg, int unused)
{
    return(-2);
}


// $label <label>
// Note that there is no action associated with $label: it is only a marker used by $goto.
int RP_label(const std::string& arg, int unused)
{
    return 0;
}


/**
 *  Search in the current REPFILE (CUR_REPFILE) the line beginning with 
 *  "$command parm" or "#command parm", where command can be "label" or "next".
 *  
 *  If command == "label", the search starts at line 0 of CUR_REPFILE to allow
 *  the label to be placed before $goto.
 *  If command == "next", the search starts at the current line in CUR_REPFILE.
 *    
 *  @param [in] char*   command     command to search (label or next)
 *  @param [in] char*   parm        label to search
 *  @return 
 */
int RP_goto_label(char *command, char *parm)
{
    int     rc;
    std::string name;
    std::string line;
    std::string arg;

    if(strcmp(command, "label") == 0)
        CUR_REPFILE->current_line = 0;
    SCR_sqz((unsigned char*) parm);
    SCR_lower((unsigned char*) parm);

    while(1) 
    {
        line.clear();
        rc = CUR_REPFILE->read_line(line, 0);
        if(rc == EOF) 
        {
            std::string error_msg = std::string(command) + " " + std::string(parm) + " not found";
            error_manager.append_error(error_msg);
            return -3;
        }

        if(!RP_is_cmd(line))
            continue;
        
        if(RP_splitline(line.substr(1), name, arg, 30) < 0)
            return -1;

        SCR_lower((unsigned char*) name.data());
        SCR_lower((unsigned char*) arg.data());
        if(strcmp(name.c_str(), command) == 0 && strcmp(parm, arg.c_str()) == 0)  
            return 0;
    }
}


// $goto label [value]
// See RP_goto_label().
int RP_goto(const std::string& arg, int unused)
{
    int rc = 0;
    std::vector<std::string> v_args = split_multi_quoted(arg, " ,\n\t", '"');
    int nb = (int) v_args.size();
    switch(nb) 
    {
        // NOTE: error only if no argument has been passed
        case 0 :
            rc = -3;
            break;

        case 1 :
            rc = RP_goto_label("label", (char*) v_args[0].c_str());
            break;

        // NOTE: If more than 2 args, the others are ignored
        default:
            rc = stoi(v_args[1]);
            switch(rc) 
            {
                case  0 :
                case -1 :
                    break;
                default :
                    rc = RP_goto_label("label", (char*) v_args[0].c_str());
                    break;
            }
            break;
    }
    
    return rc;
}


// Messages & questions
// ====================

// $show message
int RP_message(const std::string& arg, int unused)
{
    if(arg.empty() || arg[0] == 0) return 0;

    // message truncated to the page width - 20 characters
    int max_length = SCR_PAGE_SIZE[1] - 20;
    kmsg(max_length >= 0 ? arg.substr(0, max_length) : arg);
    return 0;
}


// $msg text
int RP_information(const std::string& arg, int unused)            
{
    if(arg.empty() || arg[0] == 0) return 0; /* JMP 11-07-96 */

    std::string msg = arg.substr(0, 512);
    kinformation("%s", msg.c_str());
    return 0;
}

// $silent {0|1|n|N|Y|y}
int RP_silent(const std::string& arg, int unused)   
{  
     int     ch;
    
    ch = SCR_upper_char(arg[0]);
    switch(ch) {
        case '0' :
        case 'n':
        case 'N':
            skip_message(true);
            break;

        default :
            skip_message(false);
            break;
    }
    return 0;
}

// $beep
int RP_beep(const std::string& arg, int unused)
{
    kbeep();
    return 0;
}

// $ask <label> <question>
int RP_ask(const std::string& arg, int unused)
{
    std::string question(arg);
    std::string name = get_next_arg(question, 30);
    // the question is not a format: a '%' in the question must be printed as is
    if(kconfirm("%s", question.c_str()) != 0) return 0;       /* rep. NON -> ligne suivante */  // JMP 10/12/2021
    /* rep OUI -> va en label */
    if(RP_goto_label("label", name.data()) != 0) return(-3);
    return 0;
}

// #prompt <macro_name> <question>
// See https://iode.plan.be/doku.php?id=prompt
// Warning: $prompt does not exist. Only #prompt is valid (in GUI mode)
// TODO: implement $prompt 
int B_ReportPrompt(const std::string& arg)
{
    return(RP_define(arg, -1));
}

// Report language parameters
// ==========================

// $debug {0|n|N|1|2|f|F}
int RP_setdebug(const std::string& arg, int unused)   
{  
    int     ch;
    
    ch = SCR_upper_char(arg[0]);
    switch(ch) {
        case '0' :
        case 'n':
        case 'N':
            RP_DEBUG = 0;
            break;
        case '2' :
        case 'F' :
        case 'f' :
            RP_DEBUG = 2;
            break;

        default :
            RP_DEBUG = 1;
            break;
    }
    return 0;
}

// $indent {0|n|N|1}
int RP_setindent(const std::string& arg, int unused) 
{
    int     ch;
    
    ch = SCR_upper_char(arg[0]);
    switch(ch) {
        case '0' :
        case 'n':
        case 'N':
            RP_ALLOW_INDENT = 0;
            break;

        default :
            RP_ALLOW_INDENT = 1;
            break;
    }
    return 0;
}

// $multiline {0|n|N|1} 
int RP_setmultiline(const std::string& arg, int unused) 
{
    int     ch;
    
    ch = SCR_upper_char(arg[0]);
    switch(ch) {
        case '0' :
        case 'n':
        case 'N':
            RP_ALLOW_MULTILINE = 0;
            break;

        default :
            RP_ALLOW_MULTILINE = 1;
            break;
    }
    return 0;
}

// $noparsing [0|n|N|1]
int RP_noparsing(const std::string& arg, int unused) 
{
    int     ch;
    
    ch = SCR_upper_char(arg[0]);
    switch(ch) {
        case '0' :
        case 'n':
        case 'N':
            RP_ALLOW_NOPARSING = 0;
            break;

        default :
            RP_ALLOW_NOPARSING = 1;
            break;
    }

    return 0;
}

// Report argument management
// ==========================

// $shift [n]
// $shift_args [n]
// Pops or Pushes current report arguments
int RP_shift_args(const std::string& arg, int unused)
{
    int     incr = 1;

    std::string s_incr = arg;
    SCR_strip((unsigned char*) s_incr.data());
    if(s_incr[0]) incr = atoi(s_incr.c_str());

    RP_ARG0 += incr;
    return 0;
}


// Directory management
// ====================

// $chdir <dirname>
int RP_chdir(const std::string& arg, int unused)
{
    int rc;

#ifdef _MSC_VER
    rc = _chdir(arg.c_str());
#else
    rc = chdir(arg.c_str());
#endif

    ksettitle();
    return rc;
}

// $rmdir <dirname>
int RP_rmdir(const std::string& arg, int unused)
{
    return(_rmdir(arg.c_str()));
}

// $mkdir <dirname>
int RP_mkdir(const std::string& arg, int unused)
{
#ifdef _MSC_VER
    return(_mkdir(arg.c_str()));
#else
    return(mkdir(arg.c_str(), 0777)); // 0777 is the permissions mask
#endif
}


// Current value of t in {report expressions}
// ==========================================
// $settime <period>
int RP_settime(const std::string& arg, int unused)
{
    Period *rp_per;

    rp_per = new Period(arg);
    if(!rp_per) 
    {
        std::string error_msg = "SetTime " + arg + ": invalid syntax";
        error_manager.append_error(error_msg);
        return -1;
    }

    RP_PER = *rp_per;
    delete rp_per;
    rp_per = nullptr;
    return 0;
}

// $incrtime [n]
int RP_incrtime(const std::string& arg, int unused)
{
    int     incr = 1;

    std::string s_incr = arg;
    SCR_strip((unsigned char*) s_incr.data());
    if(s_incr[0]) incr = atoi(s_incr.c_str());

    Period per = RP_PER.shift(incr);
    RP_PER = per;
    return 0;
}


// Other functions
// ===============

// $system <command>
int RP_system(const std::string& arg, int unused)
{
    return(kexecsystem(arg.c_str())); // JMP 13/12/2021
}

// $shellexec <command>
int B_shellexec(const std::string& arg, int unused)
{
    return(kshellexec(arg.c_str()));
}

// $sleep <msecs>
int B_Sleep(const std::string& arg, int unused)
{
    int ms = atoi(arg.c_str());
    SCR_sleep(ms);
    return 0;
}

// $graphdefault {l|L|s|S|b|B} 
// (Moved from k_tbl.c)
//
// Defines the default table graph default (Line, Bar...). 
// Used when creating a new line in a table.
int B_GraphDefault(const std::string& type, int unused) 
{   
    switch(type[0]) {
        case 'l' :
        case 'L' :
            T_GRAPHDEFAULT = TableGraphType::TABLE_GRAPH_LINE;
            break;
        case 's' :
        case 'S' :
            T_GRAPHDEFAULT = TableGraphType::TABLE_GRAPH_SCATTER;
            break;
        case 'b' :
        case 'B' :
            T_GRAPHDEFAULT = TableGraphType::TABLE_GRAPH_BAR;
            break;
        default  :
            error_manager.append_error("Invalid GraphDefault option (Line, Scatter, Bar)");
            return -1;
    }
    return 0;
}
