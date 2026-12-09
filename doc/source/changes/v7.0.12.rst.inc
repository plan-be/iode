Version 7.0.12
==============

Released on 09/12/2026

New Features
------------

- DOC: new Claude skill `iode` (`doc/iode_skill/`) to copy into any user project, so that Claude
  can write IODE reports (`.rep` files) and Python scripts using the `iode` package. It contains
  the reference documentation of the report commands and functions, of the LEC language and of
  the Python API, the Getting Started tutorial with its paired Python / report examples, and the
  tutorials on pandas, numpy and larray.
  It is distributed as a zip package with a Windows installer: neither CMake nor Python is needed
  to install and use it, and it also works for users who only write IODE reports
  (see `doc/iode_skill/README.md`).

Improvements
------------

- PYTHON: the wheel of the `iode` package no longer contains the headers of the C++ library
  Eigen3 (600 files, ~10 MB, installed in `<env>/include/eigen3`). The source distribution
  no longer contains old wheels and debug files. Closes :issue:`1355`.

- C++ API: compiling LEC expressions is faster: the keywords of the LEC language are sorted
  once and shared, instead of being copied and sorted again for each compiled expression.
  This speeds up the loading of binary files of equations (.eqs) and identities (.idt) when
  their LEC texts must be compiled. See :issue:`1380`.

- IODE REPORT + PYTHON: loading binary files of equations (.eqs) and identities (.idt) is
  faster: as in IODE 7.0.4, the compiled form of the LEC expressions saved in the file is
  read instead of compiling each LEC text again. The LEC texts are still compiled for the
  files written by IODE 7.0.6 to 7.0.10 (no compiled form saved), for the old binary
  formats (objects versions 1 and 2) and for the expressions containing a multi-time
  function (``corr``, ``covar``, ``var``, ``hp``...). See :issue:`1380`.

- IODE REPORT + PYTHON: the *Equations* and *Identities* workspaces use less memory: the
  compiled form of each LEC expression is about 45% smaller (about -35% of memory to load
  the equations or the identities of the ``fun`` model). The speed of the simulations, of the
  estimations and of the computation of the LEC expressions is unchanged, and so are the 
  binary files of equations (.eqs) and identities (.idt). See :issue:`1381`.


Fixed Bugs
----------

- IODE REPORT: `$WsImportEviews` creates the equations that are not yet in the
  Equations workspace (method LSQ, no sample). It stopped with the error
  "equation with name '...' not found".

- IODE REPORT: fixed a possible memory corruption in `$EqsSetCmt` and `$EqsSetInstrs`
  when the equation name is longer than 15 characters.

- IODE REPORT: fixed `$DataCalcVar`, `$DataUpdate`, `$DataAppend`, `$EqsSetCmt`,
  `$EqsSetInstrs`, `$StatUnitRoot` and `$ask` when nothing follows the first argument
  (the value was read after the end of the command line).

- IODE REPORT: a `%` in the question of `$ask` is now displayed as is (it was
  interpreted as a format code).

- IODE REPORT: fixed a crash of `$ModelExchange` without argument.

- IODE REPORT: fixed a possible memory corruption in `$DataCreateEqs` when the equation name
  is longer than 18 characters.

- IODE REPORT: fixed `$define NAME` without value: the macro is now empty (its value
  was read after the end of the command line).

- IODE REPORT: fixed a possible memory corruption when a report command name is longer
  than 30 characters (the name is now truncated to 30 characters).

- IODE REPORT: fixed possible memory corruptions with long formats in `{lec@format}`
  (40 characters or more), `@time()` (60 characters or more) and `@fmt()` (512 characters
  or more), and with long object names in `@ttitle()`, `@cvalue()`, `@vvalue()`,
  `@lvalue()`, `@ivalue()`, `@evalue()` and `@eqsample...()`.

- IODE REPORT: fixed `{$command}` without arguments and a `{` at the end of a report
  line (the line was read after its end).

- IODE REPORT: fixed `%*%` (all the report arguments): crash when the report has no
  arguments after a `$shift`, invalid result when `$shift` skips more arguments than
  the report has (now empty) or with a negative `$shift` (the report name was returned
  as an argument). Outside a report, `%*%` is now replaced by an empty string.

- IODE REPORT: fixed a crash of `@vvalue()` when the Variables workspace has no sample
  (it now returns an empty string).

- IODE REPORT: `@replace()` with an empty text to search now returns the text unchanged.

- C++ API: binary table files (.tbl) no longer contain uninitialized memory. Old 32-bit
  versions of IODE (i.e. versions 6 and earlier) crashed when freeing a table read from 
  such a file whose lines other than title and cell lines (separators, modes, files, dates) 
  contained a non-zero pointer. Closes :issue:`1347`.

- GUI: fixed installing the `iode-gui` package with pip, which failed with
  "No matching distribution found for pyqt". The Qt6 bindings are now required under
  their PyPI name `PyQt6` (`pyqt` is the name of the conda package).

- C++ API: fixed the execution of identities using scalars (`Identities.execute()` in
  Python, `$IdtExecute` in reports): since version 7.0.6 the scalars were never read from
  the Scalars workspace nor from the scalar files, and the execution failed with
  "Cannot execute identities". Closes :issue:`1366`.

- C++ API: fixed `execute_report()` (Python and C++) and `$ReportExec` when the absolute path
  of the report is longer than 128 characters: the path was truncated, the report parameters
  were lost and the execution failed with "Cannot open file". More generally, the arguments
  of the report commands are no longer truncated to 128 characters. Closes :issue:`1354`.

- C++ API: fixed the estimation sample of the equations read from binary files (.eqs):
  it was lost (empty sample) when the year of its first period is 2048 or any other year
  whose low byte is 0 (1792, 2304...). See :issue:`1380`.

- C++ API: fixed memory leaks when loading binary files of equations (.eqs), identities
  (.idt), comments (.cmt) and lists (.lst): the memory used grew with each load (4 blocks
  per equation, 1 per identity, comment or list). Binary files written by old versions of
  IODE (objects versions 1 and 2) also leaked 2 blocks per object, and each equation and
  identity was compiled twice when loading them. See :issue:`1380`.

- IODE REPORT + PYTHON: fixed the backward compatibility with IODE 6.68 of the binary files
  of *Equations* and *Identities* containing a multi-time function (``corr``, ``covar``,
  ``covar0``, ``var``, ``stddev``, ``index``, ``acf``, ``interpol``, ``app``, ``hp``, ``dapp``,
  ``hpstd``): the length of each argument of the function was not saved in the compiled
  form of the LEC expression, as IODE 6.68 expects.


Miscellaneous 
-------------

