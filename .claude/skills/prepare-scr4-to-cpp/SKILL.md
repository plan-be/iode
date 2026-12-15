---
name: prepare-scr4-to-cpp
description: Prepare the migration of one sub-folder of scr4 (e.g. scr4/strs, scr4/base, scr4/date, scr4/swap, scr4/gzip...) to C++. Lists the functions and macros of that sub-folder used in api/, tests/ and pyiode/, documents their direct C++ equivalent in the skill scr4-to-cpp, and writes C++ inline helpers in api/utils/utils.h for those without one. Use when the user asks to prepare, inventory or analyse a scr4 sub-folder before replacing its calls. It does not change the callers (that is the job of the skill scr4-to-cpp).
allowed-tools: Read(.claude/skills/scr4-to-cpp/SKILL.md), Edit(.claude/skills/scr4-to-cpp/SKILL.md)
---

# Preparing the migration of a scr4 sub-folder to C++

Input: one sub-folder of `scr4/` (e.g. `scr4/strs`). If the user did not name one, ask.

Output:
- a list of the functions and macros of that sub-folder used in `api/`, `tests/` and `pyiode/`;
- for each of them, a row in the skill [scr4-to-cpp](../scr4-to-cpp/SKILL.md), in the section of
  that sub-folder;
- new C++ inline functions in [api/utils/utils.h](../../../api/utils/utils.h), with unit tests,
  for the functions and macros without a direct C++ equivalent.

**This skill does not change the callers** in `api/`, `tests/` or `pyiode/`, and it does not
change `scr4/`, except for the marker file `scr4/<sub>/scr4_only` (see
[Step 4](#step-4-mark-the-folder-scr4_only)). Replacing the calls is done afterwards with the
skill `scr4-to-cpp`.

**This skill is allowed to update the file
[.claude/skills/scr4-to-cpp/SKILL.md](../scr4-to-cpp/SKILL.md)** (see `allowed-tools` above):
steps 2 and 3 add or correct its rows, sub-sections and sections without asking first. Only
change the parts of that file about the scr4 sub-folder being prepared (its section and the
*No direct equivalent* section), and keep its CRLF line endings.

Follow the general rules of [scr4-to-cpp](../scr4-to-cpp/SKILL.md) (read the scr4 source,
preserve the behaviour, CP850 encoding, CRLF line endings).

## Step 1: list the functions and macros used in `api/`, `tests/` and `pyiode/`

1. **List the symbols of the sub-folder**:
   - functions: the functions defined in `scr4/<sub>/*.c`. In these K&R files, a definition is
     a line starting with the return type and the name, followed by `(`, without a final `;`.
     Their prototypes are in the `s_pro*.h` header of the sub-folder (e.g. `scr4/strs/s_prost.h`,
     `scr4/base/s_prodir.h`, `scr4/date/s_prodt.h`, `scr4/swap/s_prosw.h`) and sometimes in
     `scr4/s_probas.h` or `scr4/scr4.h`;
   - macros: the `#define` of the headers of the sub-folder (e.g. `scr4/strs/s_strs.h`) that
     are not include guards. Some functions are called through a macro of `scr4/s_alldoc.h`
     (`SCR_malloc` -> `SCR_malloc_orig` in `scr4/strs/s_allc.c`): list the macro name;
   - global variables declared `extern` in these headers, when they are used by `api/`.
   A function may be defined in another sub-folder than its header suggests: check where it is
   defined (`git grep -n "^[a-zA-Z_].*\bNAME\s*(" -- scr4 | grep -v ";"`).
2. **Search each symbol** in `api/`, `tests/` and `pyiode/` (whole words, code only):
   ```
   git grep -nw "NAME" -- api tests pyiode ':!archives'
   ```
   Ignore `archives/`, the build directories (`out/`, `build/`, `_deps/`) and the generated
   files (`*.pyi`, `gui/**/ui_*.py`). Count apart the calls in `legacy/a2m/`: this legacy C
   engine of the A2M language (formerly `scr4/a2m/`) is not migrated and is allowed to call scr4
   (see the general rule 8 of `scr4-to-cpp`); list them in the final report, not in the table. Ignore the matches in comments and in strings, and the
   names that only appear in a comment such as `// same as SCR_xxx()`.
   `legacy/zlib/` is a copy of the zlib files of `scr4/gzip` compiled as the target
   `legacy_zlib`: its functions (`compress2`, `uncompress`, `deflate`...) are defined there too,
   so a match in `api/` or `legacy/zlib/` for one of them is not a use of `scr4/gzip`.
3. **Keep only the symbols that are used.** For each one, note the number of uses and the
   files (e.g. `SCR_strip`: 23 uses in 9 files of `api/`).
4. **Show the list to the user** (a table: symbol, kind (function / macro / variable),
   defining file, number of uses, files) before going on. Symbols already documented in
   `scr4-to-cpp` keep their row: only check that it is still correct.

## Step 2: find a direct C++ equivalent

For each symbol of the list:

1. **Read its scr4 source** (and the functions it calls). Note the exact behaviour: `NULL`
   arguments, empty strings, in-place modification, return value, buffer sizes, CP850 accented
   letters, locale, edge cases. The comment of the scr4 source can be wrong: trust the code.
2. **Look for a direct equivalent**: a C++ / std expression (`std::string`, `std::vector`,
   `std::filesystem`, `<algorithm>`, `<charconv>`, `<chrono>`...) or an existing helper of
   `api/utils/utils.h` (read it first: `split_skip_empty`, `join`, `replace_all`,
   `text_to_lines`, `format_double_fixed_width`, `long_to_date`, `trim`...). It is a direct
   equivalent only if it gives the **same result** for the inputs used by the callers. When the
   behaviour differs on some inputs (`NULL`, empty string, CP850 letters, locale, negative
   values...), write the difference in the *Notes* column.
3. **When in doubt, check it**: write a temporary gtest that calls the scr4 function and the
   C++ code on many inputs (edge cases included) and compares the results. Remove it
   afterwards (do not commit it).
   To call a scr4 function from the test, declare it `extern "C"` with its exact prototype, or
   reuse the declaration of `api/iode_scr4.h` when it already exists (e.g. `SCR_free` is declared
   there returning `int`: a second declaration returning `void` does not compile).
4. **Read the callers too**: how they use the result and the return code. scr4 functions often
   report errors through a return code the callers ignore (e.g. `GzipDecodeStr()` freed its
   output buffer on error without setting it to `NULL`, and `KDB::load_binary()` freed it again:
   a double free). Write such bugs in the section of the sub-folder, with the fix to apply when
   the calls are replaced. Also look for the tests of the callers' feature, not only of the scr4
   name (e.g. compressed files are tested through `B_WsSaveCmp()` in `test_c_api.cpp`, which
   never names `GzipEncodeStr`), and say which paths of the callers have no test.
5. **Document it in [scr4-to-cpp](../scr4-to-cpp/SKILL.md)**, in the section of the sub-folder
   (`## \`scr4/<sub>/\`: ...`), in the right sub-section (memory, strings, tables, search,
   trimming, replacement, case, files, numbers, dates...). Create the section or the
   sub-section if it does not exist, in the order of the file. One row per function (or group
   of closely related functions):
   ```
   | `SCR_xxx(args)` | C++ replacement | Behaviour of scr4, differences, pitfalls. |
   ```
   Add a paragraph below the table for rules too long for a cell (see the *Format rules* of
   `SCR_fmt_dbl` or `SCR_long_to_fdate`).

## Step 3: write a C++ inline function when there is no direct equivalent

For each symbol without a direct C++ equivalent (the std code would be long, error prone or
repeated in many callers, or the behaviour is specific: CP850, fixed widths, scr4 rounding...):

1. **Write an inline function in [api/utils/utils.h](../../../api/utils/utils.h)**:
   - a descriptive snake_case name (e.g. `format_double_fixed_width`, `split_skip_empty`), not
     the scr4 name;
   - C++ types: `std::string` / `const std::string&` / `std::string_view` instead of `char*`,
     `std::vector<std::string>` instead of `char**`, a return value instead of an output buffer
     or an in-place modification;
   - same results as the scr4 function, except for the documented differences (no buffer
     limit, no crash on `NULL`, an exception instead of a silent wrong value...);
   - independent of the C locale (no `std::isalpha`/`std::toupper` when the scr4 function is
     CP850 aware) and portable: it must compile with MSVC and GCC (use `#ifdef _MSC_VER` for
     platform code, as in `current_date_to_long()`);
   - a Doxygen comment: what it does, "Same behaviour as the scr4 function SCR_xxx()", the
     rules, an example, `@param`, `@return`, `@throw`, and the differences with scr4.

   When the scr4 function is a thin wrapper around a **third-party library copied into the
   sub-folder** (e.g. `GzipEncodeStr()` around the zlib of `scr4/gzip`), the helper calls the
   library functions directly. Declare them `extern "C"` in utils.h with their exact types
   (`extern "C" int compress2(unsigned char*, unsigned long*, const unsigned char*, unsigned
   long, int);`) rather than including the library header: utils.h is included almost
   everywhere, and old C headers define short macros and types (`Byte`, `uInt`, `OF`, `FAR`,
   `local`...). Check first that the header does not reach any C++ file (otherwise the two
   declarations must have the same linkage). The scr4 folder stays used through the library:
   see [Step 4](#step-4-mark-the-folder-scr4_only) to free it.
2. **Add a unit test** `TEST_F(UtilsTest, <functionName>)` in
   `tests/test_c_api/test_utils.cpp`. Its expected values come from the scr4 function: compare
   both on many inputs with a temporary test first (as in step 2), then keep the expected
   values as literals in the committed test (the committed test must not call scr4).
3. **Document it in [scr4-to-cpp](../scr4-to-cpp/SKILL.md)** like a direct equivalent:
   ```
   | `SCR_xxx(args)` | `new_function(args)` (utils.h) | Same behaviour (tested in `UtilsTest.newFunction`), except ... |
   ```
4. **Build and run the tests**:
   ```
   cmake --build --preset windows-debug --target iode_c_api
   cmake --build --preset windows-debug --target test_debug_c_api
   out/build/windows-debug/tests/test_c_api/test_debug_c_api.exe --gtest_filter=UtilsTest.*
   ```
   (run it from `tests/test_c_api`). `utils.h` is included almost everywhere: run the full
   suite `ctest --preset c-api-windows-debug` before proposing a commit.

## Step 4: mark the folder `scr4_only`

When **no function of the sub-folder is used outside `scr4/` any more** (calls from the legacy
A2M engine `legacy/a2m/` excepted), mark the folder.
This can be true from step 1 on, or only once the user has removed the last calls.

1. **Check it**: no function defined in `scr4/<sub>/*.c` appears in `api/`, `legacy/zlib/`,
   `tests/`, `pyiode/` or `gui/` (same search as in step 1, with `gui` added, comments
   excluded).
   Functions declared in the headers of the sub-folder but defined in another sub-folder do
   not count: they belong to the folder that defines them.

   **A third-party library copied into the sub-folder** (e.g. zlib in `scr4/gzip`) still used by
   a helper: the whole `scr4/` folder will be moved to `archives/` one day, so the library must
   live outside it. With the user's agreement (it is a build change), copy **only the files the
   used functions need** (follow the `#include`s and the functions they call) into a new folder
   `legacy/<name>/` (at the root of the repository), compiled as a new static library
   `legacy_<name>` like `legacy/zlib/`: a `CMakeLists.txt` with `add_library(legacy_<name> STATIC)`,
   its sources and the scr4 compile options, an `add_subdirectory(<name>)` in
   `legacy/CMakeLists.txt`, and `legacy_<name>` added to `target_link_libraries(iode_c_api PUBLIC ...)`
   in `api/CMakeLists.txt`. The library must not use any function of `iode_c_api` (no circular
   dependency between static libraries).
   Keep the file names and the code; only remove the includes of the scr4 headers when the
   library does not use them (`legacy/zlib/s_gzconf.h` no longer includes `scr4.h`). Keep the
   copyright notices of the library.
   The same symbols are then defined in `legacy_<name>` and in `iode_scr4`. This is safe only if
   nothing outside the sub-folder still uses it: the linker then takes the symbols from
   `legacy_<name>` and never pulls the objects of the sub-folder from the static library
   `iode_scr4`. **Check it with a build**: comment out `add_subdirectory(<sub>)` in
   `scr4/CMakeLists.txt`, reconfigure (`cmake --preset windows-debug`), build
   `test_debug_c_api` and run the tests of the helpers, then **restore `scr4/CMakeLists.txt`**
   and reconfigure again. If it does not link, the sub-folder is still used: do not mark it.
   Reconfiguring regenerates some tracked files (e.g. `doc/iode_skill/iode/examples/*.md`):
   restore them with `git checkout -- <file>` if they changed, and do not commit them.
2. **Create the file `scr4/<sub>/scr4_only`** (CRLF line endings, like the other files of
   `scr4/`), with this text (date of the check):
   ```
   scr4_only: the functions of this folder (scr4/<sub>) are only used inside the scr4/ folder
   (and by the legacy A2M engine legacy/a2m/, formerly scr4/a2m/).

   Checked on <YYYY-MM-DD>: no function defined in scr4/<sub>/*.c is used in api/, tests/,
   pyiode/ or gui/.

   Do not call them from api/, tests/, pyiode/ or gui/: use the C++ replacement documented
   in the section "scr4/<sub>/" of .claude/skills/scr4-to-cpp/SKILL.md.
   If a new call is really needed, remove this file and update that section.
   ```
   No build file lists it: it changes nothing in the build. When the functions of a library
   were copied to `legacy/<name>/`, add a sentence after the "Checked on" paragraph saying
   that they are compiled from that copy (see `scr4/gzip/scr4_only`).
3. **Update [scr4-to-cpp](../scr4-to-cpp/SKILL.md)**: in the section of the sub-folder, say
   that no function of it is used outside `scr4/` (and `legacy/a2m/`) and that the folder is marked by
   `scr4/<sub>/scr4_only`; add the sub-folder to the list *Marked folders* of the general
   rule 8. If a library was copied to `legacy/<name>/`, list the copied files, the change
   made to them and the files not copied, and update the `legacy/` table of the main `CLAUDE.md`.

If a function of the sub-folder is still used outside `scr4/`, do not create the marker: list
the remaining calls in the final report.

## Final report

Give the user:
- the table of step 1 with, for each symbol, its C++ replacement (direct equivalent or new
  helper of `utils.h`);
- the symbols left without a replacement, and why (they go to the section *No direct
  equivalent* of `scr4-to-cpp`);
- the behaviour differences between scr4 and the C++ code;
- the test results;
- whether the folder was marked `scr4_only` (step 4), or the calls that still prevent it.

Commit only when the user asks. Commit message: `C++ API: (new_function, ...)` for the helpers
of `utils.h` and their tests, `CMAKE:` for a new folder `legacy/<name>/` (target `legacy_<name>`), `C API: (scr4/<sub>)`
for the marker file, `DOC: (skill scr4-to-cpp)` for the documentation (see CLAUDE.md).
