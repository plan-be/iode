Version 7.0.13
==============

In development

New Features 
------------


Improvements
------------

- IODE REPORT: the report function ``@memory()`` now returns the memory reported by the operating system:
  ``ALLOC=<n> MB, FREE=<n> MB, USED=<n> MB``, where ``ALLOC`` is the memory allocated by the IODE process
  (private memory on Windows, ``VmData`` on Linux), ``USED`` the physical memory it uses (working set on Windows,
  ``VmRSS`` on Linux) and ``FREE`` the physical memory available on the machine. The values ``NBA`` and ``NBB``
  were removed: they counted the blocks of an internal allocator that IODE no longer uses, and ``FREE`` was wrong
  (negative) above 2 GB and always 0 on Linux.
- C++ API: the file ``swf.ini`` (settings of the FusionCharts graphs in the HTML output), searched in the
  directory of the program, is no longer read: the default settings are always used. They were missing
  in the HTML files written without header (``$PrintHtmlStrip``).


Fixed Bugs
----------

- C++ API: fixed memory leaks when saving IODE binary files (one buffer per saved object), when converting
  tables from old file versions, when converting a table cell to its binary form, in the cubic spline
  conversion of ``$WsLtoH`` and in the import of comments from BST files.
- C++ API: the DIF import freed its sample with the wrong function (possible heap corruption).
- IODE REPORT: ``$WsSeasonAdj``, ``$WsTrend`` and ``$WsTrendStd`` could crash when they stopped on an error
  before the output workspace was created (e.g. the input file could not be loaded).
- C++ API: printing a table or a graph on a Windows printer could crash (write to a constant string).
- C++ API: in an A2M file, the last line of a skipped ``.ifdef`` block was executed when the file did not end
  with an end of line and the block was not closed.
- C++ API: fixed the conversion of some special characters (``ø``, ``Ø``, ``ã``, ``Ã``, ``õ``, ``Õ``, ``ð``, ``Ð``, ``þ``, ``Þ``, ``©``, ``®``,
  ``¶``...) when an A2M file is printed or converted to RTF, HTML, CSV or Markdown. The box drawing characters, which
  do not exist in these formats, are replaced by a similar character or by ``?``.
- IODE REPORT: fixed the same characters, and others such as ``£``, ``§`` and ``«``, in the report commands ``$SysOemToAnsi``,
  ``$SysAnsiToOem``, ``$SysOemToUTF8`` and ``$SysAnsiToUTF8``, in the report function ``@ansi()``, in the title and the
  copyright of the RTF help files, and in the import of comments in the TXT (Belgostat) format.
- C++ API: the conversion between the internal texts of IODE and UTF-8 always uses the code page 850 on Windows
  (it used the OEM code page of the computer, e.g. 437 in the United States).


Miscellaneous
-------------

- C++ API: the report commands ``$DDEGet``, ``$DSImportDb`` and ``$Excel*`` (``$ExcelGet``, ``$ExcelSet``,
  ``$ExcelWrite``, ``$ExcelExecute``, ``$ExcelOpen``, ``$ExcelNew``, ``$ExcelClose``, ``$ExcelPrint``, ``$ExcelSave``,
  ``$ExcelSaveAs``, ``$ExcelLang``, ``$ExcelDecimal``, ``$ExcelThousand`` and ``$ExcelCurrency``) are no longer supported:
  they relied on DDE (Dynamic Data Exchange), which is no longer maintained. They now only print a warning and fail.
  To exchange data with Excel, use the Python functions instead: the xlwings library to interact with Excel,
  or pandas (``read_excel()`` / ``to_excel()``) to read and write Excel files.

