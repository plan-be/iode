# The A2M script language was created and developed by Jean-Marc Paul.
#
# Legacy sources of the A2M document format (printing, RTF, HTML, MIF, CSV, Markdown...),
# formerly C sources in scr4/a2m, now compiled as C++. They are compiled as the static library
# legacy_a2m, linked to the target iode_c_api. legacy_a2m uses the scr4 library (target iode_scr4).

message(STATUS "\n---- LEGACY A2M ----\n")

add_library(legacy_a2m STATIC)

target_sources(legacy_a2m PRIVATE
    s_a2mrd.cpp
    s_a2mout.cpp
    s_a2mseg.cpp
    s_a2mhtm.cpp
    s_a2mfrm.cpp
    s_a2mfrg.cpp
    s_a2mmd.cpp
    s_wemfcr.cpp
    s_wemf.cpp
    s_a2memf.cpp
    s_a2mmem.cpp
    s_a2mtc2.cpp
    s_a2mtch.cpp
    s_wprtdf.cpp
    s_a2mswf.cpp
    s_a2mcsv.cpp
    s_a2mrtf.cpp
    s_a2mgr1.cpp
    s_a2mgdi.cpp
    s_a2merr.cpp
    s_a2mgrf.cpp
    s_a2mmsg.cpp
)

target_link_libraries(legacy_a2m PUBLIC iode_scr4)

if(TARGET legacy_a2m)
    message(STATUS "New target legacy_a2m enabled\n")
else()
    message(WARNING "Could not create the target legacy_a2m\n")
endif()
