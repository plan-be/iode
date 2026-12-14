# The A2M script language was created and developed by Jean-Marc Paul.
#
# Legacy C sources of the A2M document format (printing, RTF, HTML, MIF, CSV, Markdown...),
# formerly in scr4/a2m. They are compiled as part of the target iode_c_api.
set(IODE_A2M_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mrd.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mseg.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mhtm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mfrm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mfrg.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mmd.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_wemfcr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_wemf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2memf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mmem.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mtc2.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mtch.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_wprtdf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mswf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mcsv.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mrtf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mgr1.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mgdi.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2merr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mgrf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/s_a2mmsg.c"
)

target_sources(iode_c_api PRIVATE ${IODE_A2M_SOURCES})

# These C files must not use the C++ precompiled header (api/pch.h) of iode_c_api
set_source_files_properties(${IODE_A2M_SOURCES} TARGET_DIRECTORY iode_c_api
                            PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

# Same compile options as the other legacy C sources of scr4 (see scr4/CMakeLists.txt)
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    set(IODE_A2M_COMPILE_OPTIONS "-Wno-implicit-int;-Wno-implicit-function-declaration")
elseif (MSVC)
    set(IODE_A2M_COMPILE_OPTIONS "/W4;/we4013;/we4020;/we4024;/we4047;/we4113;/we4133;/we4431")
endif()
if (IODE_A2M_COMPILE_OPTIONS)
    set_source_files_properties(${IODE_A2M_SOURCES} TARGET_DIRECTORY iode_c_api
                                PROPERTIES COMPILE_OPTIONS "${IODE_A2M_COMPILE_OPTIONS}")
endif()
