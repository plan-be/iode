/**
 * @header4iode
 *
 * Memory used by the IODE process and memory available on the machine, read from the OS.
 * Used by the report function @memory() and by RP_debug().
 *
 *   - MemoryStatus get_memory_status()
 *   - std::string memory_status_to_string(const MemoryStatus& status)
 */
#include "api/pch.h"
#include "api/utils/memory.h"

#ifdef _WIN32
    #include <psapi.h>
#else
    #include <fstream>
    #include <sstream>
#endif


#ifndef _WIN32
/**
 *  Reads the value (in kB) of the line "<key>: <value> kB" of a /proc file.
 *
 *  @return unsigned long long  value in bytes, 0 if the file or the key cannot be read
 */
static unsigned long long read_proc_kb(const char* filename, const std::string& key)
{
    std::ifstream file(filename);
    std::string line;
    while(std::getline(file, line))
    {
        if(line.compare(0, key.size() + 1, key + ":") != 0)
            continue;
        std::istringstream values(line.substr(key.size() + 1));
        unsigned long long kb = 0;
        values >> kb;
        return kb * 1024ULL;
    }
    return 0;
}
#endif


/**
 *  Returns the memory allocated and used by the current process and the physical memory
 *  available on the machine.
 *
 *  @return MemoryStatus  values in bytes (0 if a value cannot be read)
 */
MemoryStatus get_memory_status()
{
    MemoryStatus status;

#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX counters = {};
    counters.cb = sizeof(counters);
    if(GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*) &counters, sizeof(counters)))
    {
        status.allocated = counters.PrivateUsage;
        status.used = counters.WorkingSetSize;
    }

    MEMORYSTATUSEX mem = {};
    mem.dwLength = sizeof(mem);
    if(GlobalMemoryStatusEx(&mem))
        status.available = mem.ullAvailPhys;
#else
    status.allocated = read_proc_kb("/proc/self/status", "VmData");
    status.used = read_proc_kb("/proc/self/status", "VmRSS");
    status.available = read_proc_kb("/proc/meminfo", "MemAvailable");
#endif

    return status;
}


/**
 *  Formats a MemoryStatus as "ALLOC=<a> MB, FREE=<f> MB, USED=<u> MB" (1 decimal).
 *
 *  Example: "ALLOC=25.3 MB, FREE=8123.4 MB, USED=40.2 MB"
 */
std::string memory_status_to_string(const MemoryStatus& status)
{
    const double MB = 1024.0 * 1024.0;
    char buf[256];
    snprintf(buf, sizeof(buf), "ALLOC=%.1lf MB, FREE=%.1lf MB, USED=%.1lf MB",
             (double) status.allocated / MB, (double) status.available / MB, (double) status.used / MB);
    return std::string(buf);
}
