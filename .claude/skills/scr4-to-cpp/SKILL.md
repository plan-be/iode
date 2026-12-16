---
name: scr4-to-cpp
description: Replace calls to legacy scr4 C functions (SCR_*, U_*, SW_*, YY_*) in the IODE C++ API (api/) by modern C++ code using std::string, std::vector, smart pointers, the std library or the helpers of api/utils/utils.h. Use when refactoring a function of api/ that still uses char*/char** tables, SCR_malloc/SCR_free, SW_nalloc/SW_nfree, SCR_vtom/SCR_mtov, SCR_stracpy, SCR_strip, SCR_sqz, U_pos, U_is_in, etc.
---

# Replacing scr4 functions by C++ code

The `scr4/` directory is a legacy K&R C library. New code in `api/` must use the STL and the
helpers of [api/utils/utils.h](../../../api/utils/utils.h) instead. This skill lists, for each
scr4 function, its exact behaviour and its C++ replacement. The sections follow the
sub-folders of `scr4/` where the functions are defined.

**Do not change `scr4/` itself** (unless the user asks for it). Only the callers in `api/` are
migrated.

## General rules

1. **Read the scr4 source before replacing a call.** scr4 functions often have subtle
   behaviours (empty tokens skipped, only `' '` removed, accented CP850 letters converted,
   in-place modification, `NULL` accepted...). The tables below summarize them, but the
   source in `scr4/strs/` and `scr4/base/` is the reference.
2. **Preserve the behaviour**, unless the user asks otherwise. When a behaviour changes
   (e.g. `NULL` -> empty string), say it explicitly in the final report and the commit message.
3. **Ownership changes must be complete.** A `char*` allocated with `SCR_malloc`/`SW_nalloc`
   is freed with `SCR_free`/`SW_nfree` (they are interchangeable: `SW_nalloc` calls
   `SCR_malloc`, `SW_nfree` calls `SCR_free`). Memory allocated with `new[]` (e.g. by
   `copy_char_array()` or `vector_to_double_char()` from utils.h) must **never** be freed with
   `SCR_free`/`SCR_free_tbl`, and vice versa.
4. **Structs containing C++ members** (`std::string`, `std::vector`, `std::shared_ptr`) must be
   created with `new`/`std::make_shared`, never with `SCR_malloc`/`RP_alloc`
   (no constructor would run).
5. **`goto` over initialisations**: legacy functions often use `goto done`. A C++ object with
   a non-trivial constructor (`std::string`, `std::vector`...) declared between the `goto` and
   its label is a compile error (MSVC C2362). Declare it before the first `goto`, put it in its
   own `{ }` block, or replace the `goto done` paths by direct `return`s.
6. **Functions still taking `char*`**: when a callee still expects a modifiable `char*`, pass
   `str.data()` (C++17). If the callee shrinks the string by writing a `'\0'`, `str.size()` is
   no longer accurate: only use the string as a C string (`c_str()`) afterwards.
   When it expects an allocated `char*` it will free, pass `SCR_stracpy(str.c_str())`.
7. **Text encoding**: strings in reports and IODE objects are CP850 (OEM) encoded. scr4
   functions such as `SCR_upper`, `SCR_is_alpha` or `SCR_is_anum` know the CP850 accented
   letters; `std::toupper`/`std::isalpha` (and utils.h `to_upper()`) do **not**. Use the helpers
   of [api/utils/oem_text.h](../../../api/utils/oem_text.h) (included by utils.h): `oem_upper()`,
   `is_oem_alpha()`, `is_oem_alnum()`... See the *Case and character classes* table.
8. **Folders marked `scr4_only`**: a file `scr4/<sub>/scr4_only` means that no function of
   that sub-folder is used outside `scr4/` any more (in `api/`, `legacy/`, `tests/`, `pyiode/`
   or `gui/`). The targets of `legacy/` (`legacy_a2m`, `legacy_zlib`) do not use scr4 at all: they
   are not linked to `iode_scr4`.
   **Never add a call** to one of its functions outside `scr4/`: use the C++ replacement of its
   section below. Marked folders: `scr4/lst/`, `scr4/isc/`, `scr4/date/`, `scr4/base/`, `scr4/gzip/`, `scr4/swap/`. If a new call is really unavoidable, ask the
   user first, then remove the marker and update the section of that sub-folder.

## `scr4/strs/`: memory, strings, tables of strings, files, number formatting

Goal of the migration: replace `char*`, `unsigned char*` and `U_ch*` by `std::string` everywhere
it is possible. The helpers are in [api/utils/utils.h](../../../api/utils/utils.h), which includes
[api/utils/oem_text.h](../../../api/utils/oem_text.h) (CP850 characters and texts, conversion between code pages; only
the std library and the Windows API or iconv, shared with `legacy/a2m`). Each helper was compared with its scr4 function on many random inputs
(inventory and comparison of 2026-12-16): the differences are in the *Notes*.

The folder is **not** marked `scr4_only`: it is still used by `api/`, `pyiode/` and `tests/`.
`(unused)` in the *Notes* = no call left outside `scr4/`. When the last call of a file is removed,
also remove its `#include` of `scr4/scr4.h`, `scr4/strs/s_strs.h`, `scr4/strs/s_prost.h` or
`api/iode_scr4.h`. The macro `U_ch` (`unsigned char`) disappears with the `U_ch*`.

### Memory and string copies

`SCR_malloc` and `SCR_realloc` are macros of `scr4/s_alldoc.h` calling the functions of
`scr4/strs/s_allc.c`. For `SW_nalloc`/`SW_nfree`, see [`scr4/swap/`](#scr4swap-swap-allocator).

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_malloc(n)` | `std::string`, `std::vector<T>`, `std::make_shared<T>()`, `new T()` | Zero-fills the memory. Returns `NULL` if `n == 0`. |
| `SCR_free(p)` | destructor / `delete` / nothing | Accepts `NULL`. |
| `SCR_realloc(p, elsize, oldn, newn)` | `vec.resize(newn)`, `str.append(...)`, `str.push_back(...)` | New elements are zero-filled. |
| `SCR_stracpy(in)` | `std::string out(in);` | Returns `NULL` if `in == NULL`: guard with `in ? std::string(in) : std::string()`. Some callers use the `NULL` as "not set" (`RP_VSEPS`, `CSV_*`): see [Ownership groups](#ownership-groups-of-strings-and-buffers). |
| `SCR_strfacpy(&old, in)` | `old = in;` | Frees `old` then copies `in`. |
| `SCR_stracat(in, add)` | `std::string res = in + add;` | (unused) Returns `NULL` if both are empty or `NULL`. |
| `SCR_strafcat(in, add)` | `in += add;` | Frees `in`. Returns `in` unchanged if `add == NULL`. |
| `SCR_strlcpy(out, in, n)` | `out = std::string(in).substr(0, n);`, or `snprintf(out, n + 1, "%s", in);` if `out` must stay a `char[]` | Copies at most `n` chars and **then** writes the final 0: `out` needs `n + 1` bytes (it is not the `strlcpy` of BSD). `in == NULL` gives `""`. |
| `AllocDocLoop()`, globals `SCR_ALLOC_DOC`, `SCR_ALLOC_DOC_LOGFILE`, `SCR_TOTAL_ALLOC` | none (memory debugging of scr4) | Used by `pyiode/cli.cpp` (Cython functions `get_total_allocated_memory()`, `alloc_doc_loop()`). When `SCR_ALLOC_DOC == 1`, `SCR_malloc` records every block (file, line, size); `AllocDocLoop()` writes the blocks not freed (at most 1000) and their total to `SCR_ALLOC_DOC_LOGFILE` (overwritten) or to `stdout` if it is `NULL`. Returns -1 if the log file cannot be created, 0 otherwise (also when `SCR_ALLOC_DOC == 0`: nothing written). `SCR_TOTAL_ALLOC` is the number of bytes allocated by `SCR_malloc` and not freed. Only covers the `SCR_malloc` allocations: it disappears with them. |

### Tables of strings (`char**` terminated by a `NULL` pointer)

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `char** tbl` | `std::vector<std::string>` | |
| `SCR_tbl_size(tbl)` | `vec.size()` | 0 if `tbl == NULL`. Last use: `U_cmp_tbls()` of `test_c_api.cpp` (the `cimport` in pyiode is dead code). |
| `SCR_free_tbl(tbl)` | nothing (destructor) | Accepts `NULL`. Last use: `free_tbl()` of `pyiode/cli.cpp`, dead code to remove with its declaration in the `.pxd` and the `cimport`s. |
| `SCR_add_ptr(&tbl, &n, txt)` | `vec.push_back(txt);` | (unused) `SCR_add_ptr(&tbl, &n, NULL)` only adds the final `NULL` terminator: drop it. The global `SCR_ADD_PTR_CHUNCK` only tunes reallocations: drop it too. |
| `SCR_copy_tbl(tbl)` | `std::vector<std::string> copy = vec;` | (unused) |
| `SCR_vtom(str, sep)` | `split_skip_empty(str, std::string(1, sep))` (utils.h) | (unused) Empty tokens are skipped: `"A,,B,"` -> `{"A", "B"}`. `NULL` -> `NULL`; `""` -> empty table. |
| `SCR_vtoms(str, seps)` | `split_skip_empty(str, seps)` (utils.h) | (unused) Same as `SCR_vtom` with several separators. |
| `SCR_vtoms2(str, seps, 0)` | `split_multi(str, seps)` (utils.h) | (unused) Keeps empty tokens. With `supdbl = 1`, same as `SCR_vtoms`. |
| `SCR_vtoms3(str, seps, supdbl)` | `split_multi_quoted(str, seps, '"')` (utils.h) | (unused) Text between `"` is not split. Check the edge cases: `SCR_vtoms3` has a known bug with `"abc","def"`. |
| `SCR_mtov(tbl, sep)` | `join(vec, std::string(1, sep))` (utils.h) | (unused) `NULL` table -> `NULL`. |
| `SCR_mtovs(tbl, seps)` | `join(vec, seps)` (utils.h) | (unused) |
| `ScrStrIsIn(tbl, f)` | `std::find(vec.begin(), vec.end(), f) != vec.end()` | |
| `SCR_text(str, seps, lg)` | `text_to_lines(str, seps, lg)` (utils.h) | (unused) Wraps a text into lines of at most `lg` chars, cut after the last char of `seps`. See the details below. |

Do **not** use `split(str, sep)` or `split_multi(str, seps)` (utils.h) to replace `SCR_vtom` /
`SCR_vtoms`: they **keep** the empty tokens and return `{""}` for an empty string.
When the separators are exactly the white spaces (`" \t\n\r\v\f"`), `split_whitespace(str)`
(utils.h) gives the same result as `split_skip_empty`.

#### `SCR_text(str, seps, lg)`: wrap a text into lines

Behaviour of `SCR_text()` (`scr4/strs/s_sttext.c`), for each line:

1. skip the leading white spaces (`SCR_is_space`: `' '`, `\t`, `\n`, `\r`, `\v`, `\f`);
2. read at most `lg` chars, stopping before a `'\n'`, and remember the position of the last
   char of `seps` found at an index `> 0`;
3. if the line is too long (more chars follow) and a separator was found, the line ends
   **after** that separator (the separator is kept, even if it is a space); otherwise it ends
   before the `'\n'`, at the end of the text, or after exactly `lg` chars (a word longer than
   `lg` is cut).

Notes:
- the trailing spaces of a line are **not** removed: with `seps = ", ;"` and `lg = 15`,
  `"Jean, Marc, Pierre, Louis"` gives `"Jean, Marc, "` (with a trailing space; the example in
  the scr4 comment is wrong) then `"Pierre, Louis"`;
- a text containing only white spaces gives an empty table;
- `SCR_text(NULL, ...)` crashes and `SCR_text(str, seps, lg <= 0)` **loops forever**.

`text_to_lines(str, seps, lg)` (utils.h) has exactly the same behaviour (tested in
`UtilsTest.textToLines`), except that it returns an empty vector if `lg <= 0`. It uses the
fixed set of white spaces of `SCR_is_space` (not `std::isspace`, which depends on the locale).

Typical use: `wrap_text(str, lg)` (utils.h) wraps a text and joins the lines with `'\n'`:
`join(text_to_lines(str, ";,*+-/) ", lg), "\n")`.

To pass a `std::vector<std::string>` to a function still expecting a `char**`:
`vector_to_double_char(vec)` (utils.h) allocates with `new[]`, so free each element with
`delete[]` and then the table with `delete[]`. **Never** free it with `SCR_free_tbl`.

### Search and comparison

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `U_pos(ch, str)` | `str.find(ch)` (`std::string::npos` instead of `-1`) | Crashes if `str == NULL`. `U_pos('\0', str)` is `-1`. With a `size_t`, `npos` is the largest value: `pos >= 0` becomes `pos != npos`, and `pos > 0` becomes `pos != npos && pos > 0`. |
| `U_is_in(ch, str)` | `string_contains(str, ch)` (utils.h), or `is_char_in(ch, "...")` (oem_text.h) for a literal set | `U_is_in('\0', str)` is `0`, as `is_char_in(0, ...)`. With a `std::string`, `find('\0')` can match an embedded `'\0'`. |
| `U_index(str, sstr)` | `str.find(sstr)` | Returns `-1` if not found **or if `sstr` is empty** (`find("")` gives 0). |
| `get_pos_in_char_array(str, ch)` (utils.h) | `str.find(ch)` | Already a C-style helper. |
| `SCR_cstrcmp(s1, s2) == 0` | `oem_upper(s1) == oem_upper(s2)` (oem_text.h) | Case-insensitive, **including accented CP850 letters** (é == E). `NULL` handling: both `NULL` -> 0, one `NULL` -> -1. `to_upper(a) == to_upper(b)` is only correct for ASCII strings. |
| `SCR_cstrncmp(s1, s2, lg)` | same as above with `.compare(0, lg, ...)` | (unused) |
| `SCR_grep_gnl(pattern, str, ecase, all) == 0` | `wildcard_match(pattern, str, ecase, all)` (utils.h) | Wildcard match: scr4 returns **0 if `str` matches**, -1 otherwise; `wildcard_match()` returns **`true`** if it matches. See the rules below. Only called by `wrap_grep_gnl()` (`api/objs/kdb.h`), used by the search of objects (`k_grep.cpp`, `k_cmt.cpp`, `k_eqs.cpp`, `k_idt.cpp`...). |
| `SCR_grep(pattern, str, ecase) == 0` | `wildcard_match(pattern, str, ecase)` | `SCR_grep_gnl` with `all = '*'`. Only called by `IMP_grep()` (`k_rules.cpp`). |

Rules of `SCR_grep_gnl(pattern, str, ecase, all)` (`scr4/strs/s_stgrep.c`) and `wildcard_match()`
(same results on 2.5 million random patterns without `&`; tested in `UtilsTest.wildcardMatch`):
- `all` is **the wildcard char** (usually `'*'`), not a boolean: it matches any sequence of
  chars, even empty. A pattern made of this char alone matches everything;
- `?` = exactly one char; `@` = one unaccented letter, digit or `'_'`; `&` = one char
  that is not one of them; `|` = like `@`, or nothing at the start / end of `str`; `!` = like
  `&`, or nothing at the start / end of `str` (`"*!A1!*"` matches `"2*A1+B"` and `"A1"`, not
  `"2*CA1+B"`); `\` before a special char removes its meaning;
- the CP850 **accented letters are not case-folded** (`é` does not match `E`), do not match `@` and
  match `&`: the chars are read as signed `char`, so they are negative for `SCR_upper_char()`;
- the whole `str` must match (`"c"` does not match `"test.c"`);
- if `*` is not the last char of the pattern, the rest needs at least one char: `"A**"` and `"A*|"`
  do not match `"A"`.

Differences of `wildcard_match()` (the only ones found): `&` does not match the end of the text
(`SCR_grep_gnl` then read after the final `'\0'`), and the pattern is not modified (scr4 modified it
in place with `|` or `!`, although `wrap_grep_gnl()` passes the `c_str()` of a `const std::string`).

### Trimming, squeezing, justification (all in place in scr4)

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_strip(str)` | `str = strip_end(str)` (oem_text.h) | Removes **all** trailing chars `<= ' '` (spaces, tabs, `\n`, control chars), only at the **end**. Not the same as `trim()` (both ends, whitespace only). The accented letters are kept. |
| `SCR_pstrip(str, punct)` | `str.erase(str.find_last_not_of(punct) + 1)` | (unused) Removes the trailing chars in `punct`. Guard `npos` (all chars in `punct` -> `""`). |
| `U_ljust_text(str)` | `str = str.substr(n) + std::string(n, ' ')` where `n` = number of leading `is_space_char()` | Keeps the **length** (spaces moved to the end). Does nothing if the string is only spaces. Usually followed by `SCR_strip`: then `trim()` (utils.h) is equivalent. Last use: `read_line()` of `b_rep_engine.cpp`. |
| `U_rjust_text(str)` | symmetric of `U_ljust_text` | Keeps the length. |
| `U_shift_text(str, n)` | `n > 0`: `str.substr(n) + std::string(n, ' ')`; `n < 0`: `std::string(-n, ' ') + str.substr(0, size + n)` | (unused) Keeps the length. |
| `U_ljust_text(str); SCR_strip(str);` | `trim(str)` (utils.h) | `trim` uses `" \t\n\r\f\v"`; `SCR_strip` also removes trailing control chars. |
| `SCR_sqz(str)` | `std::erase(str, ' ');` | Removes only `' '` (not tabs). |
| `U_sqz_text(str)` | `SCR_sqz` equivalent + pad with `' '` to the original length | |
| `SCR_asqz(str, chars)` | `std::erase_if(str, [&](unsigned char c) { return !is_oem_alnum(c) && chars.find(c) == std::string::npos; });` | Keeps letters (**including CP850 accented letters**), digits and the chars of `chars`. The lambda must take an `unsigned char`. Last use: `k_iprn.cpp`. |

### Replacement

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_replace(txt, repl, by)` | `replace_all(str, repl, by)` (utils.h) | In place. Replaces all occurrences left to right, without overlap and without rescanning the inserted text: `"AAAA","AA","A"` -> `"AA"`. Returns the number of replacements. scr4 requires `txt` to be large enough; `std::string` grows by itself. |
| `SCR_areplace(txt, repl, by)` | `std::string res = txt; replace_all(res, repl, by);` | (unused) Result allocated, `txt` unchanged. |
| `SCR_replace_word(txt, repl, by)`, `SCR_areplace_word` | `replace_word(str, repl, by)` (utils.h) | (unused) `"AB+ABC+AB_C+AB/2"`, `"AB"` -> `"XXXX"` gives `"XXXX+ABC+AB_C+XXXX/2"`. |
| `SCR_replace_gnl(txt, repl, by, chars)` | `replace_word(str, repl, by, chars)` (utils.h) | Same behaviour (tested in `UtilsTest.replaceWord`), but returns the number of replacements instead of `txt`. A match is replaced only if the char before and the char after are not a letter (CP850 included), a digit or a char of `chars`; the inserted text is not rescanned. `chars == NULL`: use `replace_all()`. **scr4 works in place: `txt` must be large enough**, which its only caller `CLEC::print_definition()` (`k_lec.cpp`, `max(512, 4 * length)`) does not guarantee. It uses `"_\\"` so that a name already inside an A2M escape `\iNAME\I` is not replaced again. |

#### Text written between quotes

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_fprintf_esc(fd, txt, syn)` | `fputs(escape_text(txt, syn).c_str(), fd)` or `out << escape_text(txt, syn)` (utils.h) | Same text (tested in `UtilsTest.escapeText`): `\` before each `"` and `\`, between `'"'` if `syn != 0`. Used to save the ASCII files of comments, equations, lists and tables. |

### Case and character classes (CP850 aware)

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_lower(str)`, `SCR_lower_char(ch)` | `ascii_lower(str)`, `ascii_lower_char(ch)` (oem_text.h) | Only `A-Z` are converted. Do not use `to_lower(str)` (utils.h): `std::tolower` depends on the current C locale, and the Python interpreter sets `LC_CTYPE` to the user locale at startup. |
| `SCR_upper(str)`, `SCR_upper_char(ch)` | `oem_upper(str)`, `oem_upper_char((unsigned char) ch)` (oem_text.h) | Also converts the CP850 accented letters to the **unaccented** capital (`é`->`E`, `ç`->`C`, `Ä`->`A`...). `to_upper(str)` (utils.h) does not. |
| `SCR_is_upper(ch)` | `ch >= 'A' && ch <= 'Z'` | (unused) ASCII only. |
| `SCR_is_lower(ch)` | `is_oem_lower(ch)` (oem_text.h) | `a-z` **and** all the CP850 accented letters, even the capitals. |
| `SCR_is_alpha(ch)` | `is_oem_alpha(ch)` (oem_text.h) | `A-Z`, `a-z` and CP850 accented letters. |
| `SCR_is_num(ch)` | `is_digit_char(ch)` (oem_text.h) | |
| `SCR_is_anum(ch)` | `is_oem_alnum(ch)` (oem_text.h) | Does **not** accept `'_'`. |
| `SCR_is_space(ch)` | `is_space_char(ch)` (oem_text.h) | `' '`, `\t`, `\n`, `\r`, `\v`, `\f`. `std::isspace` may accept other chars in another locale. |

These helpers give the same result as scr4 for all the codes from -128 to 255. **The sign matters**:
a `char` (signed) holding an accented letter is negative, and is then neither converted nor
considered as a letter, in scr4 as in the helpers. `SCR_upper()`, `SCR_lower()`, `SCR_asqz()` work
on `unsigned char`: cast to `unsigned char` to get their behaviour. When a caller passes a plain
`char` to `SCR_is_anum(str[i])`, the accented letters are ignored: after replacing a `U_ch*` by a
`std::string`, add the cast `(unsigned char) str[i]`, or the behaviour changes.

The `std::isxxx`/`std::toxxx` functions depend on the current C locale: do not use them here.

### Code pages

All the conversions are made by `convert_codepage(text, from, to)` (oem_text.h), between
`CODEPAGE_OEM` (CP850), `CODEPAGE_ANSI` (CP1252) and `CODEPAGE_UTF8`, with the Windows API or iconv.
`oem_to_utf8()` / `utf8_to_oem()` (utils.h) and the helpers below are based on it. **They do not give the
same results as scr4**, whose tables are wrong for many characters (decision of 2026-12-16: the
real conversion is used, also in the output of `legacy/a2m`). The usual accented letters do not change.
A character without equivalent gives a similar one or `?` (chosen by the system: it may differ
between Windows and Linux). Replacing a scr4 call is thus a visible bug fix: add it to the changelog.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_OemToAnsiChar(ch)`, `SCR_AnsiToOemChar(ch)` | `oem_to_ansi_char(ch)`, `ansi_to_oem_char(ch)` (oem_text.h) | Used by `$SysAnsiToOem` / `$SysOemToAnsi` (`api/report/commands/b_fsys.cpp`), char by char on a file. The scr4 table is wrong for 59 OEM codes (`ø`, `Ø`, `ã`, `Ã`, `õ`, `Õ`, `ð`, `Ð`, `þ`, `Þ`, `©`, `®`, `¶`, box drawing...), is not a bijection, and `SCR_AnsiToOemChar` returned **uninitialised memory** for 19 ANSI codes. In C++, the codes 160-255 of ANSI are converted to OEM and back without loss. |
| `SCR_OemToAnsi(in, out)`, `SCR_AnsiToOem(in, out)` | `oem_to_ansi(str)`, `ansi_to_oem(str)` (oem_text.h) | `SCR_AnsiToOem` loops on the length of its **output** buffer: it is only right when used in place (its only caller, `k_itxt.cpp`, does). |
| `SCR_ConvertToUTF8(in, out, bom, ansi)` | `convert_file_to_utf8(in, out, from_ansi, add_bom)` (utils.h) | **The order of the last two arguments is reversed.** Same return codes 0, -1, -2 (tested in `UtilsTest.convertFileToUtf8`); read / write errors also reported (-3, -4), `in` and `out` can be the same file, null chars kept. The scr4 tables are wrong for 66 OEM and 48 ANSI codes. Text version: `oem_ansi_to_utf8(str, from_ansi)` (oem_text.h). |

### File names and files

For the directory functions (`SCR_split_dir`, `SCR_fullpath`, `SCR_getcwd`), see
[`scr4/base/`](#scr4base-directories).

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_cat_ext(res, filename, ext)` | `add_file_extension(filename, "." + ext)` (utils.h) | Adds the extension only if there is none. `scr4` takes `ext` **without** the dot. Same result for the usual names, but `add_file_extension()` throws if the name is empty or longer than 511 chars, and adds an extension to a name starting with a dot (`"/.abc"`), which scr4 left unchanged. Used by `b_pdest.cpp`. |
| `SCR_change_ext(res, filename, ext)` | `change_file_extension(filename, ext)` (utils.h) | Same behaviour (tested in `UtilsTest.changeFileExtension`); `ext` with or without its dot, `""` to remove it. `std::filesystem::path::replace_extension()` is different for `".rep"`, `"a.."` and the names containing `':'` or `'!'`. For the IODE files, see also `set_file_extension()` (`api/objs/objs.h`). |
| `SCR_rename(a, b)` | `std::error_code ec; std::filesystem::rename(a, b, ec);` | scr4 **fails (-1) if `b` exists**; `std::filesystem::rename` overwrites it: test `std::filesystem::exists(b)` first to keep the behaviour. |
| `SCR_copy_file(a, b)` | `std::filesystem::copy_file(a, b, std::filesystem::copy_options::overwrite_existing, ec)` | Both overwrite `b`. Copying a file onto itself is an error in C++ (scr4 emptied the file). The attributes (read-only) are also copied in C++. |
| reading a text file line by line with `SCR_add_ptr` | `std::ifstream` + `std::getline`, or `fopen`/`getc` + `std::string` | Keep the existing maximum line length checks (e.g. `RP_LINELENGTH`). |
| `SCR_append_file(in, out)` | `append_file(in, out)` (utils.h) | Same file and return codes: 0, -1 (cannot open `in`), -2 (cannot open `out`), -3 (read error), -4 (write error) (tested in `UtilsTest.appendFile`). Can be used with twice the same file; `out` is not created if `in` cannot be read. Used by `$SysAppendFile` (`b_fsys.cpp`). |
| `SCR_LoadRawFile(filename, &count)` | `read_binary_file(filename, content)` (utils.h), returns 0 or an error code | Only used by the helper `U_test_read_file()` of `tests/test_c_api/test_c_api.cpp`. Returns `NULL` if the file cannot be opened **or is empty** (`count` is then 0); `count` is not set if the file cannot be opened. |
| `SCR_read_line(fd, buf, lg)` | `std::getline(in, line)` on a `std::ifstream` in text mode | scr4 keeps the first `lg - 1` chars of the line (the rest is skipped) and returns -1 only at the end of the file. Only used by `b_eviews.cpp`. |
| `SCR_sleep(ms)` | `std::this_thread::sleep_for(std::chrono::milliseconds(ms))` | Only used by `$sleep` (`b_rep_cmds.cpp`, with its own declaration). A negative `ms` is a huge wait on Windows in scr4, no wait in C++. |
| `Debug(fmt, ...)` | write to a log file with `std::ofstream(..., std::ios::app)` | (unused; its only caller, `B_DSLog()` of the DataStream import, was removed) `printf`-like, at most 5 arguments, appended to `DebugFilename` (default `debug.win` in the current directory, opened and closed at each call). Does nothing if `DebugActif == 0`. **`B_DSLog()` passes the log text as the format**: a `'%'` in it is interpreted. |

### Number formatting

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_fmt_dbl(d, txt, size, nb_dec); SCR_sqz(txt);` | `format_double_value(d, size, nb_dec)` (utils.h) | (unused) Returns a `std::string` without spaces. **Returns `"-.-"` if `d` is not a number** (`!IODE_IS_A_NUMBER(d)`), where `SCR_fmt_dbl` gives `"--"`: test `IODE_IS_A_NUMBER(d)` first when the caller must keep `"--"` (e.g. `RP_fmt()`) or write its own missing value (e.g. `EXP_NA`). |
| `SCR_fmt_dbl(d, txt, size, nb_dec)` (without `SCR_sqz`) | `format_double_fixed_width(d, size, nb_dec)` (utils.h) | (unused) Exactly the same string as `SCR_fmt_dbl`: padded with spaces (or truncated) to `size` characters, `"--"` if `d <= -1.0e37`. Checked on ~27000 combinations of values, sizes and decimals. A negative `size` is replaced by 0. Unlike `SCR_fmt_dbl` (internal buffers of 80 bytes), there is no limit on `size`. |
| `SCR_fmt_long(res, mask, value)` | `format_long(value, mask)` (utils.h) | Same result (tested in `UtilsTest.formatLong`): from right to left, `'9'`, `'X'`, `'x'` and `'0'` take the next digit of `value`, then `' '` (`'0'` for `'0'`). Negative values are converted to `unsigned long` (as in scr4). Only used by `@fmt()` (`b_rep_fns.cpp`). |

Format rules of `SCR_fmt_dbl` / `format_double_fixed_width` (`nb_dec < 0` = free format):
- `nb_dec < 0` or `|d| > 1e20`: `"%<size>.<min(8, size)>lg"`;
- otherwise `"%<size>.<nb_dec>lf"`; if the result is longer than `size`, the trailing `'0'`
  (only if `nb_dec > 0`) then the trailing `'.'` are removed, and if it is still too long, `"%lg"`;
- if the result is still longer than `size`: `"%<size>.<size - 8>le"` if `size >= 8`, otherwise
  `"%lg"` and, if still too long, `size` `'*'`;
- the example in the scr4 comment is wrong: `SCR_fmt_dbl(12.3456789, buf, 6, 2)` gives
  `" 12.35"` (rounded, right-aligned), not `"12.34 "`.

### Ownership groups of strings and buffers

Change each group in one go (allocation, users and `free` together):

| Group | Files | Migration |
|-------|-------|-----------|
| result of `K_expand()` | `api/objs/grep.h`, `k_grep.cpp`; callers: `k_tbl.cpp`, `b_data.cpp`, `b_ws.cpp`, `b_rep_fns.cpp`, `l_token.cpp`, `k_sim_main.cpp`, `pyiode/iode_database/{abstract_database.pyx,cpp_api_database.pxd}` | Return a `std::string` (see bug 1). The result is `NULL` when nothing matches: the callers must test `empty()`. |
| `CSV_SEP`, `CSV_NAN`, `CSV_AXES`, `CSV_DEC` | setters in `b_ws.cpp`, defined in `k_ccvar.cpp` / `variables.h`, read by `save_csv()` and by `test_c_api.cpp` | `std::string` globals |
| `RP_VSEPS`, `RP_RPTSTR` | `reports.h`, `b_rep_cmds.cpp`, `b_rep_utils.cpp`, `b_rep_fns.cpp` | `std::string` globals |
| `E_split_eq()`, `E_dynadj()`, `E_DynamicAdjustment()` | `k_eqs.cpp`, `edit_estimate_eqs.cpp` | `std::string` results (see bug 2) |
| `GEM_mat` (`k_igem.cpp`), `row` / `col` (`b_ras.cpp`), `itmp` / `otmp` (`l_exec_mtfn.cpp`) | one file each | `std::vector<double>` |
| `RP_alloc()` / `RP_free()` and their blocks | `b_rep_utils.cpp` | Only used by `RP_repeat()` (`b_rep_cmds.cpp`): remove them once its `cmd` is a `std::string` |

### Bugs found in the callers (to fix when the calls are replaced)

Found on 2026-12-16 by reading the code (not reproduced by a test, not fixed yet):

1. **`K_expand()` returns memory allocated with `new char[]`, but its callers free it with
   `SCR_free()`** (`k_tbl.cpp`, `b_data.cpp`, `b_ws.cpp`, `b_rep_fns.cpp`, `l_token.cpp`,
   `abstract_database.pyx`): heap corruption when `SCR_ALLOC_DOC == 1`. The result is never freed in
   `CSimulation::sub_build_lists_order()` (`k_sim_main.cpp`). Fix: return a `std::string`.
2. `edit_estimate_eqs.cpp`: `c_eqs`, allocated with `new char[]`, is freed and reallocated by
   `SCR_strfacpy()` in `E_DynamicAdjustment()`, then freed with `delete[]`. That function always
   returns 0: if `E_dynadj()` fails, the caller builds a `std::string` from `NULL`. Fix: return a
   `std::string` and an error code (or throw).
3. `RP_repeat()` (`b_rep_cmds.cpp`): a missing closing `"` is not detected, and `cmd` overflows with
   more than 10 replacements. Fix: test `npos`; `std::string` + `replace_all()`.
4. `EV_cc_coefs()` (`b_eviews.cpp`): reads `lasteq[pos1 - 1]` with `pos1 == 0`.
5. `CSimulation::diverge()`: `diverg` is never freed.
6. `LecParser::macro()` (`l_token.cpp`): replacing `';'` by `','` modifies the IODE list itself.
7. Fixed buffers that can overflow: `W_vprintf()` (when the `'\\'` are doubled), `ibuf` / `obuf` of
   `B_A2mToAll()`, `rvar` / `cvar` (`b_ras.cpp`, `b_data.cpp`), `CLEC::print_definition()`.
8. `W_dest()` (`w_wrt.cpp`): `U_is_in('.', W_filename)` is also true for `"./dir/file"`: the extension
   is then missing. Fix: look for the dot in the file name only. The name is also converted to
   lowercase, which matters on Linux.
9. `ImportCommentsBST::read_comment()` (`k_ibst.cpp`): the parts of the comment after a missing one
   are neither used nor freed. Fix: `std::vector<std::string>`.
10. scr4 functions that shrink a `std::string` through `data()` / `c_str()` (`k_ecsv.cpp`,
    `b_ws.cpp`...) leave `size()` unchanged. Fix: use the helpers, which return a new string.
11. `K_CurrentVersion()` and `K_LastVersion()` return allocated memory and have no caller: remove them.
12. `SCR_rename()` fails if the target exists (see *File names and files*): keep this in `$SysMoveFile`
    unless the user asks otherwise.
13. `$SysAnsiToUTF8` is wrong for the ANSI codes 128-175 (`£`, `§`, `©`, `«`...: they are converted as OEM
    chars), `$SysOemToUTF8` for 66 OEM codes, `$SysOemToAnsi`, `$SysAnsiToOem`, `@ansi()` and the titles
    of the graphs for the codes listed in *Code pages*. Fix: the helpers of *Code pages*.

### Callers without a test

No test was found for: `$sleep`, `$vseps`, the `$A2mTo*` commands (`B_A2mToAll()`),
`B_PrintRtfTitle()` / `B_PrintRtfCopyright()`, `$SetPrinter`, `B_DataRasExecute()`,
`E_DynamicAdjustment()` / `E_dynadj()`, `CLEC::print_definition()`, the import of BST files and
`X_findtype()`. Write one before migrating them. The file commands (`$SysCopyFile`,
`$SysMoveFile`, `$SysAppendFile`, conversions), the `CSV_*` setters, the other imports, `W_dest()`,
`$repeat` and `@fmt()` / `@upper()` / `@lower()` / `@ansi()` are tested (`test_c_api.cpp`,
`test_import.cpp`, `rep_fns.rep`).

## `scr4/swap/`: swap allocator

`SW_nalloc` and `SW_nrealloc` are macros of `scr4/s_alldoc.h` calling the functions of
`scr4/swap/s_swallc.c`. They are thin wrappers of the `SCR_*` allocation functions of
[`scr4/strs/`](#memory-and-string-copies): `SW_nalloc` calls `SCR_malloc`, `SW_nrealloc` calls
`SCR_realloc`, `SW_nfree` calls `SCR_free`. The handle-based swap allocator itself (`SW_alloc`,
`SW_getptr`, segments, swap file) is **not used by IODE**: only by the test `Tests_SWAP` and,
inside `scr4/`, by `scr4/lst/s_lst2.c`. So every use of `scr4/swap` in `api/` can be mapped to
the C++ operators `new`, `new[]`, `delete` and `delete[]` (or to `std::vector` /
`std::string`, see the ownership groups below), plus the helper `resize_char_array()` of
utils.h for `SW_nrealloc`.

**No function defined in `scr4/swap/*.c` is used outside the `scr4/` folder** (in `api/`,
`tests/`, `pyiode/` or `gui/`), nor the macros `SW_nalloc` / `SW_nrealloc`, the types `SWHDL` /
`SWSTAT` and the `SW_*` globals (checked on 2026-12-15). The
folder is marked by the file `scr4/swap/scr4_only` (see the general rule 8). The replacements done
are listed at the end of this section.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `T* p = (T*) SW_nalloc(sizeof(T) * n)` | `T* p = new T[n]();` | The `()` is required: `SW_nalloc` zero-fills the memory (`memset` in `SCR_malloc_chk()`), a plain `new T[n]` does not. `SW_nalloc(0)` returns `NULL`, `new T[0]()` returns a non-null pointer (to be freed with `delete[]`): check the callers testing `NULL` (`IMP_InterpretVar()` in `k_imain.cpp`: `if(vector == NULL) goto err;` when the sample has 0 periods). Out of memory: `SW_nalloc` calls `SW_panic()`, which exits the program; `new` throws `std::bad_alloc`, so the `== NULL` checks after the allocation become dead code. Raw byte buffers (packs, XDR copies): `new char[n]()`, then cast. |
| `T* p = (T*) SW_nalloc(sizeof(T))` (one struct) | `T* p = new T();` | Value-initialisation `()` zero-fills a struct without a constructor, like `SW_nalloc` (e.g. `APICHRT` in `k_graph.cpp`). |
| `SW_nfree(p)` | `delete[] p;` (or `delete p;` for an object created by `new T()`) | Accepts `NULL`, like `delete`. **`delete[]` must be called on a pointer of the type given to `new[]`**: free a pack allocated as `new char[]` through a `char*` (e.g. `delete[] (char*) xdr_ptr`), never through `unsigned char*`, `OSIZE*` or `void*`. The return value of `SW_nfree` (always 0) is only returned by `P_free()` and never tested. Set the pointer to `nullptr` when it is reused (`BUF_DATA`). |
| `p = SW_nrealloc(p, old, new)` | `p = resize_char_array(p, old, new)` (utils.h) | Same behaviour (compared with `SW_nrealloc` on 379 combinations of sizes and `NULL`/non-null pointers, tested in `UtilsTest.resizeCharArray`) for a buffer allocated with `new char[]`: copies the first `min(old, new)` bytes, sets the other bytes to 0, frees `p`; returns `p` unchanged if `old == new`, a zero-filled buffer if `p == NULL` or `old == 0`. Differences: `SW_nrealloc(p, old > 0, 0)` exits the program (`SCR_realloc` returns `NULL` for 0 bytes, taken for an out of memory error: "Swap panic : Conventional memory full", after writing `debug.win` in the current directory), `resize_char_array()` frees `p` and returns `nullptr` (no caller asks for 0 bytes); `SW_nrealloc(p != NULL, 0, n)` loses `p` (memory leak), `resize_char_array()` frees it; `std::bad_alloc` instead of an exit. Like `SW_nrealloc`, the result is usually a new address: `p` and every pointer inside it (`pos` in `P_add()`) are invalid after the call. For text, `std::string::append()` is simpler (see group 6). |
| `SWHDL h = SW_alloc(size)`, `SW_free(h)`, `SW_getptr(h)` | none needed | Handle-based allocation: the memory is reached with `SW_getptr(h)`, a pointer that may change after another swap call. `SW_free()` accepts a handle `<= 0` and a handle already freed (no effect), and does nothing if the swap is not active (`SW_init()` not called). Only used outside `scr4/` by `LegacyAPITest.Tests_SWAP` (`tests/test_c_api/test_c_api.cpp`), which tests the allocator itself: remove that test when the other calls are replaced. `SW_getptr` only appears in comments of `api/`. |
| `SWHDL` in `struct KOBJ` (`k_objfile.cpp`) | `unsigned long` | `SWHDL` is `typedef unsigned long` in `s_swap.h`: 4 bytes on Windows, 8 bytes on Linux. `KOBJ` is read from and written to the IODE binary files (`sizeof(KOBJ)`): use exactly `unsigned long`, not `uint32_t` or `size_t`, to keep the file layout on both platforms. `OKOBJ` (`old_structs.h`) uses `short`. The include of `scr4/swap/s_swap.h` in `k_objvers.cpp` (comment "SWHDL") is not needed. `pyiode/iode_database/cpp_api_database.pxd` declares `ctypedef unsigned long SWHDL` but never uses it: remove it. |
| `SW_init(1)`, `SW_end()`, globals `SW_ACTIVE`, `SW_MIN_MEM`, `SW_MIN_SEGS`, `SW_SEG_SIZE` | remove | Only in `IodeInit()` / `IodeEnd()` (`api/report/undoc/b_api.cpp`). They start and stop the handle-based allocator (2 `LST` tables, 1 item allocated by `SW_alloc(1)`), which IODE does not use: `SW_nalloc` / `SW_nfree` do not need them. |
| `SW_status(&st)`, struct `SWSTAT` | `get_memory_status()`, `memory_status_to_string()` (`api/utils/memory.h`) | **Not the same values**: see `@memory()` below. Used by `@memory()` (`RPF_memory()`, `b_rep_fns.cpp`) and `RP_mem()` (`b_rep_debug.cpp`). |

**`@memory()`.** `SW_status()` only counted the blocks of the handle-based allocator, which IODE
does not use: `NBA`, `NBB`, `ALLOC` and `USED` were constant (1 item, 1 block, about 0.0 MB).
`FREE` was `SCR_free_mem()`: the available physical memory on Windows (`GlobalMemoryStatus()`),
but cast to a 32-bit `long`, so wrong (negative) above 2 GB, and 0 on Linux. Before the change,
`@memory()` returned `NBA=1, NBB=1, ALLOC=0.0 MB, FREE=-495.5 MB, USED=0.0 MB`.
The user chose (2026-12-15) to read the values from the OS, with the same text format without
`NBA` / `NBB`: `ALLOC=<n> MB, FREE=<n> MB, USED=<n> MB` (`memory_status_to_string()`, 1 decimal),
where `ALLOC` is the private memory of the process (Windows `PrivateUsage` of
`GetProcessMemoryInfo()`, Linux `VmData` of `/proc/self/status`), `USED` its physical memory
(Windows `WorkingSetSize`, Linux `VmRSS`) and `FREE` the available physical memory (Windows
`ullAvailPhys` of `GlobalMemoryStatusEx()`, Linux `MemAvailable` of `/proc/meminfo`). The values
change at every call: the reference output in `tests/data/output/rep_fns.ref.a2m` stays marked
"unstable".

### Ownership groups (migrate each group in one go)

Because `SW_nalloc` is `SCR_malloc` and `SW_nfree` is `SCR_free`, the callers mix the two
families: a pointer allocated by `SCR_stracpy()` is freed by `SW_nfree()`, one allocated by
`SW_nalloc()` by `SCR_free()`. Memory allocated with `new`/`new[]` must **never** be freed by
`SW_nfree()`/`SCR_free()` (with `SCR_ALLOC_DOC == 1`, `SCR_free()` frees `ptr - sizeof(ALLOCDOC)`:
heap corruption), and vice versa. Change the allocation and **all** the frees of a group in the
same commit:

1. **Packs** (`api/objs/`, bytes): allocated by `P_create()`, `P_add()` (`SW_nrealloc`) and
   `P_alloc_get_ptr()` (`pack.cpp`), by the `K_xdr*()` functions (`*xdr_ptr` and the temporary
   `cell` / `line` copies, `k_xdr.cpp`), by `KDB::load_binary()` (the objects read from the file,
   `k_objfile.cpp`) and by `convert_obj_version()` (`k_objvers.cpp`); `P_add()` is called by
   `k_cmt`, `k_eqs`, `k_idt`, `k_lst`, `k_scl`, `k_tbl`, `k_pack.cpp`, `variables.h` and `k_lec.cpp`.
   Freed by `P_free()` and `SW_nfree()` (`k_objfile.cpp`, `k_objvers.cpp`) and by the tests
   (`P_free()` in `test_lec.cpp`, `test_equation.cpp`). Allocate them all as `new char[n]()` (also
   the `unsigned short*` of `P_create()` and the `unsigned char*` of `K_xdr*()`: allocate `char`,
   then cast), grow them with `resize_char_array()`, free them with `delete[]` on a `char*` (in
   `P_free()`). Tests: `KDBGlobalTest`, the load/save tests of `test_c_api.cpp`, `test_lec.cpp`,
   `test_equation.cpp`, `test_big_files`.
2. **`KOBJ` / `OKOBJ` tables** of `KDB::load_binary()` (`k_objfile.cpp`): `new KOBJ[n]()`,
   `new OKOBJ[n]()`, typed `delete[]` (`KDB::save_binary()` already uses `new KOBJ[]` / `delete[]`).
3. **Result of `L_cc_link_exec()`** (`double*`, `l_exec.cpp`): freed by `SW_nfree()` in
   `E_UnitRoot()` (`e_dftest.cpp`) and by `SCR_free(A)` in `test_c_api.cpp`; never freed for
   `ACAF` in `test_c_api.cpp` (3 calls). `new double[nb]()` / `delete[]`, or return a
   `std::vector<double>`.
4. **Result of `E_UnitRoot()`** (`double*`, allocated by `SCR_malloc()` in `e_dftest.cpp`, not by
   `scr4/swap`): freed by `SW_nfree()` in `edit_estimate_eqs.cpp` and by `SCR_free()` in
   `B_StatUnitRoot()` (`b_ws.cpp`); never freed in `test_c_api.cpp`. Migrate it with group 3.
5. **Charts** `APICHRT` (`k_graph.cpp`): the struct and its arrays (`SW_nalloc`), the series
   (`SW_nalloc`) and the titles (`SCR_stracpy()`, `SCR_strafcat()`, then `SCR_OemToAnsi()` in
   place) are all freed by `SW_nfree()` in `APIChartEnd()`. Move the titles to `new[]` at the same
   time (`copy_string_to_char()` on a `std::string`), and use `new APICHRT()` / `delete`.
   The `APIChart*()` functions have **no caller** in `api/`, `tests/`, `pyiode/` or `gui/`
   (`B_PrintGr` and `B_DataPrintGraph` do not use them): there is no test of this code.
6. **Import / export strings** (`api/io/`): allocated by `SCR_stracpy()` (`export.h`, `k_etsp`,
   `k_ewks`, `k_iasc`, `k_iprn`, `k_idif`, `k_ibst`), `SCR_mtov()` (`k_ibst`), `SW_nalloc()`
   (`EXP_addsep()` in `k_emain`, `k_itxt`) and `SW_nrealloc()` (`get_variable_value()` of
   `k_ecsv`, `k_edif`, `k_etsp`; `ImportCommentsBST::add_ftr()`); freed by `SW_nfree()` in
   `EXP_Ws()` (`k_emain`), `IMP_InterpretCmt()` (`k_imain`), `k_ibst`, `k_idif`, `k_ecsv`,
   `k_edif`, `k_etsp`. With `new[]` they need `copy_string_to_char()` (which returns `NULL` for
   `""`, while `SCR_stracpy("")` returns an allocated `""`) and `resize_char_array()`; replacing
   the `char**` arguments of the virtual functions of `ImportCmtFromFile` / `ExportToFile` by
   `std::string&` is simpler and removes the reallocations. Tests: `EXP_RuleExport`,
   `IMP_InterpretCmt` / `IMP_InterpretVar` tests in `test_c_api.cpp`.
7. **Local work arrays** (allocated and freed in the same function): `y` in `e_print.cpp`,
   `vector` in `k_imain.cpp`, `x` / `y` in `k_graph.cpp`, `u` / `y2` in `b_ltoh.cpp`, the
   vectors of `b_season.cpp` and `b_trend.cpp`: `new double[n]()` / `delete[]`, or better
   `std::vector<double> v(n)` (no free on the error paths). Tests: `B_WsLtoH*` in
   `test_c_api.cpp`; `b_season.cpp` / `b_trend.cpp` only through the Python doctests of
   `Variables.seasonal_adjustment()` / `trend_correction()`.
8. **`BUF_DATA`** (`api/utils/buf.cpp`): `new char[len + 10240]()` / `delete[]`
   (test of `BUF_alloc()` in `test_c_api.cpp`).

### Bugs found when replacing the calls (all fixed on 2026-12-15)

- `KDB::save_binary()` (`k_objfile.cpp`): the pack returned by `obj_to_binary()` is never freed
  (only `xdr_ptr` is): memory leak of every saved object. Free it after `K_cwrite()`.
- `ImportDIF` (`k_idif.cpp`): `DIF_smpl` is allocated with `new Sample(...)` but freed with
  `SW_nfree()` (i.e. `free()`): mismatched allocation (heap corruption with `SCR_ALLOC_DOC == 1`).
  Use `delete DIF_smpl`.
- `LTOH_cs()` (`b_ltoh.cpp`): `y2` is never freed (leak at each cubic spline conversion).
- `APIChartEnd()` (`k_graph.cpp`): the loops `for(i = 0; Chrt->title[i]; i++)` and on
  `Chrt->data[i]` rely on the arrays of `nl` entries being zero-filled: when every line of the
  table is a title or a plotted series, the `nl` entries are all used and the loops read past
  the end of the arrays. Allocate `nl + 1` entries or loop up to `Chrt->i`.
- `SW_nrealloc(p, 0, n)` with `p != NULL` leaks `p` (`get_variable_value()` when `*vec` is a
  non-null empty string): `resize_char_array()` frees it.

Other leaks fixed at the same time: the packs of `T_cell_repack()` (`k_objvers.cpp`) and of
`TableCell::to_binary()` (`k_tbl.cpp`), the cell text in `ImportObjsBST::read_numerical_value()`
(`k_ibst.cpp`), `vec` on the "No sample" return of `E_UnitRoot()`, and the results of
`L_cc_link_exec()` / `E_UnitRoot()` in `test_c_api.cpp`. `B_season()` / `B_trend()` dereferenced
the output workspace `to` at `done:` when an error occurred before it was created.

### Replacements done (2026-12-15)

The 8 ownership groups above were migrated (the user chose `std::vector` / `std::string` for local
arrays and strings, `new[]` / `delete[]` only where a raw pointer crosses an API):
- packs: `new char[n]()`, `resize_char_array()` in `P_add()`, `delete[]` in `P_free()`; the
  objects read by `KDB::load_binary()` are `std::vector<unsigned char>` buffers, and its `KOBJ` /
  `OKOBJ` tables `std::vector`s (a negative number of objects is now an error);
- `L_cc_link_exec()` and `E_UnitRoot()` return a `new double[]()` array (free it with
  `delete[]`); `L_cc_link_exec()` still returns `NULL` for 0 periods, like `SW_nalloc(0)`;
- charts: the `APICHRT` struct holds `std::vector`s and `std::string`s, stored in a
  `std::vector<std::unique_ptr<APICHRT>>` (`APIChartInit()` / `APIChartEnd()` removed);
- import / export strings: `copy_char_array()` (allocated `""` for `""`, like `SCR_stracpy`),
  `resize_char_array()` and `delete[]`; `write_pre_post()` (`k_emain.cpp`) builds a `std::string`;
  `ImportCommentsBST::read_comment()` joins its comments like `SCR_mtov()` (its `p_cmt` table is
  still allocated by `SCR_strfacpy()` and freed by `SCR_free()`);
- local arrays (`e_print`, `k_imain`, `k_graph`, `b_ltoh`, `b_season`, `b_trend`): `std::vector`;
  `IMP_InterpretVar()` still fails for a sample of 0 periods;
- `BUF_DATA`: `new char[]()` / `delete[]`;
- `SWHDL` in `KOBJ`: `unsigned long`; the `SWHDL` typedef of `cpp_api_database.pxd`, `SW_init()`,
  `SW_end()`, the `SW_*` globals and the test `Tests_SWAP` were removed;
- `SW_status()`: `get_memory_status()` (`api/utils/memory.h`, see `@memory()` above).

## `scr4/base/`: directories

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_split_dir(dir, file)` | `std::filesystem::path p(...); p.parent_path(); p.filename();` | In place: `file` = the text after the last `'/'` or `'\'` (the whole text if there is none), `dir` = the text before it, passed to `SCR_dir_std()`: spaces removed at both ends, trailing separator removed except for a root (`"/"`, `"c:\"`). No separator: `dir` = `""`. Internal buffer of 1024 chars. No longer used outside `scr4/` (its last caller, `B_IodeIniFile()`, was moved to `archives/iode_ini/`). |
| `SCR_fullpath(in, out)` | `full_path(name)` (utils.h) | Absolute path, with `"."` and `".."` removed lexically and repeated separators merged. On Windows (`DOS` is defined): the drive letter is written in **lowercase** (`"c:\..."`), the separator is `'\'`, a UNC path (`"\\server\..."`) is returned unchanged, and a component starting with `".."` (e.g. `"..x"`) is treated as `".."`. `std::filesystem::absolute(path).lexically_normal()` gives the same path except for these points (it keeps the case of the drive letter). `full_path()` gives the same result as `SCR_fullpath` (tested in `UtilsTest.fullPath`; compared with scr4 on 38416 inputs on 2026-12-14, no difference) and returns `""` where scr4 returned `NULL` (current directory of the drive not readable), except: `""` for a drive that is not a letter or does not exist (scr4 called `_getdcwd()` with it, which **fails an assertion of the debug C runtime**); on Linux no limit on the length of the current directory (scr4: 78-char buffer). Its caller `KDB::load_binary()` (`api/objs/k_objfile.cpp`) keeps the name unchanged if the result is empty. |
| `SCR_getcwd(...)` | `std::filesystem::current_path()` | |

**No function defined in `scr4/base/*.c` is used outside the `scr4/` folder** (in `api/`,
`tests/`, `pyiode/` or `gui/`): no directory function, no `SCR_stat*`, no socket client
`WSock*` of `s_wsockc.c`, no macro or type of `s_dir.h` (`SCR_FTYPE_*`, `DIR_SEPAR`, `SCRSTAT`,
`SCRDIR`...) and no global of `s_vars.c` (checked on 2026-12-14). `legacy/a2m/` uses none of
them either. The folder is marked by the file `scr4/base/scr4_only` (see the general rule 8).

Replacements done (2026-12-14):
- `KDB::load_binary()` (`api/objs/k_objfile.cpp`): `SCR_fullpath(file, fullpath)` becomes
  `full_path(file)` (name kept unchanged if the result is empty, as before for `NULL`);
- the 5 globals of `s_vars.c`: see the table below;
- the unused includes `scr4/base/s_prodir.h` (`k_objfile.cpp`, `b_rep_fns.cpp`) and
  `scr4/base/s_dir.h` (`api/objs/k_kdb.cpp`) were removed.

### Globals of `scr4/base/s_vars.c`

`s_vars.c` defines about 200 globals of the scr4 screen library (declared in `scr4/scr4.h`).
The 5 that were used in `api/` were replaced by their constant value (2026-12-14: `RP_message()`
uses `constexpr int max_length = 80 - 20;`, `save_csv()` uses `(char*) ","` and `(char*) "."`
without writing into the literals, `sub_simulate()` uses `ovtime = 0`, and the line
`SCR_APP_ABORT = ACT_APPL_QUIT;` was removed from `RP_quitode()`). They were **never modified** by IODE: no code of `scr4/`, `api/`, `pyiode/` or
`gui/` writes to them (except the write-only `SCR_APP_ABORT`), so they always have their
initial value.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_PAGE_SIZE[1]` | `80` | `int SCR_PAGE_SIZE[2] = {25, 80}` (lines, columns of the scr4 text screen). Only use: `RP_message()` (`$show`, `api/report/engine/b_rep_cmds.cpp`) truncates the message to `SCR_PAGE_SIZE[1] - 20` = **60** chars: replace by a named constant (e.g. `constexpr int max_length = 60;`). |
| `SCR_sLIST` | `','` | List separator (`char SCR_sLIST = ','`). Only use: `KDBVariables::save_csv()` (`api/ascii/k_ccvar.cpp`), default cell separator when `CSV_SEP` is not set. |
| `SCR_sDECIMAL` | `'.'` | Decimal separator (`char SCR_sDECIMAL = '.'`). Only use: `KDBVariables::save_csv()`, default decimal separator when `CSV_DEC` is not set. |
| `SCR_vtime` | `0` | `int SCR_vtime` (no initialiser: 0). Only use: `CSimulation::sub_simulate()` (`api/simulation/k_sim_main.cpp`, with its own `extern "C" int SCR_vtime;`) saves it in `ovtime` to restore the keyboard check interval with `ktermvkey(ovtime)`: replace by `int ovtime = 0;` (`ktermvkey_super` is not set by the Python binding or the GUI, so `ktermvkey()` does nothing anyway). |
| `SCR_APP_ABORT = ACT_APPL_QUIT` | nothing (remove the line) | Only use: `RP_quitode()` (`$quitode`, `b_rep_cmds.cpp`), just before `ODE_end(1); exit(0);`. Nothing reads `SCR_APP_ABORT` in `scr4/`, `api/` or `pyiode/`: the write has no effect. `ACT_APPL_QUIT` (9041) is a macro of `scr4/scr4.h`. |

**Bug in `KDBVariables::save_csv()`**: the defaults are set with `sep = ","; sep[0] = SCR_sLIST;`
and `dec = "."; dec[0] = SCR_sDECIMAL;` (`sep` and `dec` are `char*`): this **writes into a
string literal**, which is undefined behaviour (MSVC accepts `char* sep = ","` only because of
`/Zc:strictStrings-`, GCC only warns; the write crashes if the literal is in read-only memory). Since `SCR_sLIST` and
`SCR_sDECIMAL` never change, replace them by `sep = (char*) ",";` and `dec = (char*) ".";` (or
better, `std::string` / `const char*` variables), without writing into the literal. Fixed on
2026-12-14 (`sep = (char*) ",";`, `dec = (char*) ".";`).

## `scr4/date/`: dates

**No function defined in `scr4/date/*.c` is used outside the `scr4/` folder** (in `api/`,
`tests/`, `pyiode/` or `gui/`), nor its globals `SCR_DATE_FMT`, `SCR_TIME_FMT` and
`SCR_Y2K_PIVOT`. The folder is marked by the file `scr4/date/scr4_only` (see the general
rule 8). The last calls were replaced by the helpers of utils.h listed below.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_current_date()`, `_SCR_current_date()` | `current_date_to_long()` (utils.h) | Current **local** date as a `long` `YYYYMMDD` (e.g. `20261125`), 0 if the local date cannot be computed (same as scr4). Uses `std::time` + `localtime_s`/`localtime_r` (thread-safe). Do not use `std::chrono::floor<days>(system_clock::now())`: it gives the **UTC** date (different from the local date around midnight). |
| `SCR_long_to_fdate(date, str, fmt)` | `long_to_date(date, fmt)` (utils.h) | `date` is a `long` `YYYYMMDD`. Returns a `std::string` instead of filling `str`. `fmt` defaults to `"DD/MM/YYYY"` (scr4: `fmt == NULL`). Same results as `SCR_long_to_fdate` for strictly positive dates (tested in `UtilsTest.longToDate`). **Throws `std::invalid_argument` if `date <= 0`** (scr4 formats them as `"00/00/0000"` or with `'-'` signs): check how the caller handles an empty or invalid date before replacing a call. |

Format rules of `SCR_long_to_fdate` / `long_to_date`:
- only `Y`, `M` and `D` (upper or lower case) are interpreted, **anywhere in `fmt`**: every
  such letter is a date letter, even inside a word (`"Date: dd"` gives `"3ate: 1d"`);
- `n` Y's give the last `n` digits of the year (formatted on 4 digits); Y's beyond the 4th are
  kept as is: `"yy"` -> `"90"`, `"YYYYY"` -> `"1990Y"`;
- the first 2 M's (D's) are replaced by the 2 digits of the month (day); the next ones are
  kept as is;
- the example in the scr4 comment is wrong: `SCR_long_to_fdate(19901231L, buf, "mm-dd-yy")`
  gives `"12-31-90"`, not `"12/31/90"`.

`SCR_long_to_fdate(SCR_current_date(), buf, fmt)` becomes `long_to_date(current_date_to_long(), fmt)`.
Note that if `current_date_to_long()` fails, it returns 0 and `long_to_date()` then **throws** (scr4
printed `"00/00/0000"`).

The last calls, `SCR_current_time` and `SCR_long_to_ftime` (`api/report/engine/b_rep_fns.cpp`,
`RPF_time()`), `SCR_fdate_to_long` (`api/objs/equations.h`, `CEquation::set_date()`) and
`DT_week_number` (`api/gsample/c_cc.cpp`, 2 calls with `current_date_to_long()`), were replaced
by the helpers below (checked on 2026-12-14 against scr4: 57459 inputs for `date_to_long`,
220121 for `long_to_time`, every day from 1900 to 2099 for `week_number`, no difference).
`legacy/a2m/` uses no function of `scr4/date/`.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `SCR_current_time()`, `_SCR_current_time()` | `current_time_to_long()` (utils.h) | Current **local** time as a `long` `HHMMSS` (e.g. `143005`), 0 if the local time cannot be computed. Uses `std::time` + `localtime_s`/`localtime_r` (thread-safe), like `current_date_to_long()` (tested in `UtilsTest.currentTime`). |
| `SCR_long_to_ftime(time, str, fmt)` | `long_to_time(time, fmt)` (utils.h) | `time` is a `long` `HHMMSS`. Returns a `std::string` of the length of `fmt` instead of filling `str`. `fmt` defaults to `"HH:MM"` (scr4: `fmt == NULL`); `RPF_time()` passes `"hh:mm:ss"` by default. Same results as `SCR_long_to_ftime` for `time >= 0` (tested in `UtilsTest.longToTime`). **Throws `std::invalid_argument` if `time < 0`** (scr4 formats it with `'-'` signs). |
| `SCR_fdate_to_long(str, fmt)` | `date_to_long(str, fmt[, current_date])` (utils.h) | Returns the date as a `long` `YYYYMMDD`, 0 for an empty or invalid `str`. The missing parts come from `current_date` (default: `current_date_to_long()`), see the rules below. Same results as `SCR_fdate_to_long` (tested in `UtilsTest.dateToLong`), except: no buffer overflow when `fmt` has more than 9 Y's or more than 4 M's or D's; **throws `std::invalid_argument`** if the month must be taken from an invalid `current_date` (scr4 reads out of an array). `SCR_Y2K_PIVOT` is the constant 75 (the scr4 global is never changed in IODE). |
| `DT_week_number(date)` | `week_number(date)` (utils.h) | `date` is a `long` `YYYYMMDD`. **Not exactly ISO-8601**: see the rules below. `std::strftime("%V")` (ISO week) and `"%W"` give other results at the start and the end of the year. Same results as `DT_week_number` from 1900 to 2099 (tested in `UtilsTest.weekNumber`); after 2099 `DT_week_number` is wrong (it counts 2100 as a leap year: 2100-01-03 gives 1 instead of 0), before 1900 it has no valid result (its weekday is out of range and the result is not initialised). `week_number` **throws `std::invalid_argument`** for a month not in 1..12 or a day not in 1..31. |

Rules of `SCR_fdate_to_long` / `date_to_long` (`scr4/date/s_dtchkd.c`; the block `#ifdef SCRW32`
is never compiled: `SCRW32` is not defined for IODE):
- 0 if `str` is empty or if `str` and `fmt` do not have the same length;
- only `Y`, `M` and `D` (upper or lower case) of `fmt` are interpreted, **anywhere in `fmt`**:
  the chars of `str` at the positions of the Y's (M's, D's), put end to end, give the year
  (month, day), converted like `atol()` (leading spaces and a sign accepted, stops at the first
  non digit: `"1a"` -> 1). `"Date: 18"` with `"Date: dd"` gives 0: the `D` of `Date` is a day
  letter;
- 0 if the year, the month and the day are all 0 (`"00-00-0000"`, `"ab-cd-efgh"`);
- year: a year on exactly 2 chars is in 2000-2074 if < 75 (`SCR_Y2K_PIVOT`), in 1975-1999
  otherwise. If it is 0 or negative (or there is no Y): **2000** if it has less than 4 chars
  (`"15"`, `"dd"` -> `20001215` on 2026-12-14), the current year otherwise;
- month: > 12 becomes 12; 0 or negative (or no M): the current month;
- day: 0 or negative: the current day, or 1 if there is no D in `fmt` (`"06/2024"`,
  `"mm/yyyy"` -> `20240601`);
- the day is then limited to the number of days of the month (`"31-02-2023"` -> `20230228`).

Rules of `DT_week_number` / `week_number` (`scr4/date/s_dt.c`):
- `jday` = day of the year (1 = 1 January), `wday1` = weekday of 1 January (1 = Monday ...
  7 = Sunday);
- if 1 January is a Monday to Thursday, it is in week 1: `week = (jday + wday1 - 2) / 7 + 1`;
- if 1 January is a Friday to Sunday, the first days of the year are in **week 0** (ISO-8601:
  week 52 or 53 of the previous year): `week = (jday + wday1 - 2) / 7`;
- the last days of December can be in **week 53** where ISO-8601 gives week 1 of the next year
  (the comment of the scr4 source says "-> à corriger"). The callers of `api/gsample/c_cc.cpp`
  handle week 0 themselves (previous year, or week 53).

Replacements done (2026-12-14):
- `RPF_time()`: `SCR_long_to_ftime(SCR_current_time(), res.data(), fmt.data())` becomes
  `long_to_time(current_time_to_long(), fmt)`;
- `CEquation::set_date()`: `SCR_fdate_to_long(to_char_array(date), to_char_array(date_format))`
  becomes `date_to_long(date, date_format)`;
- `c_cc.cpp`: `DT_week_number(current_date_to_long())` becomes `week_number(current_date_to_long())`
  (it throws if `current_date_to_long()` failed and returned 0).

## `scr4/wsys/` (moved to `archives/scr4/wsys/`): Windows system (OS version, printing, temporary files)

The folder is no longer part of the build: its last user was the A2M engine `legacy/a2m/`, which
has now its own class `A2MPRINTER` (`legacy/a2m/s_a2mprt.cpp`) instead of the printing functions
`Wpr*`. `s_prowin.h` is no longer included by `scr4/scr4w.h`. Only `WscrGetMS()` was still used
inside `scr4/` (by `scr4/strs/s_debug.c`): its file `s_wgetms.c` moved to `scr4/strs/`. The
table below is kept to read old code.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `WscrGetOSVersion(NULL) == 2` | `true` (keep only the `== 2` branch) | Returns the platform ID of `GetVersionEx()`: 0 = Win32s, 1 = Windows 95/98/ME, 2 = Windows NT family (NT, 2000, XP and every later version), 3 = unknown, -1 if `GetVersionEx()` fails. IODE only runs on NT-family Windows (checked on Windows 11: platform ID 2), so the test is always true and the `else` branch is dead code. `GetVersionEx()` is deprecated: do not call it in new code. With a non-`NULL` argument, scr4 also writes the version text (e.g. `"WinNT 6.2.9200"`) into a 256-char buffer: no caller uses it. |

## `scr4/odbc/` (moved to `archives/scr4/odbc/`): ODBC access (report functions `@Sql...()`)

The scr4 ODBC functions are no longer part of the build: no file of `api/`, `tests/`,
`pyiode/`, `gui/` or of the other sub-folders of `scr4/` used them, nor the types `ODSN`, `OCSR`,
`OTBL`, `OCOL` and the global `OHenv` of `s_odbc.h` (the unused declaration of `ODebugDetail`
was removed from `scr4/scr4.h`). The table below is kept to read old code.

The last calls (`OInit`, `OOpenDSN`, `OCloseDSN`, `OQuery`, `ONext`, `OGetCol`, `OFreeOCSR`,
and `OSql` in a comment) were in `api/report/undoc/b_sql.cpp`, in the `#else` branch of
`#if defined(UNIX) || defined(_MSC_VER)`, written for the old Embarcadero 32-bit compiler. That
branch was never compiled (MSVC defines `_MSC_VER`, the Linux build defines `UNIX` in the root
`CMakeLists.txt`) and was deleted. The report functions `@SqlOpen()`, `@SqlQuery()`,
`@SqlNext()`, `@SqlRecord()`, `@SqlField()`, `@SqlNbFlds()` (`RPS_*` in `b_sql.cpp`, registered
in `api/report/engine/b_rep_syntax.cpp`) are stubs that return `"0"`, and `@SqlClose()`
returns `"1"`: IODE has no working ODBC access.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `OInit()`, `OOpenDSN(dsn, user, pwd)`, `OCloseDSN(odsn)` | none | There is no std equivalent of ODBC: a working `@Sql...()` would need a new implementation on the ODBC C API (`sql.h`, `sqlext.h`, `odbc32.lib` on Windows, unixODBC on Linux). Ask the user before writing one. |
| `OQuery(odsn, sql)`, `ONext(ocsr)`, `OGetCol(ocsr, i)`, `OFreeOCSR(ocsr)` | none | Same as above. `ONext()` returned 0 when a record was read. `OGetCol()` returned a pointer into the bound record, formatted according to its SQL C type (see the deleted `RPS_GetFld()` in the git history of `b_sql.cpp`). |
| `OSql(odsn, sql)` | none | Only used in a commented-out `RPS_Sql()`. The stub `RPS_Sql()` is not registered in `b_rep_syntax.cpp`. |

## `scr4/lst/`: dynamic arrays of elements (`LST`)

**No function defined in `scr4/lst/*.c` is used outside the `scr4/` folder** (in `api/`,
`tests/`, `pyiode/` or `gui/`), nor the type `LST` and the global `LST_NO_TABS` of
`scr4/lst/s_lst.h`. The folder is marked by the file `scr4/lst/scr4_only` (see the general
rule 8). Inside `scr4/`, `LST` is used by the swap allocator (`SW_ITEMS`, `SW_FREES` in
`scr4/swap/`) and by the `MMT_*` functions. In the comments of `api/`, "LST" means the IODE
lists (`KDBLists`), not this type.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `LST* LST_create(tbl_size, el_size)`, `LST_free(lst)` | `std::vector<T>` (destructor) | An `LST` is an array of `nb_els` elements of `el_size` bytes, stored in blocks of `tbl_size` elements. |
| `LST_add_1`, `LST_add(lst, after, n)`, `LST_del(lst, from, n)`, `LST_move(lst, from, after, n)` | `vec.push_back()`, `vec.insert()`, `vec.erase()`, `std::rotate()` | |
| `LST_get(lst, n)`, `LST_set(lst, n, ptr)`, `LST_nb(lst)` | `vec[n]` / `vec.at(n)`, `vec[n] = value`, `vec.size()` | |
| `LST_vtol(vec, seps)` | `split_multi(str, seps)` (utils.h), then on each element: tabs expanded, trailing chars `<= ' '` removed | **Keeps the empty elements** (stored as `NULL`, i.e. `""`): `"A,,B,"` -> `{"A", "", "B", ""}`, `""` -> `{""}`. Do **not** use `split_skip_empty()` (that is `SCR_vtoms`). Each element: a tab is replaced by spaces up to the next multiple of 8 columns, then `SCR_strip()` (trailing chars `<= ' '`). |
| `LST_ltov(lst, seps)` | `join(vec, seps)` (utils.h) | `seps` (several chars) is inserted between the elements; `NULL` elements count as `""`. `NULL` list -> `""`. |
| `LST_read_file(filename)` | `std::ifstream` + `std::getline` | Same rules as `LST_vtol()` with the separators `'\n'` and `'\f'`: one element per line, tabs expanded, trailing chars `<= ' '` removed (so a `'\r'` too). A final newline gives a last empty element. Returns `NULL` if the file cannot be opened. |
| `LST_save_file(filename, lst)`, `LST_fwrite(fd, str)` | `std::ofstream` + `<<` | One line per element (`'\n'`). Unless `LST_NO_TABS` is set, the **leading** spaces are compressed into tabs at multiples of 8 columns (inverse of the tab expansion of `LST_read_file()`). Returns -1 if the file name is empty, the list is empty or the file cannot be created. |

## `scr4/isc/`: file wrappers `ISC_*`

`scr4/isc/s_iode.c` holds the simplified IODE versions of the scr4 `ISC_*` file functions
(declared in `scr4/strs/s_isc.h`): thin wrappers around the C library.

**No function defined in `scr4/isc/*.c` is used outside the `scr4/` folder** (in `api/`,
`tests/`, `pyiode/` or `gui/`). They are only called by
`scr4/strs/s_copy.c`. The folder is marked by the file `scr4/isc/scr4_only` (see the general
rule 8).

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `ISC_fopen(name, mode)`, `ISC_fclose(fd)` | `std::ifstream` / `std::ofstream` (destructor), or `fopen` / `fclose` | Same as `fopen` / `fclose`. |
| `ISC_getc(fd)`, `ISC_putc(ch, fd)`, `ISC_fwrite(buf, lg, nb, fd)` | `stream.get()`, `stream.put(ch)`, `stream.write(buf, lg * nb)` | Same as `getc` / `putc` / `fwrite`. |
| `ISC_read_line(fd, buf, lg)` | `std::getline(stream, line)` | Calls `SCR_read_line()` (`scr4/strs/s_strdln.c`): read its source for the end-of-line and length rules before replacing a call. |
| `ISC_unlink(name)` | `std::filesystem::remove(name)` | `unlink` (GCC) / `_unlink` (MSVC). `remove()` throws on error: use the `std::error_code` overload to keep the return code behaviour. |
| `ISC_rename(old, new)` | `std::filesystem::rename(old, new)` | Same as `rename`. Throws on error: use the `std::error_code` overload. Unlike C `rename` on Windows, `std::filesystem::rename` replaces an existing target file. |

## `scr4/cpp/` (moved to `archives/scr4/cpp/`): preprocessor reader (`CPPFILE`, `Cpp*`)

The folder is no longer part of the build: its last user was the A2M engine `legacy/a2m/`, which
has now its own class `A2MREADER` (`legacy/a2m/s_a2mcpp.cpp`, same results, with the macros and
the directive characters as members instead of globals). (`CppDatabase` in `pyiode/` is a Cython
alias of the C++ class `KDB`, not the type `CPPFILE`.)

`scr4/cpp` was a small preprocessor reader: `CppOpen()` opened a file, the standard input or a
string, and the `Cpp*` functions (`CppGetc`, `CppUngetc`, `CppSkipSpaces`, `CppRecord`...) read
it while handling the `#include` and `#define` directives (special chars `CPP_DIRCH`,
`CPP_DEFCH`, `CPP_EOLCH`).

To read text with `#include` / `#define` handling in `api/`, use `Tokenizer`
([api/utils/tokenizer.h](../../../api/utils/tokenizer.h)), see [`scr4/yy/`](#scr4yy-moved-to-archivesscr4yy-yy-lexer)
below.

## `scr4/ini/` (moved to `archives/scr4/ini/`): `.ini` files

The folder is no longer part of the build: its last users were the `A2m*ReadIni()` functions of
`legacy/a2m/`, which were removed (nothing called them, or the file `swf.ini` is no longer read).
`scr4/scr4.h` no longer includes `s_ini.h`. The rules below are kept to read old code.

**The `iode.ini` file is no longer used by IODE**: the Qt GUI (`gui/`) saves its settings with
`QSettings`, and the print settings (A2M globals) are set to their default values by
`W_InitParms()` (`api/write/w_wrt.cpp`) when a print destination is selected. Do not add new
code reading or writing `.ini` files in `api/`.

The last calls (`IniReadTxtParm`, `IniReadNumParm`, `IniReadYNParm`, `IniWriteParm`) were in
`api/b_iodeini.cpp`. They were first replaced by the C++ functions `ini_read_text_parm()`,
`ini_read_num_parm()`, `ini_read_yn_parm()` and `ini_write_parm()`, which reproduce the rules
below, quirks included (checked by a comparison test running both versions on the same files).
Then `api/b_iodeini.cpp` and `api/b_iodeini.h` were **moved to `archives/iode_ini/`** (not
compiled), with:
- the C++ functions above and the wrappers `B_IodeIniFile()`, `B_IniReadText/Char/Num/YN()`,
  `B_IniWriteText/Char/Num/YN()` (file `iode.ini` next to the executable, global `ODE_INIFILE`);
- the functions `B_A2mGet/Save{Gnl,Rtf,Html,Mif,Gdi,GIF,Csv,All}Parms()`, which read and wrote
  the print settings (sections `A2MGNL`, `A2MRTF`, `A2MHTML`, `A2MMIF`, `A2MGDI`); their default
  values are now set directly in `W_InitParms()`;
- their tests, in `archives/iode_ini/test_iode_ini.cpp` (`IodeIniTest.readParm`,
  `IodeIniTest.writeParm`).

The stub `A2mGIF_HTML()` moved to `api/b_a2mini.cpp`, then to `legacy/a2m/s_a2mhtm.cpp` (its only caller), so that the target `legacy_a2m` does not depend on `iode_c_api`.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `IniReadTxtParm(file, section, parm, val, lg)` | `ini_read_text_parm(file, section, parm, value, lg)` (`std::string& value`), archived | Returns 0 and copies the value into `val` (at most `lg` chars), -1 if not found: `val` = `""` if the section is found but not the parameter, **`val` unchanged** if the file cannot be opened or the section is not found. |
| `IniReadNumParm(file, section, parm, &num)` | `ini_read_num_parm(file, section, parm, num)` (`int& num`), archived | Value read in a 30-char buffer, converted by `atoi()` (0 if not a number, no error). -1 if not found (`num` unchanged). |
| `IniReadYNParm(file, section, parm)` | `ini_read_yn_parm(file, section, parm)`, archived | 1 if the value (max 255 chars), without its `' '` chars, starts with `'y'`, `'j'`, `'1'` or `'o'` (upper or lower case: yes, ja, 1, oui), 0 otherwise, -1 if not found. |
| `IniWriteParm(file, section, parm, val)` | `ini_write_parm(file, section, parm, value)`, archived | Returns 0, or -1 if the file cannot be renamed, read or created. |
| `IniOpen`, `IniOpenSection`, `IniRead`, `IniUnRead`, `IniClose`, `IniReadSection`, `IniReadCurSection`, `IniReadAllSections`, `IniReadRealParm`, `IniError` | none (never used outside scr4) | |

If `.ini` files are ever needed again, start from `archives/iode_ini/b_iodeini.cpp` (rules
below), or use an existing format and library; ask the user first.

Rules for reading (`IniReadTxtParm`, via `IniOpenSection(file, section, 1, 0)` and `IniRead()`):
- each line is read (at most 4094 chars kept, `SCR_read_line(fd, buf, 4095)`), its leading
  spaces (`SCR_is_space`) and trailing chars `<= ' '` removed; empty lines and lines starting
  with `';'` are skipped;
- a line `[name]` starts a section; its name is **uppercased** and compared with `section` on
  the length of `section` only (`memcmp`): `section` must be given in uppercase, and `"A2M"`
  also matches a section `[A2MGNL]` (the first matching section is used);
- in that section (up to the next section), a line `name=value` is a parameter: `name` is
  uppercased, its trailing spaces removed, and compared with `parm` (`strcmp`: `parm` must be
  given in uppercase); the value is the text after the first `'='`, **its leading spaces kept**.

Rules for writing (`IniWriteParm`):
- the file is first renamed to the same name with the extension `.old` (an existing `.old` file
  is deleted), then rewritten line by line: **the `.old` file stays on disk**, and if the file
  does not exist, the rename fails and the function returns -1 (it cannot create a new file);
- the section and the parameter names are compared **case-insensitively** (`SCR_cstrcmp`,
  CP850 included), unlike for reading;
- the parameter name of a line is the text before `'='` (line trimmed), **its trailing spaces
  kept**: `"ESC =x"` is not the parameter `ESC` when writing (but it is when reading);
- the first line of the parameter in the section is replaced by `parm=val` (as given); if the
  parameter is not in the section, `parm=val` is added at the end of the section; if the
  section does not exist, `"\n[section]\nparm=val"` is added at the end of the file;
- a repeated section: when `parm=val` was added at the end of the first one, the next section
  line is copied **without being checked** (the scr4 `sprintf` overwrote the line buffer); when
  the parameter was replaced in the first one, the next one is checked again and `parm=val` is
  written a second time (replaced, or added at the end of that section);
- lines are read with `ISC_read_line(fd, buf, 510)`: lines longer than 509 chars are
  **truncated** in the rewritten file.

## `scr4/gzip/`: zlib compression

`scr4/gzip` is a copy of the zlib library, **version 1.1.2** (1998, `ZLIB_VERSION` in
`scr4/gzip/s_gzlib.h`: `compress2`, `uncompress`, `gz*`, files `s_gz*.c`), plus the scr4 wrappers
of `scr4/gzip/s_gzip.c` (`GzipEncodeStr`, `GzipDecodeStr`, `GzipDecodeStrNA`, and the file
functions `GzipCreate`, `GzipOpen`, `GzipRead`, `GzipWrite`...). The last calls, `GzipEncodeStr`
(1 call) and `GzipDecodeStr` (3 calls) in `api/objs/k_objfile.cpp`, which write (`K_cwrite()`)
and read (`KDB::load_binary()`) the compressed IODE binary files (`KDB::save(filename,
compress=true)`, `K_LZH = 2`), were replaced by `compress_buffer()` and `uncompress_buffer()`
(2026-12-15, see below). No other function, macro or type of `scr4/gzip` is used in `api/`,
`tests/`, `pyiode/` or `gui/`; `legacy/a2m/` uses none of them. The zlib functions needed
by these helpers are compiled from a copy of zlib in `legacy/zlib` (see below), so **no
function defined in `scr4/gzip/*.c` is used outside `scr4/` any more**: the folder is marked by
the file `scr4/gzip/scr4_only` (see the general rule 8). (`compress` in
`api/` and `pyiode/` is the parameter of `KDB::save()`, not the zlib function.)

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `GzipEncodeStr(in, inlen, &out, &outlen)` | `compress_buffer(data, len)` (utils.h), returns a `std::vector<unsigned char>` | Output = `inlen` stored on **`sizeof(long)` bytes** (4 on Windows, 8 on 64-bit Linux), followed by the zlib stream of `compress2(..., SCR_GZIP_LEVEL)` (`SCR_GZIP_LEVEL` = 8, `scr4/base/s_vars.c`, never modified: default value of the argument `level`). scr4 allocates the buffer with `SCR_malloc` (free it with `SCR_free`), of size `14 + inlen * 1.1`. On error scr4 returns the zlib code, `out` = `NULL`, `outlen` = 0; `compress_buffer()` **throws** `std::runtime_error` (and `std::invalid_argument` for a null buffer with `len > 0`, or `len > LONG_MAX`). Same bytes as `GzipEncodeStr` (tested in `UtilsTest.compressBuffer`). |
| `GzipDecodeStr(in, inlen, &out, &outlen)` | `uncompress_buffer(data, len)` (utils.h), returns a `std::vector<unsigned char>` | Reads the original length in the first `sizeof(long)` bytes, allocates `out` with `SCR_malloc`, and uncompresses the rest (`inlen - sizeof(long)` bytes); the result length is the number of bytes actually uncompressed. On error scr4 returns the zlib code, frees `out` but **does not set it to `NULL`**, `outlen` = 0. `uncompress_buffer()` **throws** `std::runtime_error` on a zlib error (corrupted or truncated stream, length in the header too small), and `std::invalid_argument` if the buffer is shorter than the header or if the length in the header is negative (scr4 read out of the buffer or asked for a huge allocation). Same results as `GzipDecodeStr` (tested in `UtilsTest.compressBuffer`). |

`compress_buffer()` and `uncompress_buffer()` call the zlib functions `compress2()` and
`uncompress()` directly: utils.h declares them as `extern "C"` (the zlib header `s_gzlib.h` is
not included by any C++ file: it defines many macros, `Byte`, `uInt`, `OF`, `FAR`...). They were
compared with `GzipEncodeStr` / `GzipDecodeStr` on 2026-12-15 on 404 buffers (empty, `"A"`,
text, binary data with `'\0'`, random bytes, up to ~200 KB): same compressed bytes, same
uncompressed data.

These 2 functions are compiled from **`legacy/zlib/`**, a copy of the files of `scr4/gzip`
they need (zlib 1.1.2: `s_gzlib.h`, `s_gzconf.h`, `s_gzutil.*`, `s_gzcmpr.c`, `s_gzucmp.c`,
`s_gzadlr.c`, the deflate files `s_gzdefl.*`, `s_gztree.*` and the inflate files `s_gzin*`), built
as the static library `legacy_zlib` (folder `legacy/zlib/` at the root of the repository), linked
to `iode_c_api` (same compile options as `scr4/`, see `legacy/zlib/CMakeLists.txt`). The file names are the scr4 ones; the only change
is that `s_gzconf.h` no longer includes `scr4.h` / `scr4w.h` (zlib uses nothing of scr4). Not
copied: `s_gzip.c` (the scr4 wrappers `Gzip*`), `s_gzio.c` (the `gz*` file functions) and
`s_gzcrc.c` (`crc32()`, only used by `s_gzio.c`). Since nothing of `api/` uses `scr4/gzip` any
more, the linker takes these symbols from `legacy_zlib` and never pulls the objects of
`scr4/gzip` from `iode_scr4`: no duplicate symbols (checked by building `test_debug_c_api` with
`scr4/gzip` removed from `scr4/CMakeLists.txt`: it links and the compression tests pass).

The format must not change: the existing IODE files contain it. The header size follows
`sizeof(long)`, like the lengths `OSIZE` (`typedef long OSIZE`, `api/constants.h`) of the same
files, whose size differs between Windows and 64-bit Linux (the tests read other data files on
Linux: `tests/data/linux_*`).

Replacements done in `api/objs/k_objfile.cpp` (2026-12-15). The callers ignored the return
codes of the scr4 functions, which hid two bugs, fixed at the same time:
- `GzipDecodeStr()` (3 calls in `KDB::load_binary()`): on a corrupted compressed block, `aptr`
  was freed but not set to `NULL` and `len` = 0; the caller then did `memcpy(..., aptr, 0)` and
  `SCR_free(aptr)`: a **double free**. The new static function `K_read_compressed()` reads a
  compressed block and calls `uncompress_buffer()`; on an error (exception), `load_binary()` fails
  like for the other read errors (warning with the reason, `return false`). The size of the
  uncompressed names table is now checked (`nb_objs * sizeof(KOBJ)`) before it is copied;
- `GzipEncodeStr()` (`K_cwrite()`): on a zlib error (only when out of memory), `cptr` = `NULL` and
  `clen` = 0: `K_cwrite()` then wrote a block length 0 and no data (a corrupted file). It now
  returns -1, and `KDB::save_binary()` reports the error.

A third bug was found in `KDB::load_binary(filename, objs)` (load only the objects of `objs`):
in the loop reading the selected objects, the line `if(len < 0) len = -len + sizeof(OSIZE);`
(copied from the loop that skips the other objects) made the compressed branch dead code, so a
compressed object was read as an uncompressed one. Fixed (the line was removed) and tested in
`KDBGlobalTest.LoadBinaryCompressedSubset` (comments, equations and variables saved compressed,
then 3 objects reloaded), which failed before the fix. No caller of `api/` uses this argument.

Saving and reloading whole compressed files is tested by `LegacyAPITest.Tests_B_WsSaveCmp`
(`tests/test_c_api/test_c_api.cpp`, the 7 types) and by the Python test
`test_workspace_save_compressed` (`pyiode/iode/tests/test_iode.py`).

zlib 1.1.2 has known security issues in its decompressor (e.g. the double free CVE-2002-0059,
fixed in 1.1.4): reading an untrusted compressed IODE file goes through this old code (now in
`legacy/zlib`). Replacing it with a current zlib (system library, vcpkg/conda, or CMake `FetchContent`) is a build change:
ask the user first. A newer zlib reads the same streams, but may write **different compressed
bytes** (same uncompressed data): tests must not compare compressed files byte by byte.

## `scr4/dde/` (moved to `archives/scr4/dde/`): DDE client (Excel, DataStream)

The scr4 DDE client and server are no longer part of the build (their prototypes were removed
from `s_prowin.h`, now in `archives/scr4/wsys/`). The table below is kept to read old code.

`s_wddecl.c` wraps the Windows DDEML API (`DdeInitialize`, `DdeConnect`,
`DdeClientTransaction` with the format `CF_TEXT`); compiled only on Windows (`SCRW32` /
`DOSW32`), otherwise the functions return 0 / `NULL`. **No longer used** in `api/`, `tests/`
or `pyiode/`: the report commands `$Excel*`, `$DDEGet` and `$DSImportDb` (now in
`api/report/undoc/b_excel.cpp` and `api/report/undoc/b_data_stream.cpp`) and the report line
expansion `{=Sheet!R1C1}` (`RP_eval()`) only print a warning (`kwarning`) since DDE is no longer
maintained. Users are directed to the Python package (xlwings or pandas) to exchange data with Excel.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `HCONV WscrDdeConnect(service, topic)`, `WscrDdeEnd(hConv)` | DDEML `DdeInitialize` + `DdeConnect`, `DdeDisconnect` + `DdeUninitialize` | One global DDEML instance (`idInst`), created by `WscrDdeConnect()` and destroyed by `WscrDdeEnd()`: only one conversation at a time. If the first `DdeConnect` fails, it **starts a program** with `WinExec()` (the value of the environment variable `AEROWINWORD`, or `service` itself) and tries once more. Returns `NULL` if not connected. |
| `WscrDdeSetItem(hConv, item, text)` | `DdeClientTransaction(..., CF_TEXT, XTYP_POKE, ...)` | Sends `text` (with its final `'\0'`) to `item`, retried while the transaction times out (`WDDE_NB_TRIES`). Returns -1 if an argument is `NULL`, **0 otherwise, even if the transaction failed**. |
| `WscrDdeGet(service, topic, item)` | connect + `XTYP_REQUEST` + disconnect | Returns the text allocated with `SCR_malloc` (free it with `SCR_free`), `NULL` on error or timeout. Texts are in the ANSI code page of Windows (`CF_TEXT`), not CP850: see the `SCR_OemToAnsi` / `SCR_AnsiToOem` calls of the callers. |
| `WscrDdeSet(service, topic, item, text)` | connect + `XTYP_POKE` + disconnect | **Always returns 0**, even if the connection fails (the comment of the scr4 source says -1 on error: it is wrong). |
| `WscrDdeExecute(service, topic, cmd)` | connect + `XTYP_EXECUTE` + disconnect | Used to send commands to Excel (`"Excel"`, `"System"`). Returns -1 if the connection fails, **0 otherwise, even if the command failed**. |
| `WscrDdeSetTimeOut(msecs, nbtries)` | a timeout parameter | Sets the globals `WDDE_TIMEOUT` and `WDDE_NB_TRIES` used by the transactions (try `i` waits `(i + 1) * WDDE_TIMEOUT` ms). |

All these functions remove the trailing spaces of their `char*` arguments **in place**
(`SCR_strip()` on `service`, `topic`, `item`, `text`, `cmd`): pass modifiable buffers.

## `legacy/a2m/` (formerly `scr4/a2m/`): A2M documents (printing, RTF, HTML, MIF, CSV)

The A2M script language was created and developed by Jean-Marc Paul. Its C engine was moved
from `scr4/a2m/` to `api/legacy/a2m/`, then to `legacy/a2m/` (at the root of the repository),
and converted to C++. It is compiled as the static library `legacy_a2m`, linked to `iode_c_api`
(see `legacy/a2m/CMakeLists.txt`). **`legacy_a2m` does not use scr4** and must not use any
function or global of `iode_c_api` either (no circular dependency between static libraries):
it only uses the std library, the Windows API and `api/utils/oem_text.h` (header-only helpers on
the CP850 characters: conversion between code pages, uppercase, character classes). Never add a call to scr4
in this folder. Its single header is included as `legacy/a2m/s_a2m.h`. What replaced scr4 in it:

| scr4 | `legacy/a2m/` |
|------|---------------|
| `SCR_malloc`, `SW_*`, tables of strings | `std::string`, `std::vector`, constructors / destructors |
| `SCR_OemToAnsiChar`, `SCR_upper`, `U_is_in`... | `api/utils/oem_text.h` |
| `CPPFILE`, `Cpp*()` (`scr4/cpp/`) | class `A2MREADER` (`s_a2mcpp.cpp`) |
| `Wpr*()` (`scr4/wsys/`) | class `A2MPRINTER` (`s_a2mprt.cpp`) |
| `WscrGet/SetDefaultPrinter()` | `A2mGetDefaultPrinter()`, `A2mSetDefaultPrinter()` (`s_wprtdf.cpp`) |
| `SCR_NAN`, `SCR_ISAN()` | `A2M_NAN`, `A2mIsAvailable()` |

Its conversions are tested by `A2mTest`, `A2mReaderTest` and `OemTextTest`
(`tests/test_c_api/test_a2m.cpp`), which compare the output files with the reference files of
`tests/data/a2m/`.

The a2m engine reads A2M text (the IODE print format: `.par`, `.tb`, `.gr`... commands) and
writes it to a printer (Windows GDI) or converts it to RTF, HTML, MIF (FrameMaker), CSV or Markdown. Its
output settings are the globals `A2M_*` (fonts, colors, separators, page layout...), set by
`api/b_a2mini.cpp`, `api/report/undoc/b_pdest.cpp` (`$PrintXxx` report commands) and
`api/write/w_wrt.cpp`. Its functions are used by:
- `api/write/w_wrt.cpp`: the printing session of the `W_*` functions (`W_open()`,
  `W_close()`, `W_flush()`, `W_printfEx()`, `W_record()`): `A2mMemBegin`, `A2mMemRecord`, `A2mMemFlush`,
  `A2mMemEnd`; the default printer (`W_SavePrinterSettings()`, `W_SetPrinterSettings()`,
  `W_ResetPrinterSettings()`, not compiled with GCC): `A2mGetDefaultPrinter`,
  `A2mSetDefaultPrinter`;
- `api/report/undoc/b_pdest.cpp` (`B_A2mToAll()`, report commands `$A2mToHtml`, `$A2mToRtf`,
  `$A2mToMif`, `$A2mToCsv`, `$A2mToPrinter`): `A2mToHtml`, `A2mToRtf`, `A2mToMif`,
  `A2mToCsv`, `A2mToGdiPrinter` (Windows only).

There is no std equivalent: these functions are a whole document converter (parser, layout,
writers) and use the Windows GDI and print spooler APIs.

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `A2MFILE* A2mMemBegin(dest, outfile, ask)` | none | Opens a session that writes to `dest` (`A2M_DESTGDIPRT`, `A2M_DESTRTF`, `A2M_DESTHTML`, `A2M_DESTFRM`, `A2M_DESTA2M`, `A2M_DESTCSV`, `A2M_DESTTCHRT`, `A2M_DESTDUMMY`). Returns `NULL` if the output cannot be initialised. **`ask` depends on `dest`**: GDI printer = show the print dialog, RTF / HTML = help mode (`W_rtfhelp`, `W_htmlhelp`), A2M = append to the file (`"a+"`, otherwise `"w+"`). An unknown `dest` returns a valid session that writes nothing. |
| `A2mMemRecord(af, str)` | none | Appends A2M text to the session (written directly to the file for `A2M_DESTA2M`, kept in memory otherwise). Nothing is printed until `A2mMemFlush()` / `A2mMemEnd()`. Always returns 0. |
| `A2mMemFlush(af)` | none | Parses and writes the **complete** objects recorded so far. Call it only between objects: a table or a graph that is not complete is not printed, a paragraph is cut. Always returns 0. |
| `A2mMemEnd(af)` | none | Flushes, writes the end of the output (closes the file, ends the print job) and frees the session. Always returns 0. |
| `A2mToHtml(a2mfile, outfile, wh)`, `A2mToRtf(a2mfile, outfile, wh)` | none | Convert a whole `.a2m` file. Return 0 on success, -1 if `a2mfile` cannot be opened, -2 if `outfile` cannot be created; `A2mToRtf()` returns the result of `A2MRTF::end()`. They read the help topics of `a2mfile` first (`A2mReadTopics()`). `A2mToHtml()` uses the global `A2M_HTML_STRIP` (no `HEAD` / `BODY` sections when set). |
| `A2mToMif(a2mfile, outfile)`, `A2mToCsv(a2mfile, outfile)` | none | Same return codes (0, -1, -2); the result of the final write is ignored (0 even if it failed). CSV: separator `A2M_CSV_SEP` (default `';'`), quote `A2M_CSV_QUOTE` (default `'"'`), `A2M_CSV_NA` replaces `"--"` by `"#N/A"`. |
| `A2mToGdiPrinter(hWnd, dlg, jobtitle, a2mfile)` | none (Windows GDI) | Prints a `.a2m` file. Returns 0, -1 if the file cannot be opened, -2 if the printer cannot be initialised or the user pressed *Cancel*. `B_A2mToAll()` calls it with `dlg = 1` (print dialog) and the job title `"Iode"`; returns -1 on non-Windows platforms. |
| `WscrGetDefaultPrinter(name)` | `std::string A2mGetDefaultPrinter()` | Windows only. `""` if there is no default printer (the scr4 version returned the `BOOL` of `GetDefaultPrinter()`, never < 0 as documented, and failed on a name of 80 chars or more). |
| `WscrSetDefaultPrinter(name)` | `int A2mSetDefaultPrinter(name)` | Windows only. 0 on success, -1 on error (the scr4 version returned 1 / 0). It changes the default printer of the **user** (all applications), and `W_close()` restores the previous one. |
| `WscrEMFWMFCreateGnl(...)`, `A2M_DESTGDIEMF`, `A2M_DESTGDIWMF` | none (removed) | EMF / WMF files: never compiled in IODE, moved to `archives/legacy/a2m/`. |

## `scr4/yy/` (moved to `archives/scr4/yy/`): YY lexer

The scr4 YY lexer is no longer part of the build: every caller of `api/` uses `Tokenizer` and
`scr4/scr4.h` no longer includes `s_yy.h`. The table below is kept to read old code.

`Tokenizer` ([api/utils/tokenizer.h](../../../api/utils/tokenizer.h)) replaces the `YYFILE` stream and the
`YY_*` functions. It gives the same tokens, texts, values and error positions as YY (this was
checked by comparison tests running both on the same inputs, removed once every caller of `api/`
was migrated). Its constants have the prefix `TOKEN_` instead of `YY_` (same values):
`TOKEN_EOF`, `TOKEN_WORD`..., `TOKEN_FILE`, `TOKEN_MEM`, `TOKEN_STDIN`, `TOKEN_MAX_STRING_LG`...

| scr4 | C++ replacement | Notes |
|------|-----------------|-------|
| `YYFILE* yy = YY_open(name, table, size, type)` | `Tokenizer tok(name, type, keywords);` | `type`: `TOKEN_FILE`, `TOKEN_MEM` (the text is copied) or `TOKEN_STDIN`. A missing file gives `tok.is_open() == false` (YY: `NULL`). An invalid type throws `std::invalid_argument`. |
| `YYKEYS table[]` + `qsort(...)` | `std::vector<TokenKeyword>` | The keywords no longer need to be sorted by the caller. |
| `YY_close(yy)` | destructor | |
| `YY_CASE_SENSITIVE = 1` | `tok.set_case_sensitive(true)` | Per tokenizer (YY: global). Default `false`: `lex()` converts the words to uppercase, CP850 accented letters included. |
| `YY_COMMENT2 = 0` | `tok.set_double_slash_comments(false)` | Per tokenizer (YY: global). |
| `YY_lex(yy)`, `YY_read(yy)`, `YY_unread(yy)` | `tok.lex()`, `tok.read()`, `tok.unread()` | Return the same `YY_*` codes or keyword `def` values. |
| `YY_getc(yy)`, `YY_ungetc(ch, yy)`, `YY_record(yy, txt)` | `tok.get_char()`, `tok.unget_char(ch)`, `tok.record(txt)` | Not `getc`/`ungetc`: they can be macros. |
| `YY_skip_spaces`, `YY_skip_to_eol`, `YY_skip_to_char`, `YY_read_to_char`, `YY_read_to_chars` | `tok.skip_spaces()`, `tok.skip_to_eol()`, `tok.skip_to_char(c)`, `tok.read_to_char(c)`, `tok.read_to_chars(chars)` | |
| `yy->yy_text`, `yy->yy_long`, `yy->yy_double`, `yy->yy_type` | `tok.text()`, `tok.long_value()`, `tok.double_value()`, `tok.type()` | `text()` may contain a `'\0'` (e.g. `"\000"` escape) where YY's C string stopped: use `tok.string_value()` (text up to its first `'\0'`) to keep the exact behaviour. |
| `yy->yy_text[K_MAX_NAME] = 0; strcpy(name, yy->yy_text);` | `std::string name = tok.object_name();` | Same as `string_value()`, truncated to `K_MAX_NAME` chars (or to the length given as argument). |
| `YY_error(yy)` | `tok.error()` | `std::string`, no 80-chars limit. |
| `K_read_real/long/smpl/align(YYFILE*)` | `tok.read_real()`, `tok.read_long()`, `tok.read_smpl()`, `tok.read_align()` | Methods of `Tokenizer`. The `K_read_*()` functions were removed. |
| `yy->yy_fd` (file read directly, e.g. with `fgets()`) | `std::shared_ptr<std::FILE> fd = tok.file();` | The ownership is shared: the file is closed when the tokenizer and every copy of `fd` are destroyed or reset. `nullptr` for a `TOKEN_MEM` or `TOKEN_STDIN` input. The tokenizer does not buffer the file, but the char that ended the last token was already read (as with YY): do not mix direct reads with the tokenizer functions. |
| `char* K_read_str(YYFILE*)` | `std::string tok.read_str()` | `NULL` -> `""`. To distinguish an empty string token from a token that is not a string, check `tok.type() == TOKEN_STRING` after the call. |
| `Period* K_read_per(YYFILE*)` | `std::shared_ptr<Period> tok.read_per()` | `NULL` -> `nullptr`. |
| `char* K_wrap(char*, int)` | `wrap_text(const std::string&, int)` (utils.h) | `K_wrap()` was removed. Returns the text unchanged if it contains a `'\n'`. |
| `write_def(fd, YYKEYS*, def)` | `write_def(*fd, const std::vector<TokenKeyword>&, def)` (`FILE&`) | Writes the first keyword whose `def` matches. The `YYKEYS*` version was removed. |

Behaviours kept from YY (check them when migrating a caller):
- the 2nd char of a 2-char operator keyword (`"<="`) is read **after skipping spaces**: `"< ="`
  gives `"<="`. After `unread()`, `lex()` searches the operator again and reads one more char;
- `$NAME` expands a `#define`; an undefined `$NAME` gives the special `"$"` then the word `NAME`
  (used in the lists files). Define names are truncated to 15 chars (`TOKEN_MAX_DEF_LG`);
- a number of 10 digits or more, or with `.`/`E`, is a `TOKEN_DOUBLE`; numbers have no sign
  (`'-'` is a `TOKEN_SPECIAL`);
- tabs are expanded to the next multiple of 8 columns, `'\r'` and `'\032'` are skipped;
- texts longer than `TOKEN_MAX_STRING_LG` (40000) chars are truncated (YY left `yy_text` without
  its `'\0'`: do not compare YY and `Tokenizer` texts beyond that limit).

`api/ascii` (see `open_ascii()` in `api/ascii/ascii.h`) and `api/io` (the import functions:
`IMP_InterpretVar()` opens the tokenizer, `ImportVarFromFile::imp_keys` is a
`std::vector<TokenKeyword>`), `api/gsample` (`compile_gsample()`) and `api/lec` (`LecParser::open_all()`
opens the global `std::unique_ptr<Tokenizer> L_YY`) and `api/report/undoc` (`EV_cc_eq()`) are
migrated: no file of `api/` uses the scr4 YY functions any more. A `Tokenizer` cannot be passed where a `YYFILE*` is expected:
migrate a whole module (the function that opens the stream and every function receiving it) in
one step.

The scr4 YY functions set `YY_CASE_SENSITIVE` globally, so a module could rely on the value
set by **another** function (e.g. `IMP_InterpretCmt()` set it before the comment readers opened
their files). With `Tokenizer`, call `set_case_sensitive()` on every tokenizer that needs it.
The same holds for `YY_COMMENT2`: `compile_gsample()` set it to 0 and did not always restore
it, so the result of a later GSample (or of another YY reader) depended on what was read before.
`set_double_slash_comments()` only changes one tokenizer (`has_double_slash_comments()` reads it).

The scr4 YY functions also **sorted the keyword table in place** (`qsort` before `YY_open()`):
code reading such a table (e.g. `build_lec_functions_list()` reading `L_TABLE`) saw it sorted
only after the first `YY_open()`. A `std::vector<TokenKeyword>` keeps its declaration order: sort
the result explicitly if the order matters.

Give each module **its own keyword list**. YY callers often shared one `YYKEYS` table (e.g.
the tables keywords were also used to read the variables files): every keyword of the list is
then a reserved word, and an object named like it (`DATE`, `LEFT`...) is not read.

## No direct equivalent (keep, or ask the user)

These functions have no simple drop-in replacement. Keep them unless the user asks to migrate
them, and then read their source first:

- `scr4/strs/` (every other function has a replacement, see [its section](#scr4strs-memory-strings-tables-of-strings-files-number-formatting)):
  - memory debugging: `AllocDocLoop` and the globals `SCR_ALLOC_DOC*`, `SCR_TOTAL_ALLOC`: they
    disappear with the last `SCR_malloc`;
  - `SCR_panic()` (defined in `api/k_super.cpp`) is only called by scr4: to remove with scr4.
- `scr4/swap/`: none left. `SW_status` (report function `@memory()`) was replaced by
  `get_memory_status()`, with other values read from the OS (see [`scr4/swap/`](#scr4swap-swap-allocator)).
- `scr4/date/`: none left. The functions that were used in `api/` (`SCR_current_date`,
  `SCR_long_to_fdate`, `SCR_current_time`, `SCR_long_to_ftime`, `SCR_fdate_to_long`,
  `DT_week_number`) were replaced by helpers of utils.h, see [`scr4/date/`](#scr4date-dates) above.
- `SCR_HttpGetFile` is only declared in `scr4/scr4.h` (not defined in scr4).

## Workflow

1. List the callers of the function to migrate with `git grep -n "<name>" -- api pyiode tests gui`.
   Ignore `archives/` and the build directories.
2. Read the function, its callers and the scr4 functions it uses.
3. Change the signature and the callers together. When a `char*` result is replaced by a
   `std::string`, check how callers detected errors (`NULL` result) and keep an equivalent
   signal (empty string, return code, exception).
4. **Preserve the file encoding and line endings.** Source files in `api/` use CRLF and may
   contain CP850/Latin-1 accented chars in comments. Use the Edit tool. Avoid `sed -i`: on
   Windows it converts CRLF to LF. If you must script a replacement, read and write the file
   with the ISO-8859-1 encoding (byte-preserving) and check with
   `git ls-files --eol <file>` (expected: `w/crlf`). In such a Python script, write the C++
   code in raw strings (`r"""..."""`): otherwise `'\n'` or `'\0'` in the C++ code are written
   as a real newline or NUL byte.
5. Build and test:
   ```
   cmake --build --preset windows-debug --target iode_c_api
   cmake --build --preset windows-debug --target test_debug_c_api
   ctest --preset c-api-windows-debug
   ```
   For a change in the report engine, `ctest --preset c-api-windows-debug -R Report` is a
   quick first check. Run the full suite before proposing a commit.
6. Commit message: prefix `C++ API:`, then `(FunctionName)` and an indented bullet list
   (see CLAUDE.md). Mention every behaviour change.
