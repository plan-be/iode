# The A2M script language was created and developed by Jean-Marc Paul.
#
# Legacy C sources of the A2M document format (printing, RTF, HTML, MIF, CSV, Markdown...),
# formerly in scr4/a2m. They are compiled as the static library legacy_a2m, linked to the
# target iode_c_api. legacy_a2m uses the scr4 library (target iode_scr4).

message(STATUS "\n---- LEGACY A2M ----\n")

add_library(legacy_a2m STATIC)

target_sources(legacy_a2m PRIVATE
    s_a2mrd.c
    s_a2mseg.c
    s_a2mhtm.c
    s_a2mfrm.c
    s_a2mfrg.c
    s_a2mmd.c
    s_wemfcr.c
    s_wemf.c
    s_a2memf.c
    s_a2mmem.c
    s_a2mtc2.c
    s_a2mtch.c
    s_wprtdf.c
    s_a2mswf.c
    s_a2mcsv.c
    s_a2mrtf.c
    s_a2mgr1.c
    s_a2mgdi.c
    s_a2merr.c
    s_a2mgrf.c
    s_a2mmsg.c
)

target_link_libraries(legacy_a2m PUBLIC iode_scr4)

# Same compile options as the other legacy C sources of scr4 (see scr4/CMakeLists.txt)
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(legacy_a2m PRIVATE "-Wno-implicit-int" "-Wno-implicit-function-declaration")
elseif (MSVC)
    target_compile_options(legacy_a2m PRIVATE /W4 /we4013 /we4020 /we4024 /we4047 /we4113 /we4133 /we4431)
endif()

if(TARGET legacy_a2m)
    message(STATUS "New target legacy_a2m enabled\n")
else()
    message(WARNING "Could not create the target legacy_a2m\n")
endif()
