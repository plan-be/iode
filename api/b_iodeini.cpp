/**
 *  @header4iode
 * 
 *  Functions to read and write parameters in iode.ini. 
 *  
 *  List of functions
 *  -----------------
 *      int ini_read_text_parm(filename, section, parm, value, lg)                          Reads a text parameter in a .ini file
 *      int ini_read_num_parm(filename, section, parm, num)                                 Reads an integer parameter in a .ini file
 *      int ini_read_yn_parm(filename, section, parm)                                       Reads a Y/N parameter in a .ini file
 *      int ini_write_parm(filename, section, parm, value)                                  Saves a parameter in a .ini file
 *      void B_IodeIniFile()                                                               Retrieves the path to the iode.ini file 
 *      int B_IniReadText(char* section, char* parm, char* res, int maxlen, char* dft)      Reads a text parameter in the current iode.ini file.
 *      int B_IniReadChar(char* section, char* parm, char dft)                              Reads a character parameter in the current iode.ini file.
 *      int B_IniReadNum(char* section, char* parm, int dft)                                Reads a integer parameter in the current iode.ini file. 
 *      int B_IniReadYN(char* section, char* parm, int dft)                                 Reads a Y/N parameter in the current iode.ini file. 
 *      int B_IniWriteText(char* section, char* parm, char* val)                            Saves a text parameter in the current iode.ini file
 *      int B_IniWriteChar(char* section, char* parm, char val)                             Saves a char parameter in the current iode.ini file
 *      int B_IniWriteNum(char* section, char* parm, int val)                               Saves a integer parameter in the current iode.ini file
 *      int B_IniWriteYN(char* section, char* parm, int val)                                Saves a boolean parameter in the current iode.ini file
 *      void B_A2mGetGnlParms()             Reads the Section "A2MGNL" of the iode.ini file
 *      void B_A2mSaveGnlParms()            Rewrites the Section "A2MGNL" of the iode.ini file with the current values of A2M* variables.
 *      void B_A2mGetRtfParms()             Reads the Section "A2MRTF" of the iode.ini file
 *      void B_A2mSaveRtfParms()            Rewrites the Section "A2MRTF" of the iode.ini file with the current values of A2M* variables.
 *      void B_A2mGetHtmlParms()            Reads the Section "A2MHTML" of the iode.ini file
 *      void B_A2mSaveHtmlParms()           Rewrites the Section "A2MHTML" of the iode.ini file with the current values of A2M* variables.
 *      void B_A2mGetMifParms()             Reads the Section "A2MMIF" of the iode.ini file
 *      void B_A2mSaveMifParms()            Rewrites the Section "A2MMIF" of the iode.ini file with the current values of A2M* variables.
 *      void B_A2mGetGdiParms()             Reads the Section "A2MGDI" of the iode.ini file
 *      void B_A2mSaveGdiParms()            Rewrites the Section "A2MGDI" of the iode.ini file with the current values of A2M* variables.
 *      void B_A2mGetGIFParms()             Reads the Section "A2MGIF" of the iode.ini file (does nothing)
 *      void B_A2mSaveGIFParms()            Rewrites the Section "A2MGIF" of the iode.ini file (does nothing)
 *      void B_A2mGetCsvParms()             Reads the Section "A2MCSV" of the iode.ini file (does nothing)
 *      void B_A2mSaveCsvParms()            Rewrites the Section "A2MCSV" of the iode.ini file (does nothing)
 *      void B_A2mGetAllParms()             Reads all sections of iode.ini related to A2M.
 *      void B_A2mSaveAllParms()            Rewrites all sections of iode.ini related to A2M with the current values of A2M* variables.
 *
 *  List of global variables
 *  ------------------------
 *      char* ODE_INIFILE       Name of the iode.ini file
 */
#include "api/pch.h"
#include "api/b_iodeini.h"
#include "api/b_a2mini.h"       // B_A2mSetRtfTitle(), B_A2mSetRtfCopy(), W_* globals


int A2mGIF_HTML(A2MGRF *go, unsigned char* filename)
{
    return 0;
}


/* ======================================================================== *
 *  Generic .ini files                                                      *
 *                                                                          *
 *  C++ versions of the functions IniReadTxtParm(), IniReadNumParm(),       *
 *  IniReadYNParm() and IniWriteParm() of scr4/ini, with the same rules.    *
 * ======================================================================== */

// Maximum number of chars of a line + 1 when reading (IniRead()) or rewriting (IniWriteParm()) a .ini file
constexpr int INI_READ_LINE_LG  = 4095;
constexpr int INI_WRITE_LINE_LG = 510;

/**
 *  Reads the next line of fd (same rules as SCR_read_line()): the '\n' is read but not stored
 *  and only the first lg - 1 chars of the line are kept. The line stops at its first '\0' char
 *  (as the C string of SCR_read_line()).
 *
 *  @param [in]  fd     FILE*           opened file
 *  @param [out] line   std::string&    line read
 *  @param [in]  lg     int             max number of chars of the line + 1
 *  @return             bool            false if the end of the file is reached before any char is read
 */
static bool ini_read_line(FILE* fd, std::string& line, const int lg)
{
    int ch;

    line.clear();
    while(true)
    {
        ch = getc(fd);
        if(ch == '\n' || ch == EOF)
        {
            if(line.empty() && ch == EOF)
                return false;
            break;
        }
        if((int) line.size() < lg - 1)
            line.push_back((char) ch);
    }

    size_t pos = line.find('\0');
    if(pos != std::string::npos)
        line.resize(pos);
    return true;
}

/**
 *  Same as U_ljust_text() followed by SCR_strip(): removes the leading spaces (as SCR_is_space():
 *  ' ', '\t', '\n', '\r', '\v', '\f') and the trailing chars <= ' '.
 */
static std::string ini_trim(const std::string& str)
{
    static const std::string_view spaces(" \t\n\r\v\f");

    size_t begin = 0;
    while(begin < str.size() && spaces.find(str[begin]) != std::string_view::npos)
        begin++;

    size_t end = str.size();
    while(end > begin && (unsigned char) str[end - 1] <= ' ')
        end--;

    return str.substr(begin, end - begin);
}

/**
 *  Same as SCR_strip(): removes the trailing chars <= ' '.
 */
static void ini_strip(std::string& str)
{
    size_t end = str.size();
    while(end > 0 && (unsigned char) str[end - 1] <= ' ')
        end--;
    str.resize(end);
}

/**
 *  Same as SCR_upper(): converts to uppercase, CP850 accented letters included
 *  (converted to their unaccented capital).
 */
static void ini_upper(std::string& str)
{
    for(char& ch : str)
        ch = (char) SCR_upper_char((unsigned char) ch);
}

/**
 *  Reads the value of the parameter parm of the section [section] in a .ini file
 *  (C++ version of IniReadTxtParm()).
 *
 *  Rules:
 *    - the leading spaces and the trailing chars <= ' ' of each line are removed;
 *      empty lines and lines starting with ';' are skipped
 *    - a line [name] starts a section: name is converted to uppercase (CP850 included) and the
 *      first section whose name *starts with* section is used: section must be in uppercase
 *    - in that section (up to the next section), a line "name=value" is a parameter: name is
 *      converted to uppercase and its trailing spaces removed, then compared with parm
 *      (case-sensitive: parm must be in uppercase). value is the text after the first '='
 *      (its leading spaces are kept)
 *
 *  @param [in]  filename   std::string     .ini file
 *  @param [in]  section    std::string     section name (uppercase)
 *  @param [in]  parm       std::string     parameter name (uppercase)
 *  @param [out] value      std::string&    value of the parameter, at most lg chars.
 *                                          Unchanged if the file or the section is not found,
 *                                          "" if the parameter is not found in the section
 *  @param [in]  lg         int             maximum length of value
 *  @return                 int             0 if the parameter is found, -1 otherwise
 */
int ini_read_text_parm(const std::string& filename, const std::string& section, const std::string& parm,
                       std::string& value, const int lg)
{
    FILE* fd = fopen(filename.c_str(), "r");
    if(fd == NULL)
        return -1;

    bool in_section = false;
    std::string line;
    std::string name;
    while(ini_read_line(fd, line, INI_READ_LINE_LG))
    {
        line = ini_trim(line);
        if(line.empty() || line[0] == ';')
            continue;

        // section
        if(line[0] == '[')
        {
            // end of the requested section -> parameter not found
            if(in_section)
                break;
            name = line.substr(1);
            if(!name.empty() && name.back() == ']')
                name.pop_back();
            ini_upper(name);
            in_section = name.starts_with(section);
            continue;
        }

        if(!in_section)
            continue;

        // parameter
        size_t pos = line.find('=');
        if(pos == std::string::npos)
            continue;
        name = line.substr(0, pos);
        ini_upper(name);
        ini_strip(name);
        if(name == parm)
        {
            value = line.substr(pos + 1, (size_t) std::max(lg, 0));
            fclose(fd);
            return 0;
        }
    }

    fclose(fd);
    // the section was found but not the parameter
    if(in_section)
        value.clear();
    return -1;
}

/**
 *  Reads the integer value of the parameter parm of the section [section] in a .ini file
 *  (C++ version of IniReadNumParm()). See ini_read_text_parm() for the rules.
 *
 *  The value (at most 30 chars) is converted by atoi(): 0 if it is not a number.
 *
 *  @param [in]  filename   std::string     .ini file
 *  @param [in]  section    std::string     section name (uppercase)
 *  @param [in]  parm       std::string     parameter name (uppercase)
 *  @param [out] num        int&            value of the parameter. Unchanged if not found
 *  @return                 int             0 if the parameter is found, -1 otherwise
 */
int ini_read_num_parm(const std::string& filename, const std::string& section, const std::string& parm, int& num)
{
    std::string value;

    if(ini_read_text_parm(filename, section, parm, value, 30) != 0)
        return -1;
    num = atoi(value.c_str());
    return 0;
}

/**
 *  Reads the Yes/No value of the parameter parm of the section [section] in a .ini file
 *  (C++ version of IniReadYNParm()). See ini_read_text_parm() for the rules.
 *
 *  @param [in]  filename   std::string     .ini file
 *  @param [in]  section    std::string     section name (uppercase)
 *  @param [in]  parm       std::string     parameter name (uppercase)
 *  @return                 int             1 if the value (at most 255 chars), without its ' ' chars,
 *                                          starts with 'y', 'j', '1' or 'o' (upper or lower case),
 *                                          0 otherwise, -1 if the parameter is not found
 */
int ini_read_yn_parm(const std::string& filename, const std::string& section, const std::string& parm)
{
    std::string value;

    if(ini_read_text_parm(filename, section, parm, value, 255) != 0)
        return -1;

    size_t pos = value.find_first_not_of(' ');
    if(pos == std::string::npos)
        return 0;
    char ch = value[pos];
    if(ch >= 'A' && ch <= 'Z')
        ch = ch - 'A' + 'a';
    return (ch == 'y' || ch == 'j' || ch == '1' || ch == 'o') ? 1 : 0;
}

/**
 *  Same as IniIsSection(): checks if line is a section line "[name]" (after removing the
 *  leading and trailing spaces). If section is not NULL, the name must also be equal to section
 *  (case-insensitive, CP850 included).
 */
static bool ini_is_section(const std::string& line, const char* section)
{
    std::string str = ini_trim(line);
    if(str.size() < 2 || str.front() != '[' || str.back() != ']')
        return false;
    if(section == NULL)
        return true;
    std::string name = str.substr(1, str.size() - 2);
    return SCR_cstrcmp((unsigned char*) name.c_str(), (unsigned char*) section) == 0;
}

/**
 *  Same as IniIsParm(): checks if line is the parameter line "parm=..." (after removing the
 *  leading and trailing spaces). The name before '=' is compared with parm case-insensitively
 *  (CP850 included), *without* removing its trailing spaces.
 */
static bool ini_is_parm(const std::string& line, const std::string& parm)
{
    std::string str = ini_trim(line);
    size_t pos = str.find('=');
    if(pos == std::string::npos || pos == 0)
        return false;
    std::string name = str.substr(0, pos);
    return SCR_cstrcmp((unsigned char*) name.c_str(), (unsigned char*) parm.c_str()) == 0;
}

/**
 *  Replaces the value of the parameter parm of the section [section] in a .ini file
 *  (C++ version of IniWriteParm()).
 *
 *  Rules:
 *    - the file is first renamed to the same name with the extension .old (an existing .old file
 *      is deleted), then rewritten line by line (lines longer than 509 chars are truncated).
 *      The .old file stays on disk. If the file does not exist, the function fails (no new file)
 *    - the section and the parameter names are compared case-insensitively (CP850 included)
 *    - the first line of the parameter in the section is replaced by "parm=value". If the
 *      parameter is not in the section, "parm=value" is added at the end of the section.
 *      If the section does not exist, "\n[section]\nparm=value" is added at the end of the file
 *
 *  @param [in]  filename   std::string     .ini file
 *  @param [in]  section    std::string     section name
 *  @param [in]  parm       std::string     parameter name
 *  @param [in]  value      std::string     new value
 *  @return                 int             0 on success, -1 if the file cannot be renamed, read or created
 */
int ini_write_parm(const std::string& filename, const std::string& section, const std::string& parm,
                   const std::string& value)
{
    std::string old_filename = std::filesystem::path(filename).replace_extension(".old").string();
    std::remove(old_filename.c_str());
    if(std::rename(filename.c_str(), old_filename.c_str()) != 0)
        return -1;

    FILE* fd = fopen(old_filename.c_str(), "r");
    if(fd == NULL)
        return -1;
    FILE* fdo = fopen(filename.c_str(), "w+");
    if(fdo == NULL)
    {
        fclose(fd);
        return -1;
    }

    std::string parm_line = parm + "=" + value + "\n";
    auto write = [fdo](const std::string& str) { fwrite(str.c_str(), 1, str.size(), fdo); };

    bool written = false;
    bool check_line;
    std::string line;
    while(ini_read_line(fd, line, INI_WRITE_LINE_LG))
    {
        check_line = true;
        while(check_line)
        {
            check_line = false;

            // not the requested section: line copied
            if(!ini_is_section(line, section.c_str()))
            {
                write(line + "\n");
                break;
            }

            // requested section
            write(line + "\n");
            while(true)
            {
                // end of the file reached in the section: add the parameter
                if(!ini_read_line(fd, line, INI_WRITE_LINE_LG))
                {
                    write(parm_line);
                    written = true;
                    break;
                }
                // next section
                if(ini_is_section(line, NULL))
                {
                    if(!written)
                    {
                        // add the parameter at the end of the requested section and copy the
                        // section line *without* checking it again (as IniWriteParm(): even if
                        // the requested section is repeated)
                        write(parm_line);
                        write(line + "\n");
                        written = true;
                    }
                    else
                        // check the section line again (the requested section may be repeated)
                        check_line = true;
                    break;
                }
                // requested parameter: replaced
                if(ini_is_parm(line, parm))
                {
                    write(parm_line);
                    written = true;
                    break;
                }
                // other line: copied
                write(line + "\n");
            }
        }
    }

    // section not found: added at the end of the file
    if(!written)
        write("\n[" + section + "]\n" + parm_line);

    fclose(fd);
    fclose(fdo);
    return 0;
}

/**
 *  Retrieves the path to the iode.ini file and stores the result in the global ODE_INIFILE. 
 *  The path is constructed by appending "iode.ini" to the path of the current executable.
 *  
 *  If ODE_INIFILE is not null (the path is already calculated), the function returns immediately.
 */
void B_IodeIniFile()
{
	char 	module[1024], file[1024];

    // Get module directory (c:/iode p.ex)
    if(ODE_INIFILE) 
        return;
    
#ifdef __GNUC__
    readlink("/proc/self/exe", module, sizeof(module) - 1);
#else
    GetModuleFileName(0, (char*) module, 1000);
#endif
    SCR_split_dir(module, file);
	sprintf(file, "%s\\iode.ini", module);
	ODE_INIFILE = (char*) SCR_stracpy((unsigned char*) file);
    //printf("iode.ini file: %s\n", ODE_INIFILE);
}


/**
 *  Reads a text parameter in the current iode.ini file. This file path is calculed by B_IodeIniFile().
 *  The read parameter must be located in [section] parm=xxx.
 *  
 *  Ex.
 *      [A2MGNL]        -> section=A2MGNL
 *      ESC=\           -> parm=ESC, value=\
 *      SEP=@
    
 *      [A2MGDI]
 *      PGHEADER=Header
 *      PGHEADER=Footer %d
 *      FONTSIZE=10
 *  
 *  
 *  @param [in] section     char*   section of the parameter: a section starts with a line containing [section]
 *  @param [in] parm        char*   parameter in [section]: keyword followed by =
 *  @param [in] res         char*   pointer to the result
 *  @param [in] maxlen      int     maximum length of res
 *  @param [in] dft         char*   if [section] parm= is not found, dft is copied to res
 *  @return                 int     0 if the entry is found, -1 otherwise
 *  
 */
int B_IniReadText(char* section, char* parm, char* res, int maxlen, char* dft)
{
    int     rc;
    std::string value;

    B_IodeIniFile();
	rc = ini_read_text_parm(ODE_INIFILE, section, parm, value, maxlen);
    if(rc < 0)
        strcpy(res, dft);
    else
        strcpy(res, value.c_str());     // value has at most maxlen chars
    return rc;
}


/**
 *  Saves a text parameter in the current iode.ini file. This file path is calculed by B_IodeIniFile().
 *  The written parameter will be located in [section] parm=xxx.
 *  
 *  @param [in] section     char*   section of the parameter: a section starts with a line containing [section]
 *  @param [in] parm        char*   parameter in [section]: keyword followed by =
 *  @param [in] val         char*   pointer to the parameter value
 *  @return                 int     0 if the new entry is saved, -1 otherwise (e.e.: file not writable)
 */
int B_IniWriteText(char* section, char* parm, char* val)
{
    B_IodeIniFile();
	return(ini_write_parm(ODE_INIFILE, section, parm, val));
}


/**
 *  Reads a character parameter in the current iode.ini file. 
 *  
 *  See B_IniReadText() for an example.
 *  
 *  @param [in] section     char*   section of the parameter: a section starts with a line containing [section]
 *  @param [in] parm        char*   parameter in [section]: keyword followed by =
 *  @param [in] dft         char    default value if [section] parm= is not found, 
 *  @return                 int     the entry found or dft is not found
 *  
 */
int B_IniReadChar(char* section, char* parm, char dft)
{
    std::string value;
    int     rc;

    B_IodeIniFile();
	rc = ini_read_text_parm(ODE_INIFILE, section, parm, value, 80);
    return(rc < 0 ? dft : value[0]);    // '\0' if the value is empty
}


/**
 *  Saves a character parameter in the current iode.ini file. This file path is calculed by B_IodeIniFile().
 *  The written parameter will be located in [section] parm=xxx.
 *  
 *  @param [in] section     char*   section of the parameter: a section starts with a line containing [section]
 *  @param [in] parm        char*   parameter in [section]: keyword followed by =
 *  @param [in] val         int     new value of the parameter 
 *  @return                 int     0 if the new entry is saved, -1 otherwise (e.e.: file not writable)
 *  
 */
int B_IniWriteChar(char* section, char* parm, char val)
{
    char    buf[81];

    buf[0] = val;
    buf[1] = 0;
    return(B_IniWriteText(section, parm, buf));
}


/**
 *  Reads a integer parameter in the current iode.ini file. 
 *  
 *  See B_IniReadText() for an example.
 *  
 *  @param [in] section     char*   section of the parameter: a section starts with a line containing [section]
 *  @param [in] parm        char*   parameter in [section]: keyword followed by =
 *  @param [in] dft         char    default value if [section] parm= is not found, 
 *  @return                 int     the entry found or dft is not found
 *  
 */
int B_IniReadNum(char* section, char* parm, int dft)
{
    int val, res;
    
    B_IodeIniFile();
	res = ini_read_num_parm(ODE_INIFILE, section, parm, val);
    return(res < 0 ? dft : val);
}


/**
 *  Saves a integer parameter in the current iode.ini file. This file path is calculed by B_IodeIniFile().
 *  The written parameter will be located in [section] parm=xxx.
 *  
 *  @param [in] section     char*   section of the parameter: a section starts with a line containing [section]
 *  @param [in] parm        char*   parameter in [section]: keyword followed by =
 *  @param [in] val         int     new value of the parameter 
 *  @return                 int     0 if the new entry is saved, -1 otherwise (e.e.: file not writable)
 */
int B_IniWriteNum(char* section, char* parm, int val)
{
    char    buf[512];

    sprintf(buf, "%d", val);
    return(B_IniWriteText(section, parm, buf));
}


/**
 *  Reads a Y/N parameter in the current iode.ini file. 
 *  
 *  See B_IniReadText() for an example.
 *  
 *  @param [in] section     char*   section of the parameter: a section starts with a line containing [section]
 *  @param [in] parm        char*   parameter in [section]: keyword followed by =
 *  @param [in] dft         char    default value if [section] parm= is not found, 
 *  @return                 int     1 if the parameter begins with y,j,1 or o. 0 otherwise
 *                                  dft if the [section] parm is not found
 */
int B_IniReadYN(char* section, char* parm, int dft)
{
    int res;
    
    B_IodeIniFile();
	res = ini_read_yn_parm(ODE_INIFILE, section, parm);
    return((res < 0) ? dft : res);
}


/**
 *  Saves a boolean parameter in the current iode.ini file. This file path is calculed by B_IodeIniFile().
 *  The written parameter will be located in [section] parm=xxx.
 *  
 *  @param [in] section     char*   section of the parameter: a section starts with a line containing [section]
 *  @param [in] parm        char*   parameter in [section]: keyword followed by =
 *  @param [in] val         int     new value of the parameter: if null, 0 is written, if not null, 1 is written
 *  @return                 int     0 if the new entry is saved, -1 otherwise (e.e.: file not writable)
 */
int B_IniWriteYN(char* section, char* parm, int val)
{
    char    buf[512];
    
    if(val) strcpy(buf, "1");
    else    strcpy(buf, "0");
    
    return(B_IniWriteText(section, parm, buf));
}


/* ======================================================================== *
 *  A2M parameters (print settings) in iode.ini                             *
 * ======================================================================== */

/**
 *  Reads the Section "A2MGNL" of the iode.ini file and stores the
 *  read values in A2M* variables (see code for the complete list).
 *  
 *  These variables are A2M data used for reading A2M files and 
 *  for generating most of the output formats.
 *  
 *  Some other global vars are also (re-)defined here: W_a2mapp.
 *  
 *  See http://www.xon.be/scr4/libs1/libs1456.htm for more informations.
 */
void B_A2mGetGnlParms()
{
    A2M_ESCCH   = B_IniReadChar("A2MGNL", "ESC", '\\');     // See https://iode.plan.be/doku.php?id=caracteres_reserves
    A2M_DEFCH   = B_IniReadChar("A2MGNL", "DEF", '&');      // Id.
    A2M_CMDCH   = B_IniReadChar("A2MGNL", "CMD", '.');      // Id.
    A2M_SEPCH   = B_IniReadChar("A2MGNL", "SEP", '&');      // id.

    A2M_LFON    = B_IniReadYN("A2MGNL", "LFON",   0);       // Keep special chars (carriage return, linefeed). See https://iode.plan.be/doku.php?id=blancs_et_sauts_de_lignes
    A2M_BLON    = B_IniReadYN("A2MGNL", "BLON",   0);       // id.
    W_a2mapp    = B_IniReadYN("A2MGNL", "APPEND", 0);       
    A2M_GWIDTH  = 0.1 * B_IniReadNum("A2MGNL", "GW", 160);      
    A2M_GHEIGHT = 0.1 * B_IniReadNum("A2MGNL", "GH", 100);

    A2M_BACKCOLOR = B_IniReadChar("A2MGNL", "COL", 'b');
    A2M_BACKBRUSH = B_IniReadNum ("A2MGNL", "PCT", 0);
    A2M_BOXWIDTH  = B_IniReadNum ("A2MGNL", "BOX", 0);
    
    B_IniReadText("A2MGNL", "TAG", (char*) A2M_CURTAG, 40, "par_1");
    SCR_sqz(A2M_CURTAG);
}

/**
 *  Rewrites the Section "A2MGNL" of the iode.ini file with the current values of A2M* variables.
 */
void B_A2mSaveGnlParms()
{    
    B_IniWriteChar("A2MGNL", "ESC", A2M_ESCCH);             // See https://iode.plan.be/doku.php?id=caracteres_reserves
    B_IniWriteChar("A2MGNL", "SEP", A2M_SEPCH);             // Id.
    B_IniWriteChar("A2MGNL", "DEF", A2M_DEFCH);             // Id.
    B_IniWriteChar("A2MGNL", "CMD", A2M_CMDCH);             // Id.

    B_IniWriteYN("A2MGNL", "LFON",   A2M_LFON);             // See https://iode.plan.be/doku.php?id=blancs_et_sauts_de_lignes
    B_IniWriteYN("A2MGNL", "BLON",   A2M_BLON);             // id.
    B_IniWriteYN("A2MGNL", "APPEND", W_a2mapp);
    B_IniWriteNum("A2MGNL", "GW",    (int)(10 * A2M_GWIDTH ));  
    B_IniWriteNum("A2MGNL", "GH",    (int)(10 * A2M_GHEIGHT));

    B_IniWriteChar("A2MGNL", "COL", A2M_BACKCOLOR);         
    B_IniWriteNum ("A2MGNL", "PCT", A2M_BACKBRUSH);
    B_IniWriteNum ("A2MGNL", "BOX", A2M_BOXWIDTH );
    
    SCR_sqz(A2M_CURTAG);
    B_IniWriteText("A2MGNL", "TAG", (char*) A2M_CURTAG);
}


/**
 *  Reads the Section "A2MRTF" of the iode.ini file and stores the
 *  read values in A2M* variables (see code for the complete list).
 *  
 *  These variables are A2M parameters used during the generation of files 
 *  in RTF format.
 *  
 *  See http://www.xon.be/scr4/libs1/libs1456.htm for more informations.
 */
void B_A2mGetRtfParms()
{
//    B_A2mGetGnlParms();
    char title[512];

    A2M_NUMBERS      = B_IniReadYN  ("A2MRTF", "PARANUM",       0);    
    A2M_FONTSIZE     = B_IniReadNum ("A2MRTF", "FONTSIZE",      10);
    A2M_FONTFAMILY   = B_IniReadChar("A2MRTF", "FONTFAMILY",    'H');
    A2M_FONTINCR     = B_IniReadNum ("A2MRTF", "FONTINCR",      2);

    A2M_RTF_TWIDTH   = B_IniReadNum ("A2MRTF", "TWIDTH",        165);
    A2M_RTF_TCOL1    = B_IniReadNum ("A2MRTF", "TCOL1",         60);
    A2M_RTF_TCOLN    = B_IniReadNum ("A2MRTF", "TCOLN",         15);
    A2M_TFONTFAMILY  = B_IniReadChar("A2MRTF", "TFONTFAMILY",   'H');
    A2M_TFONTSIZE    = B_IniReadNum ("A2MRTF", "TFONTSIZE",     10);

    A2M_RTF_TCOLOR   = B_IniReadYN  ("A2MRTF", "TCOLOR",        0);
    A2M_RTF_TSPLIT   = B_IniReadYN  ("A2MRTF", "TSPLIT",        0);
    A2M_RTF_TBORDER  = B_IniReadYN  ("A2MRTF", "TBORDER",       0);
    A2M_RTF_VLINES   = B_IniReadYN  ("A2MRTF", "TVLINES",       0);
    A2M_RTF_HLINES   = B_IniReadYN  ("A2MRTF", "THLINES",       0);
    
    A2M_RTF_COMPRESS = B_IniReadYN  ("A2MRTF", "COMPRESS",      0);
    A2M_RTF_TOC      = B_IniReadYN  ("A2MRTF", "TOC",           0);
    W_rtfhelp        = B_IniReadYN  ("A2MRTF", "HCW",           0);
    
    B_IniReadText("A2MRTF", "TITLE", title, 511, "");
    B_A2mSetRtfTitle((unsigned char*) title);
    B_IniReadText("A2MRTF", "COPYR", title, 511, "");
    B_A2mSetRtfCopy((unsigned char*) title);
}


/**
 *  Rewrites the Section "A2MRTF" of the iode.ini file  with the current values of A2M* variables.
 *  
 *  See http://www.xon.be/scr4/libs1/libs1456.htm for more informations.
 */
void B_A2mSaveRtfParms()
{
//    B_A2mGetGnlParms();
    char title[512];

    B_IniWriteYN  ("A2MRTF", "PARANUM",    A2M_NUMBERS    );
    B_IniWriteNum ("A2MRTF", "FONTSIZE",   A2M_FONTSIZE   );
    B_IniWriteChar("A2MRTF", "FONTFAMILY", A2M_FONTFAMILY );
    B_IniWriteNum ("A2MRTF", "FONTINCR",   A2M_FONTINCR   );

    B_IniWriteNum ("A2MRTF", "TWIDTH",      A2M_RTF_TWIDTH );
    B_IniWriteNum ("A2MRTF", "TCOL1",       A2M_RTF_TCOL1  );
    B_IniWriteNum ("A2MRTF", "TCOLN",       A2M_RTF_TCOLN  );
    B_IniWriteChar("A2MRTF", "TFONTFAMILY", A2M_TFONTFAMILY);
    B_IniWriteNum ("A2MRTF", "TFONTSIZE",   A2M_TFONTSIZE  );

    B_IniWriteYN  ("A2MRTF", "TCOLOR",  A2M_RTF_TCOLOR );
    B_IniWriteYN  ("A2MRTF", "TSPLIT",  A2M_RTF_TSPLIT );
    B_IniWriteYN  ("A2MRTF", "TBORDER", A2M_RTF_TBORDER);
    B_IniWriteYN  ("A2MRTF", "TVLINES", A2M_RTF_VLINES );
    B_IniWriteYN  ("A2MRTF", "THLINES", A2M_RTF_HLINES );
    
    B_IniWriteYN  ("A2MRTF", "COMPRESS", A2M_RTF_COMPRESS);
    B_IniWriteYN  ("A2MRTF", "TOC",      A2M_RTF_TOC     );
    B_IniWriteYN  ("A2MRTF", "HCW",      W_rtfhelp       );
    
    SCR_strlcpy((unsigned char*) title, A2M_RTF_TITLE, sizeof(title) - 1);
    SCR_AnsiToOem((unsigned char*) title, (unsigned char*) title);
    B_IniWriteText("A2MRTF", "TITLE", title); 

    SCR_strlcpy((unsigned char*) title, A2M_RTF_COPYRIGHT, sizeof(title) - 1);
    SCR_AnsiToOem((unsigned char*) title, (unsigned char*) title);
    B_IniWriteText("A2MRTF", "COPYR", title); 
}


/**
 *  Reads the Section "A2MHTML" of the iode.ini file and stores the
 *  read values in A2M* variables (see code for the complete list).
 *  
 *  These variables are A2M parameters used during the generation of files 
 *  in HTML format.
 *  
 *  See also http://www.xon.be/scr4/libs1/libs1460.htm.
 */
void B_A2mGetHtmlParms()
{
    char buffer[512];
    //B_A2mGetGnlParms();
    A2M_NUMBERS      = B_IniReadYN  ("A2MHTML", "PARANUM", 0);
    A2M_FONTSIZE     = B_IniReadNum ("A2MHTML", "FONTSIZE", 10);
    A2M_FONTFAMILY   = B_IniReadChar("A2MHTML", "FONTFAMILY", 'H');
    A2M_FONTINCR     = B_IniReadNum ("A2MHTML", "FONTINCR", 2);
    A2M_TFONTFAMILY  = B_IniReadChar("A2MHTML", "TFONTFAMILY", 'H');
    A2M_TFONTSIZE    = B_IniReadNum ("A2MHTML", "TFONTSIZE", 10);
    A2M_HTML_TCOLOR  = B_IniReadYN  ("A2MHTML", "TCOLOR", 0);
    A2M_HTML_TBORDER = B_IniReadYN  ("A2MHTML", "TBORDER", 0);
    A2M_HTML_TOC     = B_IniReadYN  ("A2MHTML", "TOC", 0);

    SCR_free(A2M_HTML_TITLE);
    B_IniReadText("A2MHTML", "TITLE", buffer, 511, "");
    A2M_HTML_TITLE = SCR_stracpy((unsigned char*) buffer);
    SCR_strip(A2M_HTML_TITLE);

    SCR_free(A2M_HTML_BODY);
    B_IniReadText("A2MHTML", "BODYTAG", buffer, 511, "");
    A2M_HTML_BODY = (char*) SCR_stracpy((unsigned char*) buffer);
    SCR_strip((unsigned char*) A2M_HTML_BODY);   
}


/**
 *  Rewrites the Section "A2MHTML" of the iode.ini file  with the current values of A2M* variables.
 *  
 *  See also http://www.xon.be/scr4/libs1/libs1460.htm.
 */
void B_A2mSaveHtmlParms()
{
    B_IniWriteYN  ("A2MHTML", "PARANUM",       A2M_NUMBERS      );
    B_IniWriteNum ("A2MHTML", "FONTSIZE",      A2M_FONTSIZE     );
    B_IniWriteChar("A2MHTML", "FONTFAMILY",    A2M_FONTFAMILY   );
    B_IniWriteNum ("A2MHTML", "FONTINCR",      A2M_FONTINCR     );
    B_IniWriteChar("A2MHTML", "TFONTFAMILY",   A2M_TFONTFAMILY  );
    B_IniWriteNum ("A2MHTML", "TFONTSIZE",     A2M_TFONTSIZE    );
    B_IniWriteYN  ("A2MHTML", "TCOLOR",        A2M_HTML_TCOLOR  );
    B_IniWriteYN  ("A2MHTML", "TBORDER",       A2M_HTML_TBORDER );
    B_IniWriteYN  ("A2MHTML", "TOC",           A2M_HTML_TOC     );
    B_IniWriteText("A2MHTML", "TITLE", (char*) A2M_HTML_TITLE   );
    B_IniWriteText("A2MHTML", "BODYTAG",       A2M_HTML_BODY    );
}


/**
 *  Reads the Section "A2MMIF" of the iode.ini file and stores the
 *  read values in A2M* variables (see code for the complete list).
 *  
 *  These variables are A2M parameters used during the generation of files 
 *  in MIF (FrameMaker) format.
 *  
 *  See also http://www.xon.be/scr4/libs1/libs1458.htm.
 */
void B_A2mGetMifParms()
{
    //B_A2mGetGnlParms();
    
    A2M_FONTSIZE     = B_IniReadNum ("A2MMIF", "FONTSIZE", 10);
    A2M_FONTFAMILY   = B_IniReadChar("A2MMIF", "FONTFAMILY", 'H');
    A2M_FONTINCR     = B_IniReadNum ("A2MMIF", "FONTINCR", 2);

    A2M_TFONTFAMILY  = B_IniReadChar("A2MMIF", "TFONTFAMILY", 'H');
    A2M_TFONTSIZE    = B_IniReadNum ("A2MMIF", "TFONTSIZE", 10);
                                         
    A2M_FRM_TCOLOR   = B_IniReadYN  ("A2MMIF", "TCOLOR", 0);
    A2M_FRM_TCOL1    = B_IniReadNum ("A2MMIF", "TCOL1", 60);
    A2M_FRM_TCOLN    = B_IniReadNum ("A2MMIF", "TCOLN", 15);
    A2M_FRM_TSPLIT   = B_IniReadYN  ("A2MMIF", "TSPLIT", 0);
    A2M_FRM_TWIDTH   = B_IniReadNum ("A2MMIF", "TWIDTH", 165);
    A2M_FRM_TBORDER  = B_IniReadYN  ("A2MMIF", "TBORDER", 0);
    A2M_FRM_VLINES   = B_IniReadYN  ("A2MMIF", "TVLINES", 0);
    A2M_FRM_HLINES   = B_IniReadYN  ("A2MMIF", "THLINES", 0);
    A2M_FRM_REF      = B_IniReadYN  ("A2MMIF", "IMGREF", 0);
}


/**
 *  Rewrites the Section "A2MMIF" of the iode.ini file  with the current values of A2M* variables.
 *  
 *  See also http://www.xon.be/scr4/libs1/libs1458.htm.
 */
void B_A2mSaveMifParms()
{
    B_IniWriteNum ("A2MMIF", "FONTSIZE",      A2M_FONTSIZE   );
    B_IniWriteChar("A2MMIF", "FONTFAMILY",    A2M_FONTFAMILY );
    B_IniWriteNum ("A2MMIF", "FONTINCR",      A2M_FONTINCR   );
                                                            
    B_IniWriteChar("A2MMIF", "TFONTFAMILY",   A2M_TFONTFAMILY);
    B_IniWriteNum ("A2MMIF", "TFONTSIZE",     A2M_TFONTSIZE  );
                                                            
    B_IniWriteYN  ("A2MMIF", "TCOLOR",        A2M_FRM_TCOLOR );
    B_IniWriteNum ("A2MMIF", "TCOL1",         A2M_FRM_TCOL1  );
    B_IniWriteNum ("A2MMIF", "TCOLN",         A2M_FRM_TCOLN  );
    B_IniWriteYN  ("A2MMIF", "TSPLIT",        A2M_FRM_TSPLIT );
    B_IniWriteNum ("A2MMIF", "TWIDTH",        A2M_FRM_TWIDTH );
    B_IniWriteYN  ("A2MMIF", "TBORDER",       A2M_FRM_TBORDER);
    B_IniWriteYN  ("A2MMIF", "TVLINES",       A2M_FRM_VLINES );
    B_IniWriteYN  ("A2MMIF", "THLINES",       A2M_FRM_HLINES );
    B_IniWriteYN  ("A2MMIF", "IMGREF",        A2M_FRM_REF    );
}


/**
 *  Reads the Section "A2MGDI" (Windows printer) of the iode.ini file and stores the
 *  read values in A2M* variables (see code for the complete list).
 *  
 *  These variables are A2M parameters used to print A2M formated files.
 *  
 *  See also http://www.xon.be/scr4/libs1/libs1465.htm.
 */
void B_A2mGetGdiParms()
{
    int     table_shading;
    char    buffer[512];

    // B_A2mGetGnlParms();
    W_gdiask         = B_IniReadYN  ("A2MGDI", "PROMPT", 0);
    A2M_FONTSIZE     = B_IniReadNum ("A2MGDI", "FONTSIZE", 10);
    A2M_FONTFAMILY   = B_IniReadChar("A2MGDI", "FONTFAMILY", 'H');
    A2M_FONTINCR     = B_IniReadNum ("A2MGDI", "FONTINCR", 2);

    A2M_TFONTFAMILY  = B_IniReadChar("A2MGDI", "TFONTFAMILY", 'H');
    A2M_TFONTSIZE    = B_IniReadNum ("A2MGDI", "TFONTSIZE", 10);
    A2M_NUMBERS      = B_IniReadYN  ("A2MGDI", "PARANUM", 0);;

#ifndef UNIX
    A2M_GDI_LMARG   = B_IniReadNum ("A2MGDI", "LMARG", 10);
    A2M_GDI_RMARG   = B_IniReadNum ("A2MGDI", "RMARG", 10);
    A2M_GDI_TMARG   = B_IniReadNum ("A2MGDI", "TMARG", 10);
    A2M_GDI_BMARG   = B_IniReadNum ("A2MGDI", "BMARG", 10);

    A2M_GDI_COLOR   = !B_IniReadYN ("A2MGDI", "COLOR", 0);
    A2M_GDI_TBORDER = B_IniReadNum("A2MGDI", "TBORDER", 0);
#endif
    A2M_TBREAK      = B_IniReadYN ("A2MGDI", "TABLEBREAK", 0);
    A2M_TPAGE       = B_IniReadYN ("A2MGDI", "TABLEPAGE", 0);
    A2M_GPAGE       = B_IniReadYN ("A2MGDI", "GRAPHPAGE", 0);
    
    table_shading   = B_IniReadYN ("A2MGDI", "TABLESHADING", 0);
    if(table_shading) {
        A2M_TSHADING_BRUSH[0] = 7;
        A2M_TSHADING_BRUSH[1] = 5;
	}
    else {
        A2M_TSHADING_BRUSH[0] = 0;
        A2M_TSHADING_BRUSH[1] = 0;
	}
   
    SCR_free(A2M_PGHEAD);
    B_IniReadText("A2MGDI", "PGHEADER", buffer, 511, "");
    A2M_PGHEAD = SCR_stracpy((unsigned char*) buffer);
    SCR_strip(A2M_PGHEAD);   
    
    SCR_free(A2M_PGFOOT);
    B_IniReadText("A2MGDI", "PGFOOTER", buffer, 511, "");
    A2M_PGFOOT = SCR_stracpy((unsigned char*) buffer);
    SCR_strip(A2M_PGFOOT);   

    //W_gdiask    = p_a2mgdi_PGPROMPT;    /* GB 23/03/98 */
    //W_gdiduplex = p_a2mgdi_DUPLEX;    // JMP 22/8/2016
    //W_gdiorient = p_a2mgdi_ORIENT;    // JMP 22/8/2016
}


/**
 *  Rewrites the Section "A2MGDI" of the iode.ini file  with the current values of A2M* variables.
 *  
 *  See also http://www.xon.be/scr4/libs1/libs1465.htm.
 */
void B_A2mSaveGdiParms()
{
    // B_A2mGetGnlParms();
    B_IniWriteYN  ("A2MGDI", "PROMPT",      W_gdiask);
    B_IniWriteNum ("A2MGDI", "FONTSIZE",    A2M_FONTSIZE   );
    B_IniWriteChar("A2MGDI", "FONTFAMILY",  A2M_FONTFAMILY );
    B_IniWriteNum ("A2MGDI", "FONTINCR",    A2M_FONTINCR   );
                                            
    B_IniWriteChar("A2MGDI", "TFONTFAMILY", A2M_TFONTFAMILY);
    B_IniWriteNum ("A2MGDI", "TFONTSIZE",   A2M_TFONTSIZE  );
    B_IniWriteYN  ("A2MGDI", "PARANUM",     A2M_NUMBERS    );

#ifndef UNIX
    B_IniWriteNum ("A2MGDI", "LMARG",       A2M_GDI_LMARG  );
    B_IniWriteNum ("A2MGDI", "RMARG",       A2M_GDI_RMARG  );
    B_IniWriteNum ("A2MGDI", "TMARG",       A2M_GDI_TMARG  );
    B_IniWriteNum ("A2MGDI", "BMARG",       A2M_GDI_BMARG  );
                                            
    B_IniWriteYN  ("A2MGDI", "COLOR",       !A2M_GDI_COLOR  );
    B_IniWriteNum ("A2MGDI", "TBORDER",      A2M_GDI_TBORDER);
#endif            
    B_IniWriteYN  ("A2MGDI", "TABLEBREAK",   A2M_TBREAK     );
    B_IniWriteYN  ("A2MGDI", "TABLEPAGE",    A2M_TPAGE      );
    B_IniWriteYN  ("A2MGDI", "GRAPHPAGE",    A2M_GPAGE      );
    
    B_IniWriteYN ("A2MGDI", "TABLESHADING", A2M_TSHADING_BRUSH[0]);
   
    B_IniWriteText("A2MGDI", "PGHEADER", (char*) A2M_PGHEAD);
    B_IniWriteText("A2MGDI", "PGFOOTER", (char*) A2M_PGFOOT);
}


// ANNULE JMP 4/5/2022
void B_A2mGetGIFParms() {}
void B_A2mSaveGIFParms() {}
void B_A2mGetCsvParms() {}
void B_A2mSaveCsvParms() {}


/**
 *  Reads all sections of iode.in related to A2M.
 */
void B_A2mGetAllParms()
{
    B_A2mGetGnlParms() ;
    B_A2mGetRtfParms() ;
    B_A2mGetHtmlParms();
    B_A2mGetGIFParms() ;
    B_A2mGetCsvParms() ;
    B_A2mGetMifParms() ;
    B_A2mGetGdiParms() ;
    
}


/**
 *  Rewrites all sections of iode.in related to A2M  with the current values of A2M* variables.
 */
void B_A2mSaveAllParms()
{
    B_A2mSaveGnlParms() ;
    B_A2mSaveRtfParms() ;
    B_A2mSaveHtmlParms();
    B_A2mSaveGIFParms() ;
    B_A2mSaveCsvParms() ;
    B_A2mSaveMifParms() ;
    B_A2mSaveGdiParms() ;
}
