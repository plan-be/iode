# ---- Claude "iode" skill ----
# The skill lets Claude write IODE reports (.rep) and Python scripts using the iode package in
# any user project. See README.md.

# -- examples/getting_started.md, generated from the tutorial notebook getting_started.ipynb --
# The conversion runs at configure time. Listing the notebook (and the script) in
# CMAKE_CONFIGURE_DEPENDS makes CMake re-run the configure step (and thus regenerate
# getting_started.md) at the next build of any target, each time the notebook is modified.
# The notebook is not executed: the outputs stored in it are used.
# getting_started.md is only rewritten when its content changes.
set(GETTING_STARTED_NOTEBOOK ${CMAKE_SOURCE_DIR}/doc/source/tutorial/getting_started.ipynb)
set(GETTING_STARTED_MARKDOWN ${CMAKE_CURRENT_SOURCE_DIR}/iode/examples/getting_started.md)
set(NOTEBOOK_TO_MARKDOWN_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/scripts/notebook_to_markdown.py)
set(BUILD_IODE_SKILL_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_iode_skill.py)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${GETTING_STARTED_NOTEBOOK} ${NOTEBOOK_TO_MARKDOWN_SCRIPT})

if(Python_EXECUTABLE)
    execute_process(
        COMMAND ${Python_EXECUTABLE} ${NOTEBOOK_TO_MARKDOWN_SCRIPT}
                ${GETTING_STARTED_NOTEBOOK} ${GETTING_STARTED_MARKDOWN}
        RESULT_VARIABLE NOTEBOOK_TO_MARKDOWN_RESULT
        OUTPUT_VARIABLE NOTEBOOK_TO_MARKDOWN_OUTPUT
        ERROR_VARIABLE NOTEBOOK_TO_MARKDOWN_ERROR
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(NOTEBOOK_TO_MARKDOWN_RESULT EQUAL 0)
        message(STATUS "iode skill: ${NOTEBOOK_TO_MARKDOWN_OUTPUT}")
    else()
        message(WARNING "iode skill: could not generate ${GETTING_STARTED_MARKDOWN}:\n"
                        "${NOTEBOOK_TO_MARKDOWN_ERROR}")
    endif()
else()
    message(WARNING "iode skill: Python not found. ${GETTING_STARTED_MARKDOWN} not updated.")
endif()

# -- target iode_skill: assembles the complete skill in <build_dir>/iode_skill --
# The skill needs the stub files (*.pyi) of the iode package: build iode_cython first
# (release presets).
add_custom_target(iode_skill
    COMMAND ${Python_EXECUTABLE} ${BUILD_IODE_SKILL_SCRIPT} ${CMAKE_BINARY_DIR}/iode_skill
            --iode-version ${PROJECT_VERSION}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Building the Claude iode skill in ${CMAKE_BINARY_DIR}/iode_skill"
    VERBATIM
)
