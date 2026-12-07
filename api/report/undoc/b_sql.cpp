/**
 *  @header4iode
 * 
 *  IODE report @-functions for ODBC interface
 *  ------------------------------------------
 *  See b_rep_fns.c for a detailed explanation on the @-functions usage.
 *  Each function in this group has the same syntax:
 *  
 *      std::string <function_name>(const std::vector<std::string>& args)
 *
 *      @param [in] const std::vector<std::string>&  args   List of arguments of the function (sep = ',')
 *      @return     std::string                             computed value of the function
 *
 *  List of functions
 *  -----------------
 *      std::string RPS_Open(const std::vector<std::string>& args)    | @SqlOpen(dsn[,user,password])
 *      std::string RPS_Field(const std::vector<std::string>& args)   | @SqlField(field_number)
 *      std::string RPS_NbFlds(const std::vector<std::string>& args)  | @SqlNbFlds() 
 *      std::string RPS_Record(const std::vector<std::string>& args)  | @SqlRecord([fld_nb1[,fld_nb2]]) : all fields between fld_nb1 and fld_nb2
 *      std::string RPS_Query(const std::vector<std::string>& args)   | @SqlQuery(sql_select)
 *      std::string RPS_Next(const std::vector<std::string>& args)    | @SqlNext()
 *      std::string RPS_Close(const std::vector<std::string>& args)   | @SqlClose()
 *  
 *  TODO: rename b_sql.c in b_rep_sql.c
 */

#include "api/pch.h"
#include "api/report/undoc/undoc.h"

// These functions are NOT implemented: ODBC access is not available in IODE.
// They return "0" (except RPS_Close() which returns "1").
// The old implementation (Embarcadero 32 bits only) used the scr4 ODBC functions (scr4/odbc).

std::string RPS_Open(const std::vector<std::string>& args)
{
    return "0";
}


std::string RPS_Field(const std::vector<std::string>& args)
{
    return "0";
}

std::string RPS_NbFlds(const std::vector<std::string>& args)
{
    return "0";
}

std::string RPS_Record(const std::vector<std::string>& args)
{
    return "0";
}


std::string RPS_Query(const std::vector<std::string>& args)
{
    return "0";
}

std::string RPS_Sql(const std::vector<std::string>& args)
{
    return "0";
}

std::string RPS_Next(const std::vector<std::string>& args)
{
    return "0";
}

std::string RPS_Close(const std::vector<std::string>& args)
{
    return "1";
}

//KDB  *K_load_odbc(int ftype, char *odbc, int no, char **objs)
//{
//    KDB     *kdb = NULL;
//    return(kdb);
//}
