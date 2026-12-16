if(BUILD_TESTING)
add_executable(${test_c_api} pch.cpp test_period.cpp test_sample.cpp test_c_api.cpp test_subsets.cpp 
                                  test_equation.cpp test_identity.cpp test_scalar.cpp test_table.cpp 
                                  test_kdb_comments.cpp test_kdb_equations.cpp test_kdb_identities.cpp 
                                  test_kdb_lists.cpp test_kdb_scalars.cpp test_kdb_tables.cpp 
                                  test_kdb_variables.cpp test_kdb_global.cpp test_lec.cpp test_report.cpp 
                                  test_simulation.cpp test_estimation.cpp test_computed_table.cpp 
                                  test_utils.cpp test_tokenizer.cpp test_import.cpp test_gsample.cpp test_a2m.cpp)

# Precompiled headers for faster compilation
target_precompile_headers(${test_c_api} PRIVATE pch.h)
target_link_libraries(${test_c_api} PUBLIC gtest_main iode_c_api)
target_link_options(${test_c_api} PUBLIC $<$<CXX_COMPILER_ID:MSVC>:/FORCE:MULTIPLE>)

message(STATUS "new TESTS target: ${test_c_api}")

include(GoogleTest)
gtest_discover_tests(${test_c_api})
endif()
