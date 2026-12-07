#pragma once 
#include "api/iode_scr4.h"

#include "api/pch.h"
#include <format>       // std::format() is used by the callers to build the messages passed to kerror(), kmsg()...
#include "api/time/period.h"
#include "api/time/sample.h"


inline bool     MSG_DISABLED = false;

inline bool     KMSGBOX_CONTINUE = false;
inline bool     KPAUSE_CONTINUE = false;

inline int     (*kerror_super)(const int level, const std::string& msg) = nullptr;
inline void    (*kwarning_super)(const std::string& msg) = nullptr;
inline void    (*kpause_super)() = nullptr;
inline void    (*kmsg_super)(const std::string& msg) = nullptr;
inline int     (*kwprintf_super)(const std::string& msg) = nullptr;
inline void    (*kpanic_super)() = nullptr;
inline int     (*kconfirm_super)(const std::string& msg) = nullptr;
inline void    (*kinformation_super)(const std::string& msg) = nullptr;
inline void    (*krecordkey_super)(const int key) = nullptr;
inline void    (*krecordtext_super)(const std::string& text) = nullptr;
inline void    (*ksettitle_super)() = nullptr;
inline int     (*ktermvkey_super)(const int vkey) = nullptr;
inline int     (*khitkey_super)() = nullptr;
inline int     (*kgetkey_super)() = nullptr;
inline void    (*kbeep_super)() = nullptr;
inline std::shared_ptr<Sample> (*kasksmpl_super)() = nullptr;
inline int     (*kexecsystem_super)(const std::string& arg) = nullptr;
inline int     (*kshellexec_super)(const std::string& arg) = nullptr;
inline int     (*ODE_end_super)(const int st) = nullptr;

/* k_super.c */
void    skip_message(const bool value);
void    skip_pause(const bool value);
void    skip_msg_box(const bool value);

int     kerror(const int level, const std::string& msg);
void    kwarning(const std::string& msg);
void    kpause();
void    kinformation(const std::string& msg);
void    kmsg(const std::string& msg);
int     kwprintf(const std::string& msg);
// [[noreturn]]: kpanic() always ends with std::exit(2). It lets SCR_panic() (int, called by scr4)
// end with kpanic() without a "return" statement and without compiler warning.
[[noreturn]] void kpanic();
int     kconfirm(const std::string& msg);
void    krecordkey(const int key);
void    krecordtext(const std::string& text);
void    ksettitle();
int     ktermvkey(const int vkey);
int     khitkey();
int     kgetkey();
void    kbeep();
std::shared_ptr<Sample> kasksmpl();
int     kexecsystem(const std::string& arg);
int     kshellexec(const std::string& arg);
int     ODE_end(const int st);
