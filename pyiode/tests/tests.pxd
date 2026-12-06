from libcpp.string cimport string

cdef extern from "api/all.h":
    cdef int     kerror(const int level, const string& msg) except +
    cdef void    kwarning(const string& msg) noexcept
    cdef void    kpause() noexcept
    cdef void    kmsg(const string& msg) noexcept
    cdef void    kpanic() except *
    cdef int     kconfirm(const string& msg) noexcept
    cdef void    kinformation(const string& msg) noexcept
