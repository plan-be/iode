/* The A2M script language was created and developed by Jean-Marc Paul. */
#ifdef _WIN32
#include "s_a2m.h"

/**
 *  @brief Returns the name of the default Windows printer, or an empty string on error (no default printer).
 */
std::string A2mGetDefaultPrinter()
{
    DWORD   lg = 0;

    GetDefaultPrinterA(nullptr, &lg);       // sets lg to the length of the name, with the final 0
    if(lg == 0) return "";

    std::string name(lg, '\0');
    if(!GetDefaultPrinterA(name.data(), &lg)) return "";
    name.resize(strlen(name.c_str()));
    return name;
}

/**
 *  @brief Sets the default Windows printer.
 *
 *  @param [in] name    name of the printer
 *  @return             0 on success, -1 on error
 */
int A2mSetDefaultPrinter(const std::string& name)
{
    return SetDefaultPrinterA(name.c_str()) ? 0 : -1;
}

#endif
