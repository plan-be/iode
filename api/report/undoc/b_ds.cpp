/**
 *  @header4iode
 *
 *  The report command $DSImportDb relied on the DDE server of Datastream (DSDDE). 
 *  DDE (Dynamic Data Exchange) is no longer maintained: this command is no longer supported 
 *  and only prints a warning.
 *  
 *  List of functions 
 *  -----------------
 *      int B_DSImportDb(const std::string& arg, int unused)
 */ 
#include "api/pch.h"
#include "api/k_super.h"
#include "api/report/undoc/undoc.h"


// The report command $DSImportDb is no longer supported: it relied on the DDE server
// of Datastream (DSDDE) and DDE is no longer maintained. It only prints a warning.
int B_DSImportDb(const std::string& arg, int unused)
{
    kwarning("$DSImportDb: " + DDE_NOT_SUPPORTED_MSG);
    return -1;
}
