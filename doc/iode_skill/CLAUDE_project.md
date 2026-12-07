# CLAUDE.md

This project is used to write IODE econometric code with Claude (https://iode.readthedocs.io).

## My IODE setup

<!-- Edit this section: keep the lines that apply to you. -->
- I write: IODE reports (`.rep` files) only / Python scripts using the `iode` package / both.
- I run my reports with: the IODE graphical interface / `iodecmd` / Python (`execute_report`).

## Always use the `iode` skill

For any task about IODE, reports, LEC formulas, workspaces, estimation or simulation, load the
`iode` skill (`.claude/skills/iode/SKILL.md`) and look up commands, functions and signatures
in its reference files before writing code. Do not write IODE syntax from memory.

## Environment

- OS: Windows. Use Windows paths (`$WsLoadVar data\fun.var`, `C:\...`) and Windows commands
  (`cmd` or PowerShell).
- Python and the `iode` package are **not always installed**. Do not assume them:
  - if *My IODE setup* says reports only, write reports and never propose Python code or
    installing Python;
  - otherwise, check with `python -c "import iode; print(iode.__version__)"`. If Python or
    `iode` is missing, write reports, or ask the user before writing Python code. Never install
    anything yourself.
- The skill's reference files were generated for IODE @IODE_VERSION@. If the installed version
  differs, trust the installed version (`iode.__version__`, `help(...)`) and say that the syntax
  may differ.

## Conventions

- Reports: `.rep` files, ASCII only (IODE reads them as cp850), one command per line,
  `$ ` comment lines to explain each step, macros (`$define`) for paths and samples.
- Python scripts: `.py` files, `from iode import ...` at the top, no star imports.
- Put data paths in one place (a macro at the top of a report, a constant at the top of a script).
- Write outputs (`.a2m`, `.csv`, saved workspaces) to an `output\` folder, never over input data.

## Before handing over code

Run it when you can, as the skill's section *Check your work* describes (`iodecmd`, or Python
with the `iode` package). Report what you ran, and say clearly when the code could not be run
(no `iodecmd`, no Python): then the user runs it, e.g. in the IODE graphical interface.
