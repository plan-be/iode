/**
 *  @header4iode
 * 
 *  IODE report Debug function
 *  --------------------------
 *  Function to send a message and the memory status to the file ./memdbg.txt.
 *  
 *  TODO: add logging function RP_log(char *txt,...).
 *  
 *  List of functions 
 *  -----------------
 *      void RP_debug(const std::string& txt) : appends a message to the report debug file memdbg.txt.
 */

#include "api/utils/memory.h"
#include "api/report/engine/engine.h"

/**
 *  Sub-function of RP_debug() to create a summary message of the memory usage (see get_memory_status()).
 *
 *  Example: RP_mem("+++") => "+++ALLOC=25.3 MB, FREE=8123.4 MB, USED=40.2 MB"
 *
 *  @param [in] const std::string&  txt     prefix of the message
 *  @return     std::string                 txt followed by the memory usage summary
 *
 */
static std::string RP_mem(const std::string& txt)
{
    return txt + memory_status_to_string(get_memory_status());
}

/**
 *  Appends a message, followed by the memory usage summary, to the report debug file memdbg.txt.
 *
 *  @param [in] const std::string&  txt     message to print in memdbg.txt
 */
void RP_debug(const std::string& txt)
{
    std::ofstream fd("memdbg.txt", std::ios::app);
    if(!fd)
        return;
    fd << txt << "\n" << RP_mem("+++") << "\n";
}
