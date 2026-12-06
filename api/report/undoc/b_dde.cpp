/**
 *  @header4iode
 * 
 *  This file contains 2 groups of functions: 
 *      - implementation of an IODE DDE server, allowing access to IODE functions from inside any program able to 
 *        interact with a DDE server, like Excel or Word
 *      - functions to access the Excel DDE server. Some of IODE report commands line $ExcelGet are implemented here.
 *  
 *  List of functions 
 *  -----------------
 *      int IodeDdeLocale(char *buf)
 *      int IodeDdeUnLocale(char *buf)
 *      int IodeDdeType(char *szTopic)
 *      char *IodeDdeGetWS(char *szItem)
 *      char *IodeDdeCreateSeries(const std::string& var_name, int bt)
 *      char *IodeDdeCreatePer(int bt)
 *      char *ToBase26(int num)
 *      char *IodeDdeXlsCell(char *offset, int i, int j, int lg, int hg)
 *      char *IodeTblCell(TableCell *cell, COL *cl, int nbdec)
 *      char *IodeDdeGetReportRC(char *szItem)
 *      char *IodeDdeGetXObj(char *szItem, int type)
 *      char *IodeDdeGetItem(char *szTopic, char *szItem)
 *      int IodeDdeSetWS(char *szItem, char *szBuffer)
 *      int IodeDdePlay(char *szItem, char *szBuffer)
 *      int DdeTsfKey(char *key)
 *      int IodeDdeSetItem(char *szTopic, char *szItem, char *szBuffer)
 *  
 *      char *B_ExcelGetItem(char *arg)
 *      int B_ExcelSetItem(char *ddeitem, char *ptr, int nc, int nl)
 *      int B_ExcelDecimal(const std::string& arg, int unused)
 *      int B_ExcelThousand(const std::string& arg, int unused)
 *      int B_ExcelCurrency(const std::string& arg, int unused)
 *      int B_ExcelLang(const std::string& arg, int unused)
 *      int B_ExcelGet(const std::string& arg, int type)
 *      int B_ExcelSet(const std::string& arg, int type)
 *      int B_ExcelExecute(const std::string& arg, int unused)
 *      int B_ExcelCmd(const std::string& cmd, const std::string& arg)
 *      int B_DDEGet(const std::string& arg, int unused)
 *      int B_ExcelWrite(const std::string& arg, int unused)
 *      int B_DDEGet(const std::string& arg, int unused)
 *      char *B_ExcelGetItem(char *arg)
 *      int B_ExcelGet(const std::string& arg, int type)
 *      int B_ExcelSet(const std::string& arg, int type)
 *      int B_ExcelExecute(const std::string& arg, int unused)
 *      int B_ExcelCmd(const std::string& cmd, const std::string& arg)
 *      int B_ExcelWrite(const std::string& arg, int unused)
 *      int B_ExcelOpen(const std::string& arg, int unused)
 *      int B_ExcelClose(const std::string& arg, int unused)
 *      int B_ExcelPrint(const std::string& arg, int unused)
 *      int B_ExcelSave(const std::string& arg, int unused)
 *      int B_ExcelSaveAs(const std::string& arg, int unused)
 *      int B_ExcelNew(const std::string& arg, int unused)
 *      int IodeFmtVal(char *buf, double val)
 */
#include "api/iode_scr4.h"
#include "scr4/scr4w.h"

#include "api/pch.h"
#include "api/b_args.h"
#include "api/k_lang.h"
#include "api/k_super.h"
#include "api/b_errors.h"
#include "api/print/print.h"
#include "api/objs/objs.h"
#include "api/objs/pack.h"
#include "api/objs/grep.h"
#include "api/objs/comments.h"
#include "api/objs/equations.h"
#include "api/objs/identities.h"
#include "api/objs/lists.h"
#include "api/objs/scalars.h"
#include "api/objs/tables.h"
#include "api/objs/variables.h"
#include "api/print/print.h"

#include "api/report/commands/commands.h"
#include "api/report/engine/engine.h"
#include "api/report/undoc/undoc.h"


/**************** WINDOWS : DDE **********************/

char    ExcelCellEn[3] = "RC", ExcelCellFr[3] = "LC", ExcelCellNl[3] = "RK";
char    ExcelSheetEn[15] = "Sheet1", ExcelSheetFr[15] = "Feuil1", ExcelSheetNl[15] = "Blad1";
char    *ExcelCellRef = ExcelCellEn, *ExcelSheetRef = ExcelSheetEn;

int IodeDdeLocale(char *buf)
{
    int     i;


    if(buf == 0 || SCR_sDECIMAL == '.') return 0;
    for(i = 0 ; buf[i] ; i++)
        if(buf[i] == '.' && SCR_is_num(buf[i + 1])) buf[i] = SCR_sDECIMAL;

    return 0;
}

int IodeDdeUnLocale(char *buf)
{
    int     i, j;

    if(buf == 0) return 0; /* JMP 29/02/2012 */

    // Skip Thousand separator(s)
    // JMP 27/1/2017 => retirer les thousands AVANT de remplacer les dec
    //                 (sinon les dec peuvent disparaitre si thousands = '.')
    /* JMP 29/02/2012 */
    for(i = j = 0 ; buf[i] ; i++) {
        if(buf[i] != SCR_sTHOUSAND || !SCR_is_num(buf[i + 1]))
            buf[j++] = buf[i];
    }
    buf[j] = 0;

    // Replaces sDecimal by '.' in buf
    for(i = 0 ; buf[i] ; i++)
        if(buf[i] == SCR_sDECIMAL && SCR_is_num(buf[i + 1])) buf[i] = '.';


    // Skip Currency sign
    /* JMP 29/02/2012 */
    for(i = j = 0 ; buf[i] ; i++) {
        if(buf[i] != SCR_sCURRENCY)
            buf[j++] = buf[i];
    }
    buf[j] = 0;

    return 0;
}

int IodeDdeType(char *szTopic)
{
    return(U_pos(SCR_upper_char(szTopic[0]), (unsigned char*) "CEILSTV"));
}

char *IodeDdeGetWS(char *szItem)
{
    char    *res;
    int     type;

    SCR_upper((unsigned char*) szItem);
    type = IodeDdeType(szItem);
    if(type < 0 || type > 6) 
        return((char*) SCR_stracpy((unsigned char*) "Error"));

    try
    {
        KDB& kdb = get_global_db(type);
        if(strcmp(szItem, "Sample") == 0) 
        {
            res = (char*) global_ws_var->get_sample()->to_string().c_str();
            return res;
        }
        else if(strcmp(szItem + 1, "LIST") == 0) 
        {
            if(kdb.size() == 0) 
                return((char *)0);
            res = SCR_malloc((sizeof(ONAME) + 1) * (1 + kdb.size())); /* IODE64K */
            for(const std::string& name : kdb.get_names()) 
            {
                strcat(res, name.c_str());
                strcat(res, "\t");
            }
            return res;
        }
        else if(strcmp(szItem + 1, "NAME") == 0) 
        {       
            res = (char*) kdb.filepath.c_str();
            return res;
        }
        else if(strcmp(szItem + 1, "DESCR") == 0) 
        {
            res = (char*) kdb.description.c_str();
            return res;
        }
        else if(strcmp(szItem + 1, "NB") == 0) 
        {
            res = SCR_malloc(20);
            sprintf(res, "%d", kdb.size());
            return res;
        }

        return((char*) 0);
    }
    catch(const std::runtime_error& e)
    {
        error_manager.append_error(e.what());
        return((char*) 0);
    }
}

char* IodeDdeCreateSeries(const std::string& var_name, int bt)
{
    char    *res, buf[128];
    int     t;
    double  x;
    
    KDBVariablesPtr kdb = global_ws_var;
    if(!kdb)
        return NULL;

    res = SCR_malloc(40 * (1 + kdb->get_sample()->nb_periods - bt)); /* JMP 29-06-00 */
    strcpy(res, (char*) var_name.c_str());
    strcat(res, "\t");
    for(t = bt ; t < kdb->get_sample()->nb_periods ; t++) 
    {
        x = kdb->get_value(var_name, t);
        if(!IODE_IS_A_NUMBER(x)) 
            strcpy(buf, "#N/A");
        else 
            IodeFmtVal(buf, x);
        strcat(res, buf);
        strcat(res, "\t");
    }

    SCR_sqz((unsigned char*) res);
    return res;
}

char *IodeDdeCreatePer(int bt)
{
    char *res;
    int t;
    KDBVariablesPtr kdb = global_ws_var;
    if(!kdb)
        return NULL;

    res = SCR_malloc(11 * (1 + kdb->get_sample()->nb_periods - bt));
    for(t = bt ; t < kdb->get_sample()->nb_periods ; t++) 
    {
        Period per = kdb->get_sample()->start_period.shift(t);
        strcat(res, (char*) per.to_string().c_str());
        strcat(res, "\t");
    }

    SCR_sqz((unsigned char*) res);
    return res;
}

char    *ToBase26(int num)
{
    static  char    base26[10];
    int             i, pos;


    pos = 0;
    while(num > 25) {
        i = num %26;
        num = num/26;
        base26[pos] = (char)(64 + i);
        pos ++;
    }
    base26[pos] = (char)(64 + num);

    return(base26);
}

char *IodeDdeXlsCell(char *offset, int i, int j, int lg, int hg)
{
    int     line, col, pos;
    static char buf[40];

    if(offset == 0 || offset[0] == 0) {
        line = col = 1;
    }
    else {
        line = atoi(offset + 1);
        pos = U_pos('C', (unsigned char*) offset);
        if(pos > 0) col = atoi(offset + pos + 1);
        else        col = 1;
    }

    i+= line;
    j+= col;
    //sprintf(buf, "R%dC%d:R%dC%d", i, j, i + hg - 1, j + lg - 1);
    sprintf(buf, "%c%d%c%d:%c%d%c%d",
            ExcelCellRef[0], i, ExcelCellRef[1], j,
            ExcelCellRef[0], i + hg - 1, ExcelCellRef[1], j + lg - 1);
    //sprintf(buf, "%s%d:%s%d", ToBase26(i), j, ToBase26(i + hg - 1), j + lg - 1);
    return(buf);
}

#define DDECELLSIZE 512

char* IodeTblCell(TableCell *cell, COL *cl, int nbdec)
{
    static char    buf[DDECELLSIZE + 1]; /* JMP 4/4/2016 (PS) !!! */
    buf[0] = 0;

    if(cell->is_null()) 
        return(buf);

    if(cl == NULL || cell->get_type() == TABLE_CELL_STRING) 
    {
        std::string text = cell->get_content();
        if(cl != nullptr)
            text = col_to_text(*cl, text, (int) v_tbl_filenames.size());
        SCR_strlcpy((unsigned char*) buf, (unsigned char*) text.c_str(), DDECELLSIZE);
        buf[DDECELLSIZE] = 0;
    }
    else 
    {
        if(!IODE_IS_A_NUMBER(cl->cl_res)) 
            strcpy(buf, "#N/A");
        else 
        {
            sprintf(buf, "%80.20lf", cl->cl_res); /* JMP 18-10-07 */
            SCR_sqz((unsigned char*) buf);                         /* JMP 18-10-07 */
            SCR_pstrip((unsigned char*) buf, (unsigned char*) "0");                 /* JMP 18-10-07 */
        }
        // std::string value = format_double_value(cl->cl_res, 20, nbdec); /* JMP 18-10-07 */
    }

    return(buf);
}


char *IodeDdeGetReportRC(char *szItem)
{
    char    *res;
    int     rc;

    rc = B_ReportLine(szItem, 1);
    res = SCR_malloc(30);
    sprintf(res, "%d", rc);
    return res;
}


#if defined(DOSW32) || defined(SCRW32)

char *IodeDdeGetXObj(char *szItem, int type)
{
    char    *res = 0, *sheet, *item,
    *plst =  NULL;
    int     i, l, h;
    HCONV   hConv;
    std::string name;
    std::vector<std::string> v_lst;

    try
    {
        std::vector<std::string> tbl = split_skip_empty(std::string(szItem), "!");
        if(tbl.size() >= 1)
        {
            plst = K_expand(type, NULL, tbl[0].data(), '*');
            if(plst != NULL)
                v_lst = expand_args(plst, 0);
        }

        if(tbl.size() < 2)
            sheet = "Sheet1";
        else
            sheet = tbl[1].data();

        if(tbl.size() < 3)
            item = "R1C1";
        else
            item = tbl[2].data();
    
        hConv = WscrDdeConnect("EXCEL", sheet);
        if(hConv == 0) 
            return((char*) SCR_stracpy((unsigned char*) "Error"));
    
        switch(type) 
        {
            case VARIABLES:
            {
                int nb_periods = global_ws_var->get_sample()->nb_periods;
                if(v_lst.empty())
                {
                    res = IodeDdeCreatePer(0);
                    WscrDdeSetItem(hConv, IodeDdeXlsCell(item, 0, 1, nb_periods, 1), 
                                   (unsigned char*) res);
                    SCR_free(res);
                }
    
                if(v_lst.empty())
                {
                    i = 0;
                    for(const auto& [var_name, _] : global_ws_var->k_objs) 
                    {
                        res = IodeDdeCreateSeries(var_name, 0);
                        WscrDdeSetItem(hConv, IodeDdeXlsCell(item, i + 1, 0, 1 + nb_periods, 1), 
                                       (unsigned char*) res);
                        SCR_free(res);
                        i++;
                    }
                }
                else 
                {
                    for(i = 0; i < v_lst.size(); i++)
                    {
                        name = v_lst[i];
                        if(name == "t") 
                        {
                            res = IodeDdeCreatePer(0);
                            WscrDdeSetItem(hConv, IodeDdeXlsCell(item, i, 1, 1 + nb_periods, 1), 
                                           (unsigned char*) res);
                            SCR_free(res);
                        }
                        else 
                        {
                            name = global_ws_var->to_key(name);
                            if(!global_ws_var->contains(name)) 
                                continue;
    
                            res = IodeDdeCreateSeries(name, 0);
                            WscrDdeSetItem(hConv, IodeDdeXlsCell(item, i, 0, 1 + nb_periods, 1), 
                                           (unsigned char*) res);
                            SCR_free(res);
                        }
                    }
                }
                break;
            }
            default :
            {
                KDB& kdb = get_global_db(type);
                if(v_lst.empty())
                {
                    i = 0;
                    for(const std::string& name : kdb.get_names()) 
                    {
                        res = kdb.dde_create_obj(name, &l, &h);
                        WscrDdeSetItem(hConv, IodeDdeXlsCell(item, i, 0, l, h), 
                                       (unsigned char*) res);
                        SCR_free(res);
                        i++;
                    }
                }
                else 
                {
                    for(i = 0; i < v_lst.size(); i++)
                    {
                        name = v_lst[i];
                        name = kdb.to_key(name);
                        if(!kdb.contains(name)) 
                            continue;
                        
                        res = kdb.dde_create_obj(name, &l, &h);
                        WscrDdeSetItem(hConv, IodeDdeXlsCell(item, i, 0, l, h), 
                                       (unsigned char*) res);
                        SCR_free(res);
                    }
                }
                break;
            }
        }
    
        SCR_free(plst);
        WscrDdeEnd(hConv) ;
        return((char*) SCR_stracpy((unsigned char*) "Ok"));
    }
    catch(const std::runtime_error& e)
    {
        error_manager.append_error(e.what());
        return NULL;
    }
}

char *IodeDdeGetItem(char *szTopic, char *szItem)
{
    int     t, type;
    double  x;
    char    buf[80], *res;
    std::string name;

    SCR_vtime = 1;
    SCR_upper((unsigned char*) szTopic);
    kmsg(std::format("Dispatching DDE-call: {}!{}", szTopic, szItem));

    if(strcmp(szTopic, "WS") == 0)   return(IodeDdeGetWS(szItem));
    if(strcmp(szTopic, "XVAR") == 0) return(IodeDdeGetXObj(szItem, VARIABLES));
    if(strcmp(szTopic, "XCMT") == 0) return(IodeDdeGetXObj(szItem, COMMENTS));
    if(strcmp(szTopic, "XLST") == 0) return(IodeDdeGetXObj(szItem, LISTS));
    if(strcmp(szTopic, "XIDT") == 0) return(IodeDdeGetXObj(szItem, IDENTITIES));
    if(strcmp(szTopic, "XTable") == 0) return(IodeDdeGetXObj(szItem, TABLES));
    if(strcmp(szTopic, "XREP") == 0) return(IodeDdeGetReportRC(szItem));

    type = IodeDdeType(szTopic);
    if(type < 0 || type > 6) 
        return((char*) SCR_stracpy((unsigned char*) "Error"));
    
    try
    {
        KDB& kdb = get_global_db(type);
        if(type == SCALARS) 
            SCR_lower((unsigned char*) szItem);
        
        name = std::string((char*) szItem);
        name = kdb.to_key(name);
        if(!kdb.contains(name)) 
            return (char *) 0;
    
        std::string obj;
        switch(type) 
        {
            case EQUATIONS :
            case IDENTITIES :
            case TABLES :
                return (char*) 0;
    
            case COMMENTS :
                obj = *global_ws_cmt->get_obj_ptr(name);
            case LISTS :
                obj = *global_ws_lst->get_obj_ptr(name);
                res = (char*) SCR_stracpy((unsigned char*) obj.c_str());
                SCR_replace((unsigned char*) res, (unsigned char*) "\t", (unsigned char*) " ");
                SCR_replace((unsigned char*) res, (unsigned char*) "\n", (unsigned char*) " ");
                return res;
    
            case VARIABLES :
            {
                int nb_periods = global_ws_var->get_sample()->nb_periods;
                res = SCR_malloc(40 * (1 + nb_periods));
                for(t = 0 ; t < nb_periods ; t++) 
                {
                    x = global_ws_var->get_value(name, t);
                    if(!IODE_IS_A_NUMBER(x)) 
                        strcpy(buf, "0");
                    else 
                        IodeFmtVal(buf, x);
                    strcat(res, buf);
                    strcat(res, "\t");
                }
                return res;
            }
    
            case SCALARS :
            {
                res = SCR_malloc(40);
                std::shared_ptr<Scalar> scl_ptr = global_ws_scl->get_obj_ptr(name);
                if(!IODE_IS_A_NUMBER(scl_ptr->value)) 
                    strcpy(res, "0");
                else                  
                    IodeFmtVal(res, scl_ptr->value);
                return res;
            }
            default:
                return (char *) 0;
        }
    }
    catch(const std::runtime_error& e)
    {
        error_manager.append_error(e.what());
        return NULL;
    }
}

int IodeDdeSetWS(char *szItem, char *szBuffer)
{
    int type, rc = 0;

    kmsg(std::format("Dispatching DDE-Poke: {}!{}", szItem, szBuffer));
    SCR_upper((unsigned char*) szItem);
    type = IodeDdeType(szItem);
    if(type < 0 || type > 6) 
        return -1;

    try
    {
        KDB& kdb = get_global_db(type);
        if(strcmp(szItem, "Sample") == 0) rc = B_WsSample(szBuffer);
        else if(strcmp(szItem + 1, "NAME") == 0)  rc = B_WsName(szBuffer, type);
        else if(strcmp(szItem + 1, "DESCR") == 0) rc = B_WsDescr(szBuffer, type);
        else if(strcmp(szItem + 1, "CLEAR") == 0) rc = B_WsClear("", type);
        else if(strcmp(szItem + 1, "LOAD") == 0)  rc = B_WsLoad(szBuffer, type);
        else if(strcmp(szItem + 1, "SAVE") == 0)  rc = B_WsSave(szBuffer, type);
        return rc;
    }
    catch(const std::runtime_error& e)
    {
        error_manager.append_error(e.what());
        return -1;
    }
}


int IodeDdePlay(char *szItem, char *szBuffer)
{
    int     key, i, n;

    SCR_upper((unsigned char*) szItem);
    if(strcmp(szItem, "TEXT") == 0) {
        krecordtext((unsigned char*) szBuffer);
        return 0;
    }
    else {
        std::vector<std::string> keys = split_skip_empty(std::string(szBuffer), ", ;");
        n = (int) keys.size();
        for(i = n - 1 ; i >= 0 ; i--) {
            key = DdeTsfKey(keys[i].data());
            if(key) krecordkey(key);
        }
    }
    return 0;
}

int DdeTsfKey(char *key)
{
    if(strlen(key) == 1) return(key[0]);
    SCR_upper((unsigned char*) key);
    if(strcmp(key, "HOME") == 0)     return(SCR_CSR_HOME);
    if(strcmp(key, "END") == 0)      return(SCR_CSR_END);
    if(strcmp(key, "UP") == 0)       return(SCR_CSR_UP);
    if(strcmp(key, "DOWN") == 0)     return(SCR_CSR_DOWN);
    if(strcmp(key, "PGUP") == 0)     return(SCR_CSR_PG_UP);
    if(strcmp(key, "PGDN") == 0)     return(SCR_CSR_PG_DN);
    if(strcmp(key, "ESC") == 0)      return(SCR_ESCAPE);
    if(strcmp(key, "ESCAPE") == 0)   return(SCR_ESCAPE);
    if(strcmp(key, "LEFT") == 0)     return(SCR_CSR_LEFT);
    if(strcmp(key, "RIGHT") == 0)    return(SCR_CSR_RIGHT);
    if(strcmp(key, "ENTER") == 0)    return(SCR_ENTER);
    if(strcmp(key, "BACK") == 0)     return(SCR_BACKSPACE);
    if(strcmp(key, "BACKSPACE") == 0) return(SCR_BACKSPACE);
    if(strcmp(key, "DEL") == 0)      return(SCR_DELETE);
    if(strcmp(key, "DELETE") == 0)   return(SCR_DELETE);
    if(strcmp(key, "TAB") == 0)      return(SCR_TAB);

    if(strlen(key) == 2) {
        if(key[0] == 'A') return(SCR_A_A + key[1] - 'A');
        if(key[0] == 'C') return(SCR_C_A + key[1] - 'A');
    }
    if(memcmp(key, "CF", 2) == 0) return(SCR_C_F1 + atoi(key + 2) - 1);
    if(memcmp(key, "AF", 2) == 0) return(SCR_A_F1 + atoi(key + 2) - 1);
    if(memcmp(key, "SF", 2) == 0) return(SCR_S_F1 + atoi(key + 2) - 1);

    return 0;
}

int IodeDdeSetItem(char *szTopic, char *szItem, char *szBuffer)
{
    char* tmp;
    int type;

    kmsg(std::format("Dispatching DDE-Poke: {}!{}", szTopic, szItem));
    SCR_vtime = 1;
    SCR_upper((unsigned char*) szTopic);
    if(strcmp(szTopic, "WS") == 0)   return(IodeDdeSetWS(szItem, szBuffer));
    if(strcmp(szTopic, "PLAY") == 0) return(IodeDdePlay(szItem, szBuffer));
    if(strcmp(szTopic, "REP") == 0)  return(B_ReportLine(szBuffer, 1));

    type = IodeDdeType(szTopic);
    if(type < 0 || type > 6) 
        return -1;

    try
    {
        KDB& kdb = get_global_db(type);
        tmp = SCR_malloc((int)strlen(szBuffer) + 30);
        if(type == VARIABLES) 
        {
            std::shared_ptr<Sample> sample = global_ws_var->get_sample();
            if(!sample)
                throw std::runtime_error("No sample defined");
            sprintf(tmp, "%s %s %s", szItem,
                    (char*) sample->start_period.to_string().c_str(), szBuffer);
        }
        else
            sprintf(tmp, "%s %s", szItem, szBuffer);
    }
    catch(const std::runtime_error& e)
    {
        error_manager.append_error(e.what());
        return -1;
    }

    SCR_replace((unsigned char*) tmp, (unsigned char*) "\t", (unsigned char*) " ");
    B_DataUpdate(tmp, type);
    SCR_free(tmp);
    return 0;
}

/* Interface to EXCEL via DDE */
/* fn rapport
    $ExcelSetVar VARNAME [Sheet] [R1C1]
    $ExcelGetVar VARNAME [PeriodE] [Sheet] [R1C1]

    $ExcelExecute Open("c:\usr\iode\test.xls")
    $ExcelExecute Close

*/
char    *B_ExcelGetItem(char *arg)
{
    char    *ddeptr = NULL;
    int     nb_args;

    std::vector<std::string> args = split_skip_empty(std::string(arg), "!");
    nb_args = (int) args.size();

    if(nb_args == 2) ddeptr = (char*) WscrDdeGet("Excel", args[0].data(), args[1].data());
    IodeDdeUnLocale(ddeptr);

    return(ddeptr);
}

int B_ExcelSetItem(char *ddeitem, char *ptr, int nc, int nl)
{
    char    *topic, *item;
    int     nb_args, rc = -1;

    std::vector<std::string> args = split_skip_empty(std::string(ddeitem), "!");
    nb_args = (int) args.size();

    if(nb_args == 2) {
        topic = args[0].data();
        item = args[1].data();
    }
    else {
        topic = "Sheet1";
        if(nb_args == 1) item = args[0].data();
        else item = "R1C1";
    }

    rc = WscrDdeSet("Excel", topic,
                    IodeDdeXlsCell(item, 0, 0, nc, nl), (unsigned char*) ptr);
    return rc;
}

int B_ExcelDecimal(const std::string& arg, int unused)
{
    int     nb_args, rc= 0;

    std::vector<std::string> args = split_skip_empty(std::string(arg), " ,\n\t");
    nb_args = (int) args.size();

    if(nb_args == 1) {
        switch(args[0][0]) {
            case 'c': /* comma */
            case 'C':
                SCR_sDECIMAL = ',';
                break;
            default:
                SCR_sDECIMAL = '.';
                break;
        }
    }
    else SCR_sDECIMAL = '.';

    return rc;
}

/**
Tells IODE which thousand sep Excel uses (for $ExcelGetVar).
$ExcelSetThousand => no sep
$ExcelSetThousand Comma => skip commas when reading from excel sheet
$ExcelSetThousand Period => skip periods when reading from excel sheet (! decimals !)
  - comma or Comma : ,
  - p, P, d, D : dot (period)
  - n, N : no separator
  - no arg => no sep
*/

int B_ExcelThousand(const std::string& arg, int unused)
{
    int     nb_args, rc = 0;

    std::vector<std::string> args = split_skip_empty(std::string(arg), " ,\n\t");
    nb_args = (int) args.size();

    if(nb_args == 1) {
        switch(args[0][0]) {
            case 'c': /* comma */
            case 'C':
                SCR_sTHOUSAND = ',';
                break;

            case 'p': /* period */
            case 'P':
            case 'd' :
            case 'D' :
                SCR_sTHOUSAND = '.';
                break;

            case 's': /* space */
            case 'S':
                SCR_sTHOUSAND = ' ';
                break;

            case 'n': /* none */
            case 'N':
                SCR_sTHOUSAND = 0;
                break;

            default:
                SCR_sTHOUSAND = args[0][0];
                break;
        }
    }
    else SCR_sTHOUSAND = 0;
    return rc;
}


/**
Tells IODE to skip the currency sign when readinf Excel data (for $ExcelGetVar).
$ExcelSetCurrency => no sep
$ExcelSetCurrency Dollar => skip $
$ExcelSetCurrency Pound => skip £
$ExcelSetCurrency Euro => skip €
$ExcelSetCurrency c => skip c (any c)
$ExcelSetCurrency [no arg] => no sep
*/

int B_ExcelCurrency(const std::string& arg, int unused)
{
    int     nb_args, rc = 0;

    std::vector<std::string> args = split_skip_empty(std::string(arg), " ,\n\t");
    nb_args = (int) args.size();

    if(nb_args == 1) {
        switch(args[0][0]) {
            case 'd': /* dollar */
            case 'D':
                SCR_sCURRENCY = '$';
                break;

            case 'e': /* EUR */
            case 'E':
                SCR_sCURRENCY = (char) '€';
                break;

            case 'p': /* Pound */
            case 'P':
                SCR_sCURRENCY = (char) '£';
                break;

            default:
                SCR_sCURRENCY = args[0][0];
                break;
        }
    }
    else SCR_sCURRENCY = 0;

    return rc;
}


int B_ExcelLang(const std::string& arg, int unused)
{
    int     nb_args, rc = 0;

    std::vector<std::string> args = split_skip_empty(std::string(arg), " ,\n\t");
    nb_args = (int) args.size();

    if(nb_args == 1) {
        switch(args[0][0]) {
            case 'f':
            case 'F':
                ExcelCellRef = ExcelCellFr;
                ExcelSheetRef = ExcelSheetFr;
                break;
            case 'n':
            case 'N':
                ExcelCellRef = ExcelCellNl;
                ExcelSheetRef = ExcelSheetNl;
                break;
            default:
                ExcelCellRef = ExcelCellEn;
                ExcelSheetRef = ExcelSheetEn;
        }
    }
    else {
        ExcelCellRef = ExcelCellEn;
        ExcelSheetRef = ExcelSheetEn;
    }
    return rc;
}

int B_ExcelGet(const std::string& arg, int type)
{
    std::vector<std::string> args = split_skip_empty(std::string(arg), " ,\n\t");
    if(args.empty())
        return -1;

    // the last argument is the Excel item (Sheet!R1C1...)
    char* ddeptr = B_ExcelGetItem(args.back().data());
    if(ddeptr == NULL)
        return -1;

    // B_DataUpdate() arguments: all the arguments but the last one followed by the Excel values
    std::vector<std::string> values(args.begin(), args.end() - 1);
    values.push_back(std::string(ddeptr));
    SCR_free(ddeptr);

    std::string update_args = join(values, " ");
    return B_DataUpdate(update_args, type);
}

int B_ExcelSet(const std::string& arg, int type)
{
    int         shift, rc = -1, 
                nb_args, nbr = 1, nc = 1, nl = 1;
    Period      *per = NULL;
    double      d;
    char        *ptr = NULL,
                *item;
    bool        found = false;
    std::string name;
    std::string lec;

    std::vector<std::string> args = split_skip_empty(std::string(arg), " ,\n\t");
    nb_args = (int) args.size();

    if(nb_args > 0)
        name = args[0];
    if(name.empty())
        goto the_end;

    item = args[nb_args - 1].data();
    switch(type) 
    {
        case COMMENTS :
        {
            name = global_ws_cmt->to_key(name);
            found = global_ws_cmt->contains(name);
            if(!found)
                goto the_end;

            std::shared_ptr<Comment> cmt = global_ws_cmt->get_obj_ptr(name);
            ptr = (char*) SCR_stracpy((unsigned char*) cmt->c_str());
            break;
        }
        case IDENTITIES :
        {
            name = global_ws_idt->to_key(name);
            found = global_ws_idt->contains(name);
            if(!found)
                goto the_end;

            std::string lec = global_ws_idt->get_obj_ptr(name)->get_lec();
            ptr = (char*) SCR_stracpy((unsigned char*) lec.c_str());
            break;
        }
        case LISTS :
        {
            name = global_ws_lst->to_key(name);
            found = global_ws_lst->contains(name);
            if(!found)
                goto the_end;

            std::shared_ptr<List> lst = global_ws_lst->get_obj_ptr(name);
            ptr = (char*) SCR_stracpy((unsigned char*) lst->c_str());
            break;
        }
        case EQUATIONS :
        {
            name = global_ws_eqs->to_key(name);
            found = global_ws_eqs->contains(name);
            if(!found)
                goto the_end;

            lec = global_ws_eqs->get_obj_ptr(name)->lec;
            ptr = (char*) SCR_stracpy((unsigned char*) lec.c_str());
            break;
        }
        case SCALARS :
        {
            name = global_ws_scl->to_key(name);
            found = global_ws_scl->contains(name);
            if(!found)
                goto the_end;

            std::shared_ptr<Scalar> scl_ptr = global_ws_scl->get_obj_ptr(name);
            d = scl_ptr->value;        
            ptr = SCR_malloc(80);  
            IodeFmtVal(ptr, d);    
            break;                 
        }
        case TABLES :
        {
            name = global_ws_tbl->to_key(name);
            found = global_ws_tbl->contains(name);
            if(!found)
                goto the_end;

            // GSample: args[1] if given, otherwise the whole sample of the Variables workspace
            std::string gsample = (nb_args == 3) ? args[1] : "";
            std::string table = global_ws_tbl->dde_create_table(name, gsample, &nc, &nl, -1);
            ptr = (char*) SCR_stracpy((unsigned char*) table.c_str());
            break;
        }

        case VARIABLES : 
        {
            name = global_ws_var->to_key(name);
            found = global_ws_var->contains(name);
            if(!found)
                goto the_end;

            /* Name Period nVal */
            per = new Period(args[1]);
            shift = per->difference(global_ws_var->get_sample()->start_period);
            if(per == NULL || shift< 0)
                shift = 0;
            else
                item = args[2].data();
    
            ptr = IodeDdeCreateSeries(name, shift);
            nc = 1 + global_ws_var->get_sample()->nb_periods - shift;
            break;
        } 
    }

    SCR_OemToAnsi((unsigned char*) ptr, (unsigned char*) ptr);
    IodeDdeLocale(ptr);
    rc = B_ExcelSetItem(item, ptr, nc, nl);

the_end:
    if(!found)
        error_manager.append_error(name + " : not found");

    delete per;
    per = nullptr;
    SCR_free(ptr);

    if(rc >= 0) 
        rc = 0;

    return rc;
}

int B_ExcelExecute(const std::string& arg, int unused)
{
    // removes the trailing chars <= ' ' (as SCR_strip())
    std::string s_arg = arg;
    SCR_strip((unsigned char*) s_arg.data());

    std::string cmd = "[" + std::string(s_arg.c_str()) + "]";
    return WscrDdeExecute("Excel", "System", (unsigned char*) cmd.data());
}

int B_ExcelCmd(const std::string& cmd, const std::string& arg)
{
    // removes the trailing chars <= ' ' (as SCR_strip())
    std::string s_cmd = cmd;
    SCR_strip((unsigned char*) s_cmd.data());
    s_cmd = s_cmd.c_str();
    std::string s_arg = arg;
    SCR_strip((unsigned char*) s_arg.data());
    s_arg = s_arg.c_str();

    std::string xlscmd;
    if(!s_arg.empty())
    {
        if(s_arg.find('"') != std::string::npos)
            xlscmd = "[" + s_cmd + "(" + s_arg + ")]";
        else
            xlscmd = "[" + s_cmd + "(\"" + s_arg + "\")]";
    }
    else
        xlscmd = "[" + s_cmd + "]";

    return WscrDdeExecute("Excel", "System", (unsigned char*) xlscmd.data());
}

int B_DDEGet(const std::string& arg, int unused)
{
    U_ch    *ddeptr;

    std::vector<std::string> tbl = split_skip_empty(std::string(arg), " ");
    if(tbl.size() < 3) return -1;
    ddeptr = WscrDdeGet(tbl[0].data(), tbl[1].data(), tbl[2].data());

    SCR_free(ddeptr);
    return 0;
}

/* JMP 03-08-2004 */
int B_ExcelWrite(const std::string& arg, int unused)
{
    char    *topic, *item, *val;
    int     i, nb_args, rc = -1, pos, nl = 1, nc = 1, nc1;

    // modifiable copy of arg
    std::string buf = arg;
    char*   ptr = buf.data();

    U_ljust_text((unsigned char*) ptr);
    pos = U_pos(' ', (unsigned char*) ptr);
    if(pos < 0)
        val = "";
    else {
        ptr[pos] = 0;
        val = ptr + pos + 1;
        U_ljust_text((unsigned char*) val);
        SCR_replace((unsigned char*) val, (unsigned char*) "\\t", (unsigned char*) "\t");
        SCR_replace((unsigned char*) val, (unsigned char*) "\\n", (unsigned char*) "\n");
        // nl = nb of lines, nc = max nb of columns (tab-separated) in a line
        std::vector<std::string> lines = split_skip_empty(std::string(val), "\n");
        nl = (int) lines.size();
        for(i = 0 ; i < nl ; i++) {
            nc1 = (int) split_skip_empty(lines[i], "\t").size();
            if(nc1 > nc) nc = nc1;
        }
    }

    std::vector<std::string> args = split_skip_empty(std::string(ptr), "!");
    nb_args = (int) args.size();

    if(nb_args == 2) {
        topic = args[0].data();
        item = args[1].data();
    }
    else {
        topic = "Sheet1";
        if(nb_args == 1) item = args[0].data();
        else item = "R1C1";
    }

    rc = WscrDdeSet("Excel", topic,
                    IodeDdeXlsCell(item, 0, 0, nc, nl), (unsigned char*) val);
    return rc;
}

#else
int B_DDEGet(const std::string& arg, int unused)
{
    return -1;
}

char    *B_ExcelGetItem(char *arg)
{
    return 0;
}
int B_ExcelGet(const std::string& arg, int type)
{
    return -1;
}

int B_ExcelSet(const std::string& arg, int type)
{
    return -1;
}

int B_ExcelExecute(const std::string& arg, int unused)
{
    return -1;
}

int B_ExcelCmd(const std::string& cmd, const std::string& arg)
{
    return -1;
}

int B_ExcelWrite(const std::string& arg, int unused)
{
    return -1;
}

#endif

int B_ExcelOpen(const std::string& arg, int unused)
{
    return(B_ExcelCmd("OPEN", arg));
}

int B_ExcelClose(const std::string& arg, int unused)
{
    return(B_ExcelCmd("CLOSE", ""));
}

int B_ExcelPrint(const std::string& arg, int unused)
{
    return(B_ExcelCmd("PRINT", ""));
}

int B_ExcelSave(const std::string& arg, int unused)
{
    return(B_ExcelCmd("SAVE", ""));
}

int B_ExcelSaveAs(const std::string& arg, int unused)
{
    return(B_ExcelCmd("SAVE.AS", arg));
}

int B_ExcelNew(const std::string& arg, int unused)
{
    return(B_ExcelCmd("NEW(5)", ""));
}

/*
int B_ExcelSendKeys(char *arg)
{
    char    buffer[81];

    B_ExcelCmd("APP.MAXIMIZE()", NULL);

    sprintf(buffer, "SEND.KEYS(\"%s\", TRUE)", arg);
    return(B_ExcelCmd(buffer, NULL));
}
*/


int IodeFmtVal(char *buf, double val)
{
    if(IODE_IS_A_NUMBER(val)) {
        if(fabs(val) < 1e-12) val =0.0;
#ifdef REALD
        sprintf(buf, "%.15lg ", (double)(val));
#else
        sprintf(buf, "%.8lg ", (double)(val));
#endif
    }
    else
        sprintf(buf, "na ");
    return 0;
}

