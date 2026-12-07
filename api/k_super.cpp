/** 
 * @header4iode
 *
 * Some IODE functions may differ according to the context. For example, in the context of a console app, error messages will be 
 * printed in the console. In the DOS-Win32 context, error messages are displayed in the status bar, in the Qt context in a different way...
 * 
 * For each of these functions, a standard implementation is provided in iode_c_api.lib, generally using the stdio functions like printf.
 * At the same time, an optional "super function" pointer may point to a alternative function. If that pointer is not null, 
 * the alternative function will replace (superseed) the original implementation. In that way, each context  has possibly its own implementation
 * without interfering with the others.
 * 
 * 
 * List of functions that can be superseeded
 * -----------------------------------------
 *     int kerror(const int level, const std::string& msg)      Displays an error message and optionally exits the program.
 *     void kpause()                                            Displays "Press ENTER to continue" and then waits for the user to press ENTER.
 *     void kwarning(const std::string& msg)                    Displays a message and optionally asks the user to press ENTER before continuing.
 *     void kmsg(const std::string& msg)                        Displays a message.
 *     int kconfirm(const std::string& msg)                     Displays a message and optionally asks confirmation before continuing.
 *     void kinformation(const std::string& msg)                Displays a message and waits for the user to press ENTER.
 *     void krecordkey(const int key)                           Records a key in the keyboard buffer. 
 *     void krecordtext(const std::string& text)                Records a text in the keyboard buffer in reverse order (LIFO).
 *     int kwprintf(const std::string& msg)                     Displays a message (called by Wprintf() of scr4).
 *     void kpanic()                                            Exits the program (normally on a "memory full" event).
 *     void ksettitle()                                         Set the window title (GUI only).
 *     int ktermvkey(const int vkey)                            Defines the interval to wait between two checks on the keyboard buffer length (GUI only).
 *     int khitkey()                                            Checks whether the keyboard buffer is not empty (GUI only).
 *     int kgetkey()                                            Reads the next character in the keyboard buffer (GUI only).
 *     void kbeep()                                             Plays a sound (GUI only).
 *     std::shared_ptr<Sample> kasksmpl()                       Asks the user to give a Sample (GUI only).
 *     int kexecsystem(const std::string& arg)                  Calls the function std::system().
 *     int kshellexec(const std::string& arg)                   Calls the Win32 function ShellExecuteExW() (std::system() on Linux).
 *
 *     int ODE_end(const int st)                                Ends an IODE session.
 * 
 * List of function pointers that can replace the standard implementation  
 * ----------------------------------------------------------------------
 *      int  (*kerror_super)(const int level, const std::string& msg);
 *      void (*kwarning_super)(const std::string& msg);
 *      void (*kmsg_super)(const std::string& msg);
 *      int  (*kwprintf_super)(const std::string& msg);
 *      void (*kpanic_super)();
 *      int  (*kconfirm_super)(const std::string& msg);
 *      void (*kinformation_super)(const std::string& msg);
 *      int   KMSGBOX_CONTINUE = 0;
 *      int   KPAUSE_CONTINUE = 0;
 *      void (*krecordkey_super)(const int key);
 *      void (*krecordtext_super)(const std::string& text);
 *      void (*ksettitle_super)();
 *      int  (*ktermvkey_super)(const int vkey);
 *      int  (*khitkey_super)();
 *      int  (*kgetkey_super)();
 *      void (*kbeep_super)();
 *      std::shared_ptr<Sample> (*kasksmpl_super)();
 *      int (*kexecsystem_super)(const std::string& arg);
 *      int (*kshellexec_super)(const std::string& arg);    
 *      int (*ODE_end_super)(const int st);    
 *  
 */ 
#include <stdarg.h>
#include <limits>
#include "api/k_super.h"
#include "api/objs/objs.h"
#include "api/objs/lists.h"
#include "api/objs/variables.h"
#include "api/report/undoc/undoc.h"


/**
 *  Suppress or restore default kmsg() behaviour.
 */
void skip_message(const bool value)
{
    MSG_DISABLED = value;
    A2mMessage_toggle(value ? 0 : 1);
}

void skip_pause(const bool value)
{
    KPAUSE_CONTINUE = value;
}

void skip_msg_box(const bool value)
{
    KMSGBOX_CONTINUE = value;
}


/**
 *  Displays an error message and optionally exits the program.
 *  By default, the message is sent to the stderr.
 *  
 *  If the function pointer kerror_super is not null, it is called instead.
 *  
 *  To build a message from a format and a list of arguments, use std::format():
 *      kerror(0, std::format("Cannot open '{}'", filename));
 *
 *  @param [in] level int           if not null, the default function exits with a return code = level
 *  @param [in] msg   std::string   message to display
 *  @return           int           -1 or the return code of kerror_super
 */
int kerror(const int level, const std::string& msg)
{
    if(kerror_super)
        return kerror_super(level, msg);

    std::cout << msg << std::endl;
    if(level > 0)
        std::exit(level);
    return -1;
}


/**
 *  Displays the message "Press ENTER to continue" and then waits for the user to press ENTER.
 *  Sub of kinformation() and kwarning().
 *  
 *  The default behaviour is :
 *      - if the global int KPAUSE_CONTINUE is not null, does not wait the user to press ENTER after having printed the message.
 *      - if KPAUSE_CONTINUE is null, waits for a user input.
 */
void kpause()
{
    if(KPAUSE_CONTINUE)
        return;

    if(kpause_super)
    {
        kpause_super();
        return;
    }

    std::cout << "Press ENTER to continue" << std::endl;
    // Waits for the user to press ENTER:
    // - std::cin.ignore(count, delim) reads and discards characters from stdin until
    //   either count characters have been discarded, or the character delim has been
    //   read (delim is discarded too), or the end of the input (EOF) is reached.
    // - std::numeric_limits<std::streamsize>::max() is the largest value of the type
    //   std::streamsize (the type used for character counts by the C++ streams).
    //   Passed as count, it is a special value meaning "no limit on the number of
    //   characters" (the count is not checked at all).
    // - the whole command therefore blocks until the user presses ENTER, then discards
    //   everything typed on the line, including the '\n'. It does not block forever
    //   if stdin is at EOF (e.g. redirected from an empty file or closed): it returns
    //   immediately in that case.
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}


/**
 *  Displays a message and optionally asks the user to press ENTER before continuing.
 *  
 *  The default behaviour is :
 *     - if the global int KPAUSE_CONTINUE is not null, does not wait the user to press ENTER after having printed the message.
 *  
 *  If the function pointer kwarning_super is not null, it is called instead.
 *
 *  To build a message from a format and a list of arguments, use std::format():
 *      kwarning(std::format("Variable {} not found", name));
 *
 *  @param [in] msg   std::string   message to display
 */
void kwarning(const std::string& msg)
{
    if(kwarning_super)
    {
        kwarning_super(msg);
        return;
    }

    std::cout << msg << std::endl;
    kpause();
}


/**
 *  Displays a message.
 *  
 *  The default behaviour is to print the message on stdout.
 *  
 *  If the function pointer kmsg_super is not null, it is called instead.
 *  Nothing is displayed if MSG_DISABLED is true (see skip_message()).
 *
 *  To build a message from a format and a list of arguments, use std::format():
 *      kmsg(std::format("Reading object {}", nb_objs));
 *
 *  @param [in] msg   std::string   message to display
 */
void kmsg(const std::string& msg)
{
    if(MSG_DISABLED)
        return;

    if(kmsg_super)
        kmsg_super(msg);
    else
        std::cout << msg << std::endl;
}


/**
 *  Function replacing ksmg() to suppress messages.
 *  
 *  @param [in] msg std::string   message text (ignored)
 */
void kmsg_null(const std::string& msg)
{
}


/**
 *  Displays a message and optionally asks confirmation before continuing.
 *  
 *  The default behaviour is to print the message and to read the answer on stdin.
 *
 *  If the function pointer kconfirm_super is not null, it is called instead.
 *
 *  To build a message from a format and a list of arguments, use std::format():
 *      kconfirm(std::format("Overwrite {} ?", filename));
 *
 *  @param [in] msg   std::string   message (question) to display
 *  @return           int           0 if the answer starts with one of the characters "OoYyJj1"
 *                                  (spaces ignored), 1 otherwise
 */
int kconfirm(const std::string& msg)
{
    if(kconfirm_super)
        return kconfirm_super(msg);

    std::cout << msg << std::endl;

    std::string answer;
    std::getline(std::cin, answer);
    std::erase_if(answer, [](unsigned char c) { return std::isspace(c); });
    if(answer.empty())
        return 1;
    return std::string_view("OoYyJj1").find(answer[0]) == std::string_view::npos;
}


/**
 *  Similar to kpause but print a message before waiting for the user to press ENTER. 
 *  
 *  If the function pointer kinformation_super is not null, it is called instead.
 *  Nothing is displayed if MSG_DISABLED is true (see skip_message()).
 *
 *  To build a message from a format and a list of arguments, use std::format():
 *      kinformation(std::format("{} objects loaded", nb_objs));
 *
 *  @param [in] msg   std::string   text of the message
 */
void kinformation(const std::string& msg)
{
    if(MSG_DISABLED)
        return;

    if(kinformation_super)
    {
        kinformation_super(msg);
        return;
    }

    std::cout << msg << std::endl;
    // Waits for the user to press ENTER (see the explanation in kpause())
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}


/**
 *  Records a key in the keyboard buffer. 
 *  
 *  The default behaviour is: do nothing.
 *  
 *  If the function pointer krecordkey_super is not null, it is called instead.
 *  
 *  @param [in] key     int     key to record
 *  
 */
void krecordkey(const int key)
{
    if(krecordkey_super)
        krecordkey_super(key);
}


/**
 *  Records a text in the keyboard buffer in reverse order (LIFO).
 *  
 *  Calls krecordkey() for each character in text, starting from the last one.
 *
 *  @param [in] text    std::string     text to record
 */
void krecordtext(const std::string& text)
{
    // cast to unsigned char: the keys are passed as values between 0 and 255
    for(auto it = text.rbegin(); it != text.rend(); ++it)
        krecordkey((unsigned char) *it);
}


/**
 *  Displays a message.
 *  
 *  The default behaviour is to print the message on stdout.
 *  
 *  If the function pointer kwprintf_super is not null, it is called instead.
 *
 *  To build a message from a format and a list of arguments, use std::format():
 *      kwprintf(std::format("Read record(s) : {}", nb_records));
 *
 *  @param [in] msg     std::string     message to display
 *  @return             int             0 (for compatibility)
 */
int kwprintf(const std::string& msg)
{
    if(kwprintf_super)
        kwprintf_super(msg);
    else
        std::cout << msg << std::endl;

    return 0;
}


/**
 *  C function called by the scr4 C sources (s_odbc.c, s_swab.c...): formats the message
 *  printf-like and passes it to kwprintf().
 *
 *  @param [in] fmt     char*   format of the following parameters (ex.: "%s %d...")
 *  @param [in] ...             optional list of additional parameters
 *  @return             int     0 (for compatibility)
 *
 *  @note Wprintf() is declared in scr4.h (extern "C") and must keep its C varargs signature
 *  because it is called from C code.
 *  It is used by some functions present in iode_scr4.lib but is not defined in iode_scr4.lib.
 *  Therefore, the definition below is required to link the programs using iode_scr4.lib.
 */
int Wprintf(char* fmt, ...)
{
    va_list myargs;
    va_list myargs_copy;

    va_start(myargs, fmt);
    va_copy(myargs_copy, myargs);
    // first call: computes the length of the formatted message
    int length = vsnprintf(nullptr, 0, fmt, myargs_copy);
    va_end(myargs_copy);

    std::string msg;
    if(length > 0)
    {
        msg.resize(length);
        // the buffer of a std::string always has room for a terminating null character
        vsnprintf(msg.data(), length + 1, fmt, myargs);
    }
    va_end(myargs);

    return kwprintf(msg);
}


/**
 *  Exits the program (normally on a "memory full" event).
 *  
 *  The default behaviour is to print a standard message and to exit with a return code of 2.
 *  
 *  If the function pointer kpanic_super is not null, it is called instead of printing
 *  the message. In both cases, the program exits.
 */
void kpanic()
{
    if(kpanic_super)
        kpanic_super();
    else
        std::cerr << "**** Memory full. Program stopped.****" << std::endl;
    std::exit(2);
}


/**
 *  C function called by the scr4 C sources (SCR_malloc() in s_allc.c): calls kpanic().
 *
 *  @return     int     never returns (declared int for compatibility)
 *
 *  @note SCR_panic() is declared in scr4/strs/s_prost.h (extern "C") and must keep its
 *  name and signature because it is called from C code.
 */
int SCR_panic()
{
    kpanic();
}


/**
 *  Set the window title (GUI only).
 *  
 *  The default behaviour is to do nothing.
 *  
 *  If the function pointer ksettitle_super is not null, it is called instead.
 */
void ksettitle()
{
    if(ksettitle_super)
        ksettitle_super();
}


/**
 *  Defines the interval to wait between two checks on the keyboard buffer length (GUI only).
 *  
 *  The default behaviour is to do nothing.
 *  
 *  If the function pointer ktermvkey_super is not null, it is called instead.
 */
int ktermvkey(const int vkey)
{
    if(ktermvkey_super)
        return ktermvkey_super(vkey);
    return 0;
}


/**
 *  Checks whether the keyboard buffer is not empty (GUI only).
 *  
 *  The default behaviour is to do nothing.
 *  
 *  If the function pointer khitkey_super is not null, it is called instead.
 */
int khitkey()
{
    if(khitkey_super)
        return khitkey_super();
    return 0;
}


/**
 *  Reads the next character in the keyboard buffer (GUI only).
 *  
 *  The default behaviour is to do nothing.
 *  
 *  If the function pointer kgetkey_super is not null, it is called instead.
 */
int kgetkey()
{
    if(kgetkey_super)
        return kgetkey_super();
    return 0;
}


/**
 *  Plays a sound (GUI only).
 *  
 *  The default behaviour is to do nothing.
 *  
 *  If the function pointer kbeep_super is not null, it is called.
 */
void kbeep()
{
    if(kbeep_super)
        kbeep_super();
}

/**
 *  Asks the user to give a Sample (GUI only).
 *  
 *  The default behaviour is to return the sample of global_ws_var or nullptr if global_ws_var is null.
 *  
 *  If the function pointer kasksmpl_super is not null, it is called instead.
 */
std::shared_ptr<Sample> kasksmpl()
{
    if(kasksmpl_super)
        return kasksmpl_super();
    
    if(global_ws_var)
        return global_ws_var->get_sample();
    return nullptr;
}


/**
 *  Calls the function std::system().
 *  Can be superseeded by assigning kexecsystem_super.
 *    
 *  @param [in] arg     std::string     command to execute
 *  @return             int             return code of std::system() or of the replacement function        
 */
int kexecsystem(const std::string& arg)
{
    kmsg("Executing " + arg);

    // Alternate implementation
    if(kexecsystem_super)
        return kexecsystem_super(arg);

    // Default implementation
    return std::system(arg.c_str());
}


/**
 *  Calls the Win32 function ShellExecuteExW() (std::system() on other platforms).
 *  If kshellexec_super is not null, it replaces the default behaviour.
 *  
 *  @param [in] arg     std::string     command (or document) to execute
 *  @return             int             0 (Windows), the return code of std::system() (other platforms)
 *                                      or the return code of the "super" replacement function
 */
int kshellexec(const std::string& arg)
{
    if(kshellexec_super)
        return kshellexec_super(arg);

    // Default implementation
#ifdef _MSC_VER
    // converts arg to a wide string (same conversion as before: mbstowcs()), 
    // whatever its length (the previous version was limited to 1024 characters)
    std::wstring warg;
    size_t wlength = mbstowcs(nullptr, arg.c_str(), 0);
    if(wlength != (size_t) -1)
    {
        warg.resize(wlength);
        mbstowcs(warg.data(), arg.c_str(), wlength + 1);
    }

    SHELLEXECUTEINFOW sei{};        // all members set to 0
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_FLAG_DDEWAIT;
    sei.hwnd = 0;
    sei.nShow = SW_SHOW;
    sei.lpFile = warg.c_str();

    ShellExecuteExW(&sei);
    return 0;
#else
    return std::system(arg.c_str());
#endif
}


/**
 *  Ends an IODE session. Cleans up the allocated variables.
 *  If ODE_end_super is not null, it replaces the default behaviour.
 *  
 *  @param [in]  st     int     status passed to ODE_end_super (not used by the default implementation)
 *  @return             int     return code of IodeEnd() or of the replacement function
 */
int ODE_end(const int st)
{
    if(ODE_end_super)
        return ODE_end_super(st);

    // Default implementation
    return IodeEnd();
}
