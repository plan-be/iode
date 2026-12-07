# ---- Claude "iode" skill ----
# The skill lets Claude write IODE reports (.rep) and Python scripts using the iode package in
# any user project. See README.md.

# -- examples/*.md, generated from the tutorial notebooks doc/source/tutorial/*.ipynb --
# getting_started.ipynb -> examples/getting_started.md (paired Python / report examples)
# larray.ipynb, numpy.ipynb, pandas.ipynb -> examples/larray.md, numpy.md, pandas.md
# The conversion runs at configure time. Listing the notebooks (and the script) in
# CMAKE_CONFIGURE_DEPENDS makes CMake re-run the configure step (and thus regenerate the
# Markdown files) at the next build of any target, each time a notebook is modified.
# The notebooks are not executed: the outputs stored in them are used.
# A Markdown file is only rewritten when its content changes.
set(TUTORIAL_NOTEBOOKS getting_started larray numpy pandas)
set(TUTORIAL_DIR ${CMAKE_SOURCE_DIR}/doc/source/tutorial)
set(NOTEBOOK_TO_MARKDOWN_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/scripts/notebook_to_markdown.py)
set(BUILD_IODE_SKILL_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_iode_skill.py)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${NOTEBOOK_TO_MARKDOWN_SCRIPT})

foreach(NOTEBOOK_NAME IN LISTS TUTORIAL_NOTEBOOKS)
    set(NOTEBOOK_FILE ${TUTORIAL_DIR}/${NOTEBOOK_NAME}.ipynb)
    set(MARKDOWN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/iode/examples/${NOTEBOOK_NAME}.md)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${NOTEBOOK_FILE})

    if(Python_EXECUTABLE)
        execute_process(
            COMMAND ${Python_EXECUTABLE} ${NOTEBOOK_TO_MARKDOWN_SCRIPT} ${NOTEBOOK_FILE} ${MARKDOWN_FILE}
            RESULT_VARIABLE NOTEBOOK_TO_MARKDOWN_RESULT
            OUTPUT_VARIABLE NOTEBOOK_TO_MARKDOWN_OUTPUT
            ERROR_VARIABLE NOTEBOOK_TO_MARKDOWN_ERROR
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        if(NOTEBOOK_TO_MARKDOWN_RESULT EQUAL 0)
            message(STATUS "iode skill: ${NOTEBOOK_TO_MARKDOWN_OUTPUT}")
        else()
            message(WARNING "iode skill: could not generate ${MARKDOWN_FILE}:\n"
                            "${NOTEBOOK_TO_MARKDOWN_ERROR}")
        endif()
    else()
        message(WARNING "iode skill: Python not found. ${MARKDOWN_FILE} not updated.")
    endif()
endforeach()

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
