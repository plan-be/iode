# zlib 1.1.2 (Copyright (C) 1995-1998 Jean-loup Gailly and Mark Adler, see the copyright notice in 
# s_gzlib.h), copied from scr4/gzip: only the files needed by the functions compress2() and 
# uncompress(). They are compiled as part of the target iode_c_api and used by compress_buffer() 
# and uncompress_buffer() (api/utils/utils.h) to write and read the compressed IODE binary files.
#
# The file names are the scr4 ones (s_gzlib.h = zlib.h, s_gzconf.h = zconf.h, s_gzcmpr.c = compress.c, 
# s_gzucmp.c = uncompr.c, s_gzdefl.c = deflate.c, s_gzinfl.c = inflate.c...). The only change is 
# that s_gzconf.h no longer includes the scr4 headers.
set(IODE_ZLIB_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzadlr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzcmpr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzucmp.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzdefl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gztree.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzutil.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzinfl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzinbl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzintr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzincd.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzinut.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_gzinfa.c"
)

target_sources(iode_c_api PRIVATE ${IODE_ZLIB_SOURCES})

# These C files must not use the C++ precompiled header (api/pch.h) of iode_c_api
set_source_files_properties(${IODE_ZLIB_SOURCES} TARGET_DIRECTORY iode_c_api
                            PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

# Same compile options as the other legacy C sources (see scr4/CMakeLists.txt and ../a2m)
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    set(IODE_ZLIB_COMPILE_OPTIONS "-Wno-implicit-int;-Wno-implicit-function-declaration")
elseif (MSVC)
    set(IODE_ZLIB_COMPILE_OPTIONS "/W4;/we4013;/we4020;/we4024;/we4047;/we4113;/we4133;/we4431")
endif()
if (IODE_ZLIB_COMPILE_OPTIONS)
    set_source_files_properties(${IODE_ZLIB_SOURCES} TARGET_DIRECTORY iode_c_api
                                PROPERTIES COMPILE_OPTIONS "${IODE_ZLIB_COMPILE_OPTIONS}")
endif()
