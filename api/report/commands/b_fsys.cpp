/**
 *  @header4iode
 * 
 *  Functions acting on files called by the report engine (see also b_rep_syntax.c). 
 *  
 *  List of Functions
 *  -----------------
 *      int B_SysRename(const std::string& arg, int unused)      $SysMoveFile filein fileout
 *      int B_SysCopy(const std::string& arg, int unused)        $SysCopyFile filein fileout
 *      int B_SysAppend(const std::string& arg, int unused)      $SysAppendFile filein fileout
 *      int B_SysDelete(const std::string& arg, int unused)      $SysDeleteFile file1 file2 ...
 *      int B_SysOemToUTF8(char *arg)   $SysOemToUTF8 inputfile outputfile
 *      int B_SysAnsiToUTF8(char *arg)  $SysAnsiToUTF8 inputfile outputfile
 *      int B_SysAnsiToOem(char *arg)   $SysAnsiToOem inputfile outputfile    
 *      int B_SysOemToAnsi(char *arg)   $SysOemToAnsi inputfile outputfile
 */
#include "api/b_errors.h"

#include "api/report/commands/commands.h"


/**
 *  Report function to rename a file. 
 *  
 *  Syntax: $SysMoveFile filein fileout
 *  
 *
 *  
 *  @params See b_data.c for details
 *  @return int     0 on success, -1 on error (file not found, syntax error...)
 */

int B_SysRename(const std::string& arg, int unused) 
{
    std::vector<std::string> tbl;
    int     ntbl = 0, rc = 0;

    tbl = split_skip_empty(std::string(arg), " ");
    ntbl = (int) tbl.size();
    if(ntbl != 2) {
        error_manager.append_error("Failed to rename file due to syntax error: '" + std::string(arg) + "'");
        rc = -1;
        goto fin;
    }

    rc = SCR_rename(tbl[0].data(), tbl[1].data());
    if(rc) 
        error_manager.append_error("Failed to rename file: '" + std::string(arg) + "'");

fin:
    return rc;
}


/**
 *  Syntax: $SysCopyFile filein fileout
 *  
 *
 */
int B_SysCopy(const std::string& arg, int unused) 
{
    std::vector<std::string> tbl;
    int     ntbl = 0, rc = 0;

    tbl = split_skip_empty(std::string(arg), " ");
    ntbl = (int) tbl.size();
    if(ntbl != 2) {
        error_manager.append_error("Failed to copy file dut to syntax error: '" + std::string(arg) + "'");
        rc = -1;
        goto fin;
    }

    rc = SCR_copy_file(tbl[0].data(), tbl[1].data());
    if(rc) 
        error_manager.append_error("Failed to copy file: '" + std::string(arg) + "'");

fin:
    return rc;
}


/**
 *  Syntax: $SysAppendFile filein fileout
 *  
 *
 */
int B_SysAppend(const std::string& arg, int unused) 
{
    std::vector<std::string> tbl;
    int     ntbl = 0, rc = 0;

    tbl = split_skip_empty(std::string(arg), " ");
    ntbl = (int) tbl.size();
    if(ntbl != 2) {
        error_manager.append_error("Failed to append file due to syntax error: '" + std::string(arg) + "'");
        rc = -1;
        goto fin;
    }

    rc = SCR_append_file(tbl[0].data(), tbl[1].data());
    if(rc) 
        error_manager.append_error("Failed to append file: '" + std::string(arg) + "'");

fin:
    return rc;
}


/**
 *  Syntax: $SysDeleteFile file1 file2 ...
 *  
 *
 */
int B_SysDelete(const std::string& arg, int unused) 
{
    std::vector<std::string> tbl;
    int     ntbl = 0, rc = 0, i;

    tbl = split_skip_empty(std::string(arg), " ");
    ntbl = (int) tbl.size();
    if(ntbl < 1) {
        error_manager.append_error("Failed to delete file(s) due to syntax error: '" + std::string(arg) + "'");
        rc = -1;
        goto fin;
    }

    for(i = 0 ; i < ntbl ; i++) 
        _unlink(tbl[i].data());

fin:
    return rc;
}

/**
 *  Converts an oem-850- or ansi-coded file to UTF8.
 *  
 *  @param [in] char*   arg     input and output filenames (required)
 *  @param [in] int     isansi  0 if the input file is oem-coded, 1 for ansi Windows-1252 
 *  @return     int             -1 on syntax error
 *                              return code of convert_file_to_utf8() on error
 *  
 *  @see convert_file_to_utf8() (api/utils/utils.h)
 *  
 */
static int B_SysOemAnsiToUTF8(const std::string& arg, int isansi)
{
    std::vector<std::string> tbl;
    int     ntbl = 0, rc = 0;

    tbl = split_skip_empty(std::string(arg), " ");
    ntbl = (int) tbl.size();
    if(ntbl != 2) {
        std::string error_msg = "Failed to convert to UTF-8. Input and output file required: '";
        error_msg += std::string(arg) + "'";
        error_manager.append_error(error_msg);
        rc = -1;
        goto fin;
    }

    rc = convert_file_to_utf8(tbl[0], tbl[1], isansi != 0);
    if(rc) 
        error_manager.append_error("Failed to convert to UTF-8: '" + std::string(arg) + "'");

fin:
    return rc;
}

/**
 *  Syntax: $SysOemToUTF8 inputfile outputfile
 *  
 *
 */
int B_SysOemToUTF8(const std::string& arg, int unused)
{
    return(B_SysOemAnsiToUTF8(arg, 0));
}


/**
 *  Syntax: $SysAnsiToUTF8 inputfile outputfile
 *  
 *
 */
int B_SysAnsiToUTF8(const std::string& arg, int unused)
{
    return(B_SysOemAnsiToUTF8(arg, 1));
}


/**
 *  Convert an OEM-850 coded file to Windows-1252 encoding or vice-versa.
 *  
 *  @param [in] char*   arg     names of input and output files. 
 *                              Spaces are not allowed in the filenames.
 *                              The output file is replaced.
 *  @param [in] int     isansi  0 if input file is OEM-coded, 1 if it is ansi-coded
 *  @return     int             0 on success, -1 on error (syntax, file does not exist...)
 *  
 */
static int B_SysOemOrAnsiToAnsiOrOem(const std::string& arg, int isansi)
{
    std::vector<std::string> tbl = split_skip_empty(arg, " ");
    if(tbl.size() != 2)
    {
        error_manager.append_error("Input and output file required: '" + arg + "'");
        return -1;
    }

    // the input file is read before the output file is created: they can be the same file
    std::string content;
    int rc = read_binary_file(tbl[0], content);
    if(rc == 0)
    {
        std::ofstream out(tbl[1], std::ios::binary);
        out << (isansi ? ansi_to_oem(content) : oem_to_ansi(content));
        out.close();
        if(!out) rc = -1;
    }
    if(rc != 0)
    {
        error_manager.append_error(tbl[0] + " or " + tbl[1] + ": access denied");
        return -1;
    }
    return 0;
}

/**
 *  Syntax: $SysAnsiToOem inputfile outputfile
 *  
 *
 */
int B_SysAnsiToOem(const std::string& arg, int unused)
{
     return(B_SysOemOrAnsiToAnsiOrOem(arg, 1));
}

/**
 *  Syntax: $SysOemToAnsi inputfile outputfile
 *  
 *
 */
int B_SysOemToAnsi(const std::string& arg, int unused)
{
     return(B_SysOemOrAnsiToAnsiOrOem(arg, 0));
}
