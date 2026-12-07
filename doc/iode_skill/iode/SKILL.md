---
name: iode
description: Write, explain, fix or translate IODE econometric code, either IODE report files (.rep) or Python scripts using the `iode` package. Use whenever a task mentions iode/IODE, .rep reports, LEC formulas, or IODE workspaces (variables, equations, identities, scalars, lists, tables, comments), estimation or simulation of an IODE model.
---

# IODE: reports (.rep) and the `iode` Python package

IODE is the econometric modelling software of the Belgian Federal Planning Bureau
(documentation: https://iode.readthedocs.io).
There is almost nothing about it on the web, so **do not rely on memory: look things up in
the files of this skill** before writing a command, a function call or a LEC formula.

The reference files of this skill were generated from the documentation and the Python API of
**IODE @IODE_VERSION@**. All paths below are relative to this skill's folder.

## First, decide the output

- The user asks for a **report**, a `.rep` file, or `$...` commands → write IODE report syntax.
- The user asks for a **Python script**, or the project is Python → write Python with `import iode`.
- Unclear → follow the project's `CLAUDE.md` (*My IODE setup*) and the files already in the
  project; otherwise ask.
- Many IODE users write **reports only and have no Python** installed: never answer a report
  question with Python code, and never propose to install Python.
- Translation between both is a common task: see `examples/getting_started.md` first.
- The users work on **Windows**: Windows paths (`data\fun.var`) and Windows commands.

## Where to look

| Need | File |
|------|------|
| Python ↔ report equivalents (133 paired examples) | `examples/getting_started.md` |
| Exchanging IODE data (mostly variables) with pandas Series/DataFrame, numpy ndarray or larray Array: create, update, arithmetic, import/export | `examples/pandas.md`, `examples/numpy.md`, `examples/larray.md` |
| Does a report command / function exist? What is it called? | `reports/INDEX.md` |
| Syntax of a `$`/`#` IODE command (`$WsLoadVar`, `$EqsEstimate`, `$ModelSimulate`, ...) | `reports/reports_commands.rst` (grep `COMMAND <name>`) |
| Execution flow: `$define`, `$foreach`, `$goto`, `$label`, `$procdef`, `$onerror`, `$settime`, ... | `reports/reports_execution_commands.rst` |
| Report functions `@upper()`, `@vliste()`, `@sample()`, `@evalue()`, ... | `reports/reports_functions.rst` (grep `FUNCTION @name`) |
| Report structure, macros `%x%`, `{LEC}` blocks, line interpretation | `reports/iode_reports.rst` |
| LEC language (formulas in equations, identities, `$DataCalcVar`, `{...}`) | `reports/lec_language.rst`, `reports/tutorial_lec_language.rst` |
| A step-by-step report tutorial | `reports/tutorial_iode_reports.rst` |
| IODE concepts: objects, workspaces, samples, periods, file extensions | `concepts/introduction.rst` |
| Running a report from the command line (`iodecmd`) | `concepts/cli.rst` |
| Python API: signatures + docstrings | `python/iode/` (see below) |
| Complete, real report files | `examples/*.rep` |

Most files are large: **grep for the name you need and read around the match** rather than
reading whole files.

### Python API map (`python/iode/`)

Docstrings use numpy style and most contain an *Equivalent IODE report syntax* section and
doctest examples — grep for it to translate in either direction.

- `__init__.pyi`: everything importable from `iode` (`__all__`). Check here first.
- Workspaces (global instances `comments`, `equations`, `identities`, `lists`, `scalars`,
  `tables`, `variables`): `iode_database/*_database.py`; shared methods (load, save, copy,
  subset, search, ...) in `iode_database/abstract_database.py`.
- Objects: `objects/equation.pyi`, `identity.pyi`, `scalar.pyi`, `table.pyi`.
- Time: `time/period.pyi`, `time/sample.pyi`.
- Estimation: `compute/estimation.pyi`; simulation: `compute/simulation.pyi` (`Simulation`).
- Computed tables: `computed_table/computed_table.pyi`.
- Reports from Python: `reports.pyi` (`execute_report`, `execute_command`, `set_t`, `increment_t`).
- LEC from Python: `lec.pyi` (`execute_lec`); macros: `util.pyi` (`define`, `macro`).
- Output documents: `write.pyi`; enums and constants (`EqMethod`, `NA`, ...): `iode_cython.pyi`.
- Graphical user interface from Python (`view_workspace`): `gui.pyi`.

If the `iode` package is installed in the project's environment, check its version
(`iode.__version__`). `help(iode.<name>)` and `inspect.signature` give the installed version's
exact API: prefer them when they differ from these files.

## Report syntax essentials (read the reference for anything beyond this)

- One command per line. `$` or `#` must be the **first character**, directly followed by
  the keyword: `$WsLoadVar fun.var`. `#` = full-screen (GUI dialog) version; use `$` in
  scripts that run without the GUI.
- Keywords are case-insensitive. Most object commands take a suffix:
  `cmt eqs idt lst scl tbl var` (e.g. `$WsLoadVar`, `$WsSaveEqs`, `$DataUpdateScl`).
- `$` followed by a space = comment line. `$-Command` ignores the command's error.
  `$$` / `##` print the line without executing it.
- Report arguments: `%1%`, `%2%`, ... ; `%0%` = number of arguments, `%*%` = all.
  Global macros: `$define NAME value`, used as `%NAME%`. Literal `%` → `%%`.
- `{LEC}` evaluates a LEC formula at the current period `t` (set with `$settime`,
  `$incrtime`); format with `{expr@T}` (period) or `{expr@999.99}`. Literal braces → `{{ }}`.
- `@function(args)` calls a report function; `@@` → literal `@`.
- Sub-reports: `$ReportExec file.rep arg1 arg2`.
- Lines with no command are free text written to the output (`$PrintDest file.a2m`).
- **Encoding**: `.rep` files are read as **cp850 (OEM-850)**. Keep generated reports ASCII
  only (no accents, no typographic quotes), or save them in cp850 explicitly.

## Python essentials

```python
from iode import SAMPLE_DATA_DIR, variables, equations, Equation, execute_report
variables.load(f"{SAMPLE_DATA_DIR}/fun.var")
variables.sample = "1960Y1:2015Y1"
eq = Equation("ACAF", "(ACAF / VAF[-1]) := acaf1 + acaf2 * GOSF[-1]")
```

- The workspaces are global singletons imported from `iode`; do not instantiate them.
- Periods are strings like `"2000Y1"`, `"2000Q3"`, `"2000M12"`; samples `"1960Y1:2015Y1"`.
- Missing values: `iode.NA`, test with `is_NA()`.
- A feature missing from the Python API can be reached with
  `execute_command("$Command args")` — but check the API first.

## Check your work

Generated IODE code is error-prone because examples are rare. When you have a shell, find out
what can run IODE code (Windows: `where iodecmd`, `python -c "import iode; print(iode.__version__)"`)
and **run the code** before handing it over:

- Report, with `iodecmd` on the PATH: `iodecmd -y my.rep arg1 arg2` (`-y` answers yes to the
  questions; see `concepts/cli.rst`). `iodecmd` is installed with the `iode` Python package, or
  with an older IODE installation: check its version in the first line it prints.
- Report, with the `iode` package but no `iodecmd`:
  `python -c "from iode import execute_report; execute_report('my.rep', ['arg1', 'arg2'])"`.
- Python script: run it; fix errors using the docstrings, not guesses.
- Test data: the user's data, or the sample files of the `iode` package (`iode.SAMPLE_DATA_DIR`:
  `fun.var`, `fun.eqs`, `fun.idt`, `fun.scl`, `fun.lst`, `fun.tbl`, `fun.cmt`). Without them, a
  report can create small test data itself (`$WsSample`, `$DataCalcVar`, `$DataUpdateVar`).
  Never overwrite the user's data files.

If you cannot run it (no shell, no `iodecmd` and no `iode` package, e.g. a reports-only user or
a claude.ai Project), say that the code was not run, point out the lines you are least sure of,
and tell the user how to run it (IODE graphical interface or `iodecmd`).

## Never invent

If a command, function, argument or LEC function is not in these files, do not make one up:
say it was not found and propose the closest documented alternative.
