# zlib 1.1.2 (Copyright (C) 1995-1998 Jean-loup Gailly and Mark Adler, see the copyright notice in
# s_gzlib.h), copied from scr4/gzip: only the files needed by the functions compress2() and
# uncompress(). They are compiled as the static library legacy_zlib, linked to the target iode_c_api,
# and used by compress_buffer() and uncompress_buffer() (api/utils/utils.h) to write and read the
# compressed IODE binary files.
#
# The file names are the scr4 ones (s_gzlib.h = zlib.h, s_gzconf.h = zconf.h, s_gzcmpr.c = compress.c,
# s_gzucmp.c = uncompr.c, s_gzdefl.c = deflate.c, s_gzinfl.c = inflate.c...). The only change is
# that s_gzconf.h no longer includes the scr4 headers.

message(STATUS "\n---- LEGACY ZLIB ----\n")

add_library(legacy_zlib STATIC)

target_sources(legacy_zlib PRIVATE
    s_gzadlr.c
    s_gzcmpr.c
    s_gzucmp.c
    s_gzdefl.c
    s_gztree.c
    s_gzutil.c
    s_gzinfl.c
    s_gzinbl.c
    s_gzintr.c
    s_gzincd.c
    s_gzinut.c
    s_gzinfa.c
)

# Same compile options as the other legacy C sources (see scr4/CMakeLists.txt and ../a2m)
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(legacy_zlib PRIVATE "-Wno-implicit-int" "-Wno-implicit-function-declaration")
elseif (MSVC)
    target_compile_options(legacy_zlib PRIVATE /W4 /we4013 /we4020 /we4024 /we4047 /we4113 /we4133 /we4431)
endif()

if(TARGET legacy_zlib)
    message(STATUS "New target legacy_zlib enabled\n")
else()
    message(WARNING "Could not create the target legacy_zlib\n")
endif()
