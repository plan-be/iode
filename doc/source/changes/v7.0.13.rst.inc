Version 7.0.13
==============

In development

New Features 
------------


Improvements 
------------


Fixed Bugs 
----------


Miscellaneous
-------------

- C++ API: the report commands ``$DDEGet``, ``$DSImportDb`` and ``$Excel*`` (``$ExcelGet``, ``$ExcelSet``,
  ``$ExcelWrite``, ``$ExcelExecute``, ``$ExcelOpen``, ``$ExcelNew``, ``$ExcelClose``, ``$ExcelPrint``, ``$ExcelSave``,
  ``$ExcelSaveAs``, ``$ExcelLang``, ``$ExcelDecimal``, ``$ExcelThousand`` and ``$ExcelCurrency``) are no longer supported:
  they relied on DDE (Dynamic Data Exchange), which is no longer maintained. They now only print a warning and fail.
  To exchange data with Excel, use the Python functions instead: the xlwings library to interact with Excel,
  or pandas (``read_excel()`` / ``to_excel()``) to read and write Excel files.

