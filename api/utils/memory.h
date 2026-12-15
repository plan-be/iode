#pragma once
#include "api/pch.h"

/**
 *  Memory used by the current process and memory available on the machine, read from the OS
 *  (replaces the scr4 function SW_status(), which only reported the scr4 swap allocator).
 *  All values are in bytes, 0 if they cannot be read.
 */
struct MemoryStatus
{
    unsigned long long allocated = 0;   // memory allocated (committed) by the process:
                                        // Windows: PrivateUsage, Linux: VmData
    unsigned long long used = 0;        // physical memory used by the process:
                                        // Windows: WorkingSetSize, Linux: VmRSS
    unsigned long long available = 0;   // physical memory available on the machine:
                                        // Windows: ullAvailPhys, Linux: MemAvailable
};

MemoryStatus get_memory_status();
std::string memory_status_to_string(const MemoryStatus& status);
