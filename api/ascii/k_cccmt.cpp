/**
 * @header4iode
 * 
 * Functions to load and save ascii definitions of IODE CMT objects.
 *
 *    bool load_asc(const std::string& filename)
 *    bool save_asc(const std::string& filename)
 */
#include "api/b_errors.h"
#include "api/k_super.h"
#include "api/objs/objs.h"
#include "api/objs/comments.h"
#include "api/ascii/ascii.h"


/**
 *  Reads on an open YY stream (file or string) the ascii definition of an IODE CMT and adds the new CMT to kdb. 
 *  Subfn of load_asc().
 *  
 *  Reads the next token on tok. 
 *      If a string (bw "") is found, its content becomes the new content of the CMT name.
 *      If not, "" is stored in CMT name 
 *  
 *  @param [in, out ]   kdb     KDBComments&    KDB of CMTs
 *  @param [in, out]    tok     Tokenizer&    stream (file or string) to be read on
 *  @param [in]         name    std::string     CMT name
 *  @return                     int             0 if the CMT is read and saved, -1 if the CMT can't be created.
 *
 */
static int read_cmt(KDBComments& kdb, Tokenizer& tok, const std::string& name)
{
    /* READ A STRING */
    std::string cmt;
    if(tok.lex() == TOKEN_STRING)
        cmt = wrap_text(tok.string_value(), 60);
    else
        tok.unread();

    /* CONTINUE READING UNTIL END OF VALUES */
    while(1)
    {
        int keyw = tok.lex();
        if(keyw == TOKEN_WORD || keyw == TOKEN_EOF) break;
    }
    tok.unread();

    std::string key = kdb.to_key(name);
    try
    {
        std::shared_ptr<Comment> cmt_ptr = std::make_shared<Comment>(cmt);
        kdb.add_obj_ptr(key, cmt_ptr);
    }
    catch(const std::exception&)
    {
        kerror(0, std::format("{} : unable to create {}", tok.error(), key));
        return -1;
    }

    return 0;
}

/**
 *  Loads CMTs from an ASCII file into a new KDB.
 *  
 *  Syntax of CMT ascii definitions 
 *  -------------------------------
 *      CMTNAME "comment content"
 *  
 *  Example
 *  -------
 *      CMTNAME1 "text of name 1"
 *      CMTNAME2 "text of name 2
 *                ...
 *                end of text of name 2"
 *  
 *  Error messages are sent to the function kerror().
 *  For each read CMT, kmsg() is called to send a message to the user. 
 *  
 *  The implementations of kerror() and kmsg() depend on the context.
 *  
 *  @param [in] filename     char*   name of the ascii file to be read or 
 *                                   string containing the definition of the comment
 *  @param [in]   db_global  int     1 for DB_GLOBAL, 0 for DB_STANDALONE
 */
bool KDBComments::load_asc(const std::string& filename)
{
    int cmpt = 0;

    std::string trim_filename = trim(filename);
    std::unique_ptr<Tokenizer> tok = open_ascii(trim_filename);
    if(!tok)
    {
        std::string error_msg = "Cannot open file '" + trim_filename + "'";
        kwarning(error_msg.c_str());
        return false;
    }

    clear();  /* clear current KDB */

    /* READ FILE */
    while(1)
    {
        switch(tok->lex())
        {
            case TOKEN_EOF :
                if(cmpt)
                {
                    std::string asc_filename = set_file_extension(trim_filename, ASCII_COMMENTS);
                    this->set_fullpath(asc_filename);
                }
                return true;

            case TOKEN_WORD :
            {
                std::string name = tok->object_name();
                kmsg(std::format("Reading object {} : {}", cmpt+1, name));
                if(read_cmt(*this, *tok, name) == 0)
                    cmpt++;
                break;
            }

            default :
                kwarning(std::format("Incorrect entry : {}", tok->error()));
                break;
        }
    }
}

/**
 *  Saves a KDB of CMTs into an ascii file (.ac) or to the stdout.
 *  
 *  @see KC_load_asc() for the syntax. 
 *  
 *  @param [in] kdb         KDB*    KDB of CMTs
 *  @param [in] filename    char*   name of the output file or "-" to write the result on the stdout.
 *  @return                 int     0 on success, -1 if the file cannot be written.
 *  
 */
bool KDBComments::save_asc(const std::string& filename)
{
    FILE* fd;
    std::string error_msg;

    if(filename[0] == '-') 
        fd = stdout;
    else 
    {
        std::string trim_filename = trim(filename);
        std::string error_msg = "Cannot create '" + trim_filename + "'"; 
        char* c_filename = (char*) trim_filename.c_str();
        fd = fopen(c_filename, "w+");
        if(fd == 0)
        {
            kwarning(error_msg.c_str());
            return false;
        }
    }

    Comment cmt;
    bool success = true;
    for(const std::string& name : obj_names) 
    {
        try
        {
            std::shared_ptr<Comment> cmt_ptr = k_objs.at(name);
            fprintf(fd, "%s ", (char*) name.c_str());
            cmt = Comment(*cmt_ptr);
            std::erase(cmt, '\n');
            SCR_fprintf_esc(fd, (char*) cmt.c_str(), 1);
            fprintf(fd, "\n");
        }
        catch(const std::exception& e) 
        {
            error_msg += std::string(e.what());
            kwarning(error_msg.c_str());
            success = false;
        }
    }

    if(filename[0] != '-') 
        fclose(fd);

    return success;
}
