# CMakeList.txt : CMake project for api, include source and define
# project specific logic here.
#

message(STATUS "\n---- C API ----\n")

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/version.h.in ${CMAKE_CURRENT_SOURCE_DIR}/version.h)

add_library(iode_c_api STATIC "")

# Precompiled headers for faster compilation
target_precompile_headers(iode_c_api PRIVATE pch.h)

# Add source to this project's library.
add_subdirectory(utils)
add_subdirectory(ascii)
add_subdirectory(objs)
add_subdirectory(lec)
add_subdirectory(gsample)
add_subdirectory(computed_table)
add_subdirectory(print)
add_subdirectory(write)
add_subdirectory(simulation)
add_subdirectory(estimation)
add_subdirectory(io)
add_subdirectory(report)

target_sources(iode_c_api PRIVATE b_args.cpp)		# MISC
target_sources(iode_c_api PRIVATE k_super.cpp) 		# KSUPER
target_sources(iode_c_api PRIVATE b_a2mini.cpp) 	# A2M

# From Wikipedia (https://en.wikipedia.org/wiki/C_mathematical_functions#libm): 
# Under POSIX systems like Linux and BSD, the mathematical functions 
# (as declared in <math.h>) are bundled separately in the mathematical library libm.
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_link_libraries(iode_c_api PUBLIC m)
endif()
if(NOT SKBUILD)
	target_link_libraries(iode_c_api PUBLIC gtest_main)
endif()
# legacy C libraries (see ../legacy): A2M engine and copy of zlib 1.1.2
target_link_libraries(iode_c_api PUBLIC legacy_a2m legacy_zlib)
target_link_libraries(iode_c_api PUBLIC "iode_scr4")
target_link_libraries(iode_c_api PUBLIC Eigen3::Eigen)
target_include_directories(iode_c_api PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(NOT SKBUILD)
	include(GoogleTest)
endif()

if(TARGET iode_c_api)
	message(STATUS "New target iode_c_api enabled\n")
else()
	message(WARNING "Could not create the target iode_c_api\n")
endif()
