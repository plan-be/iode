# CLAUDE.md

This project is used to write IODE econometric code with Claude: IODE report files (`.rep`)
and Python scripts using the `iode` package (https://iode.readthedocs.io).

## Always use the `iode` skill

For any task about IODE, reports, LEC formulas, workspaces, estimation or simulation, load the
`iode` skill (`.claude/skills/iode/SKILL.md`) and look up commands, functions and signatures
in its reference files before writing code. Do not write IODE syntax from memory.

## Environment

- OS: Windows. Use Windows paths in reports (`$WsLoadVar data\fun.var`) and in commands.
- Check that the package is available with `python -c "import iode; print(iode.__version__)"`.
  If it is missing, ask the user to install it (see https://iode.readthedocs.io, *Installation*).
- The skill's reference files were generated for IODE @IODE_VERSION@. If the installed version
  differs, trust the installed package (`help(...)`) for Python signatures.

## Conventions

- Python scripts: `.py` files, `from iode import ...` at the top, no star imports.
- Reports: `.rep` files, ASCII only (IODE reads them as cp850), one command per line,
  `$ ` comment lines to explain each step, macros (`$define`) for paths and samples.
- Put data paths in one place (a macro at the top of a report, a constant at the top of a script).
- Write outputs (`.a2m`, `.csv`, saved workspaces) to an `output/` folder, never over input data.

## Before handing over code

Run it: Python scripts with `python script.py`; reports with
`python -c "from iode import execute_report; execute_report('file.rep')"` (add parameters as
a second argument). Use `iode.SAMPLE_DATA_DIR` (`fun.var`, `fun.eqs`, ...) to test when no
data is given. Report what you ran and any line you could not verify. If the code cannot be run
(no shell or no `iode` package), say so.
