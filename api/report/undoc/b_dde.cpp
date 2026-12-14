/**
 *  @header4iode
 * 
 *  The report commands $Excel* and $DDEGet relied on DDE (Dynamic Data Exchange) to access 
 *  the Excel DDE server. DDE is no longer maintained: these commands are no longer supported 
 *  and only print a warning.
 *  
 *  List of functions 
 *  -----------------
 *      int B_ExcelDecimal(const std::string& arg, int unused)
 *      int B_ExcelThousand(const std::string& arg, int unused)
 *      int B_ExcelCurrency(const std::string& arg, int unused)
 *      int B_ExcelLang(const std::string& arg, int unused)
 *      int B_ExcelGet(const std::string& arg, int type)
 *      int B_ExcelSet(const std::string& arg, int type)
 *      int B_ExcelExecute(const std::string& arg, int unused)
 *      int B_ExcelWrite(const std::string& arg, int unused)
 *      int B_ExcelOpen(const std::string& arg, int unused)
 *      int B_ExcelClose(const std::string& arg, int unused)
 *      int B_ExcelPrint(const std::string& arg, int unused)
 *      int B_ExcelSave(const std::string& arg, int unused)
 *      int B_ExcelSaveAs(const std::string& arg, int unused)
 *      int B_ExcelNew(const std::string& arg, int unused)
 *      int B_DDEGet(const std::string& arg, int unused)
 *
 *      int IodeFmtVal(char *buf, double val)
 */
#include "api/pch.h"
#include "api/k_super.h"
#include "api/report/undoc/undoc.h"

/*
 * The report commands $Excel* and $DDEGet are no longer supported: they relied on DDE
 * (Dynamic Data Exchange), which is no longer maintained.
 * They only print a warning and return -1.
 */

int B_ExcelDecimal(const std::string& arg, int unused)
{
    kwarning("$ExcelDecimal: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelThousand(const std::string& arg, int unused)
{
    kwarning("$ExcelThousand: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelCurrency(const std::string& arg, int unused)
{
    kwarning("$ExcelCurrency: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelLang(const std::string& arg, int unused)
{
    kwarning("$ExcelLang: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelGet(const std::string& arg, int type)
{
    kwarning("$ExcelGet: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelSet(const std::string& arg, int type)
{
    kwarning("$ExcelSet: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelExecute(const std::string& arg, int unused)
{
    kwarning("$ExcelExecute: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelWrite(const std::string& arg, int unused)
{
    kwarning("$ExcelWrite: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelOpen(const std::string& arg, int unused)
{
    kwarning("$ExcelOpen: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelClose(const std::string& arg, int unused)
{
    kwarning("$ExcelClose: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelPrint(const std::string& arg, int unused)
{
    kwarning("$ExcelPrint: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelSave(const std::string& arg, int unused)
{
    kwarning("$ExcelSave: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelSaveAs(const std::string& arg, int unused)
{
    kwarning("$ExcelSaveAs: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_ExcelNew(const std::string& arg, int unused)
{
    kwarning("$ExcelNew: " + EXCEL_NOT_SUPPORTED_MSG);
    return -1;
}

int B_DDEGet(const std::string& arg, int unused)
{
    kwarning("$DDEGet: " + DDE_NOT_SUPPORTED_MSG);
    return -1;
}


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

