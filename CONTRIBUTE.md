# Requirements

Required tools:

- **Windows**:
  - Compiler **MSVC >= 2022**.
  - [CMake](https://cmake.org/download) (*) -> controls the software compilation process.
  - [Ninja](https://ninja-build.org/) -> build system used by CMake. 
  <br> Can be installed using [winget](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages#windows) on Windows:
    > winget install Ninja-build.Ninja
  - LaTeX ([Tex Live](https://www.tug.org/texlive)) -> Scripting language used in the IODE user documentation.
  - [miniconda](https://docs.conda.io/en/latest/miniconda.html) (*) -> Python package manager.

- **Linux (Ubuntu)**:
  - Compiler **GCC and G++**: sudo apt install gcc g++ gdb build-essential
  - **CMake**: sudo apt install cmake
  - **Ninja**: sudo apt install ninja-build
  - **LaTeX**: sudo apt install texlive-latex-extra
  - [Anaconda](https://docs.anaconda.com/anaconda/install/linux/)

- **C++ libraries**:
  - Eigen3 (installed automatically via CMake)
  - Google Test (installed automatically via CMake)

- **Python libraries**:
  - For building the iode package:
    - cython == 3.1.4
    - mypy
    - scikit-build-core
  - For running the iode package:
    - numpy >= 2.4
    - pandas >= 3.0
    - larray
  - For running the iode-gui package:
    - pyqt
    - qtconsole
    - ipython
  - For testing: 
    - pytest
    - pytest-qt
  - For building the user documentation:
    - sphinx 
    - numpydoc
    - nbsphinx
    - myst-parser
    - sphinx_rtd_theme
  - For publishing the iode and iode-gui packages:
    - build
    - pkginfo >1.12
    - setuptools >=77
    - setuptools-scm
    - twine
    - conda-build
    - conda-verify
    - menuinst
    - anaconda-client


**note**: To install `larray`, you have to run:
```bash
conda install -c larray-project larray
```
For all other Python libraries:
```bash
conda install <list of libraries>
```

**note**: To install `build` and `myst-parser`, you have to use pip:
```bash
pip install build myst-parser
```

Archived C/C++ targets (no longer compiled or used):
- C/C++ libraries:
  - SCR4 executables -> used to build the user documentation. 
  <br> Ask maintainers to get access.
  - [Qt 6.4](https://www.qt.io/download)
  <br> Please install it in C:/Qt.
- [NSIS](https://nsis.sourceforge.io/Download) (*) -> creates Windows installers
- Python libraries: nanobind

(*) already installed on the Github Actions host-runner [windows-xxx](https://docs.github.com/en/actions/using-github-hosted-runners/about-github-hosted-runners#supported-runners-and-hardware-resources)

# Repository Structure

- **.github\workflows**: Scripts for Github Actions (build and test the C/C++ API, the Python API and the GUI, build the user documentation, create a release)
- **api**: C/C++ API
- **archives**: Archived code (old C++ Qt GUI, nanobind binding, NSIS installer, ...) — no longer compiled or used
- **doc**: User documentation (Sphinx) and change log files
- **gui**: Qt GUI (Python)
- **pyiode**: Python module of IODE (Cython)
- **scr4**: Utility functions required to compile the C API
- **tests**: Testing directory

# Preparing Python IODE Build

To prepare the building of Python IODE, please create the following conda environments:
```bash
> conda config --add channels larray-project
> conda config --add channels conda-forge
> conda create --name py3xx python=3.xx numpy pandas larray cython==3.1.4 pytest scikit-build-core
```
where xx are 12, 13 and 14.

# Building Project

The different targets (libraries and executables) of the project are build using the tool CMake.

Before to build any target, make sure your CMake cache is up to date.
To rebuild the CMake cache, execute:
```bash
> cmake --preset <preset_config>
```
where the list of `<preset_config>` can be found in CMakePresets.json (buildPresets section):
- `windows-debug`
- `windows-debug-sanitize`
- `windows-release`

To build a specific target, you need to run
```bash
> cmake --build --preset <preset_config> --target <target>
```
where `<target>` is one the item in the list below:
- `iode_scr4`          -> C library providing many of the utility functions used in the C API.
- `iode_c_api`         -> Core API of IODE (in pure C).
- `iode_cython`        -> Cython wrapper for the C/C++ API.
- `test_debug_c_api` / `test_release_c_api`     -> Builds the tests for the C/C++ API (based on Google Test).
- `test_debug_big_files` / `test_release_big_files` -> Builds the tests on big databases.
- `test_all`           -> Builds both test targets above (for the current build mode).
- `iode_doc`           -> Builds the user documentation (using Python Sphinx)
- `keyboard_shortcuts` -> Builds the PDF referencing all the keyboard shortcuts in the GUI (required LaTeX).
- `iode_skill`         -> Builds the Claude `iode` skill for IODE users in `out/build/<preset_config>/iode_skill/` 
                          (requires the target `iode_cython` to be built first, see below).

To build the Python module for IODE (Cython), please:
1. open a Developer Command Prompt (Windows)
2. go to the root of the project
2. activate the conda environment with the Python version for which you want to create an iode package 
```bash
(...)iode> conda activate py312
```
4. run the Batch script makepy.bat
```bash
(py312) (...)iode> makepy.bat
```

Before to work on any issue related to the GUI (Python), you have to convert the 
Qt Designer files *.ui to Python scripts.
To do so, you have to run the Python script `convert_ui_files_to_py.py`: 
```bash
root_dir_iode> cd gui
gui> python convert_ui_files_to_py.py
```

# Testing Project

## C++ API

To test the C++ API, you have to first build them as explain above:
```bash
> cmake --build --preset <preset_config> --target iode_c_api
```

The second step is to build the tests:
```bash
> cmake --build --preset <preset_config> --target test_all
```

The final and third step is to ask CMake to run the tests:
```bash
> ctest --preset c-api-<preset_config>
```

To run a single test or group of tests, call the test executable directly with a Google Test filter:
```bash
> out\build\<preset_config>\tests\test_c_api\test_<debug|release>_c_api.exe --gtest_filter=KDBVariablesTest.*
```

The tests on big databases require to first generate the big databases:
```bash
> python tests/test_big_files/generate_big_vars_ws.py
> ctest --preset cpp-api-<preset_config>-big-databases
```

## Python API

To test the Python API, you have to first build the C++ API and Cython 
extension in the `RELEASE` mode:
```bash
> cmake --preset windows-release
> cmake --build --preset windows-release --target iode_c_api
> cmake --build --preset windows-release --target iode_cython
```
Note: you must have cython, numpy, pandas, larray, scikit-build-core installed.

The second step is to run `pytest` from the *pyiode* directory :
```bash
root_dir_iode> cd pyiode
pyiode> pytest
```
Note: you must have pytest installed.

## GUI

Before testing the GUI, you have to regenerate the Python scripts associated 
with the Qt Designer files *.ui.
To do so, you have to run the Python script `convert_ui_files_to_py.py`: 
```bash
root_dir_iode> cd gui
gui> python convert_ui_files_to_py.py
```

To test the GUI, run `pytest` from the *gui* directory :
```bash
gui> pytest
```
Note: you must have numpy, pandas, matplotlib, iode, pyqt (PyQt6), qtpy, 
qtconsole, ipython, pytest and pytest-qt installed.

# Python API

## stub files

To help IDE like PyCharm to understand the Python API of `iode`, 
stub files *.pyi must be generated and added to installed package.

The stub files are generated using the tool `stubgen` from the package `mypy`.
They are automatically generated when the CMake target `iode_cython` is built.

See pyiode/CMakeLists.txt and generate_stub_files.py for more details.

## Generating distribution archives

To create a source distribution (SDist) of the Python API, you have to first install 
the `build` package:
```bash
root_dir_iode> conda install build
```

Then, go to the `pyiode` sub-directory:
```bash
root_dir_iode> cd pyiode
pyiode>
```

To create the [SDist tarfile](https://scikit-build-core.readthedocs.io/en/latest/build.html#sdist) 
(with all the code required to build the project, along with a little bit of metadata), type:
```bash
pyiode> python -m build --sdist
```

Then, to create the [Wheel file](https://scikit-build-core.readthedocs.io/en/latest/build.html#wheel) (a ZIP file containing the compiled Python package), type:
```bash
pyiode> python -m build --wheel
```

You can combine the two above process by typing:
```bash
pyiode> python -m build --sdist --wheel
```

## Testing the distribution archives

Once the SDist tarfile and Wheel files have been generated, the `iode` package can be 
tested by installing it locally:
```bash
pyiode> pip install dist/<iode-wheel-file>
```

Then, run *pytest* from the root directory:
```bash
pyiode> cd ..
root_dir_iode> python -m pytest --pyargs iode --doctest-modules --doctest-continue-on-failure --verbose
```

## Uploading the distribution archives to TestPyPI

See explanation [here](https://packaging.python.org/en/latest/tutorials/packaging-projects/#uploading-the-distribution-archives).

The first thing you'll need to do is register an account on [TestPyPI](https://test.pypi.org/account/register/). 
For more details, see [Using TestPyPI](https://packaging.python.org/en/latest/guides/using-testpypi/).

To securely upload your project, you'll need a PyPI [API token](https://test.pypi.org/help/#apitoken). 
Create one at https://test.pypi.org/manage/account/#api-tokens, setting the "Scope" to "Entire account". 
Don't close the page until you have copied and saved the token — you won't see that token again.

Now that you are registered, you can use twine to upload the distribution packages.
To install the `twine` package, type:
```bash
root_dir_iode> conda install twine
```

Once installed, run Twine to upload the archives under dist:
```bash
root_dir_iode>cd pyiode
pyiode> twine upload --repository testpypi dist/iode-<version>*
```
You will be prompted for a username and password. For the username, use `__token__`. 
For the password, use the token value, including the `pypi-` prefix:
```bash
Uploading distributions to https://test.pypi.org/legacy/
Enter your username: __token__
Uploading example_package_YOUR_USERNAME_HERE-0.0.1-py3-none-any.whl
100% ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ 8.2/8.2 kB • 00:01 • ?
Uploading example_package_YOUR_USERNAME_HERE-0.0.1.tar.gz
100% ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ 6.8/6.8 kB • 00:00 • ?
```

You can use pip to install your package and verify that it works
```bash
root_dir_iode> pip install --index-url https://test.pypi.org/simple/ --no-deps iode
```

To test the newly installed package, run *pytest* from the root directory:
```bash
pyiode> cd ..
root_dir_iode> python -m pytest --pyargs iode --doctest-modules --doctest-continue-on-failure --verbose
```

## Uploading the distribution archives to PyPI

See explanation [here](https://packaging.python.org/en/latest/tutorials/packaging-projects/#next-steps).

1. Register an account on https://pypi.org.
2. Use:
```bash
root_dir_iode>cd pyiode
pyiode> twine upload dist/iode-<version>* 
```
to upload the `iode` package and enter your credentials for the account you registered on PyPI.
3. Install the `iode` package from the PyPI using 
```bash
root_dir_iode> pip install iode
```

## How to overwrite pypi package when doing upload from command line?

"Overriding" a package on PyPI is officially not supported. 
But there is a trick that works: using *build numbers*.

The trick is to rename the files in the following pattern:
```
mypackage-x.y.z-py2.py3-none-any.whl
mypackage-x.y.z-1-py3-none-any.whl
mypackage-x.y.z-2-py3-none-any.whl
```
where *-1* or *-2* are *build numbers*. 

If pip finds all these files for the same release, it will pick the one with the highest 
build number. It also seems to work if it finds only a single file with a non-zero build number, 
so you can use that after you deleted the original.

This is very quickly mentioned in the [PEP 427 documentation](https://www.python.org/dev/peps/pep-0427/#file-name-convention)

Note: this trick has been found on StackOverflow [here](https://stackoverflow.com/a/63944201)

# GUI (Python)

Before to work on any issue related to the GUI (Python), you have to convert the 
Qt Designer files *.ui to Python scripts.
To do so, you have to run the Python script `convert_ui_files_to_py.py`: 
```bash
root_dir_iode> cd gui
gui> python convert_ui_files_to_py.py
```

For rapid testing, you may run the script `gui/run_test_gui.py`.

## Generating distribution archives

To create the [SDist tarfile](https://scikit-build-core.readthedocs.io/en/latest/build.html#sdist), type:
```bash
root_dir_iode> cd gui
gui> python -m build --sdist
```

Then, to create the [Wheel file](https://scikit-build-core.readthedocs.io/en/latest/build.html#wheel), type:
```bash
gui> python -m build --wheel
```

You can combine the two above process by typing:
```bash
gui> python -m build --sdist --wheel
```

## Testing the distribution archives

Once the SDist tarfile and Wheel files have been generated, the `iode-gui` package can be 
tested by installing it locally:
```bash
gui> pip install dist/<iode-gui-wheel-file>
```

Then, run *iode-gui* from any terminal:
```bash
root_dir_iode> iode-gui
```
which should open a window with the GUI of IODE.

## Uploading the distribution archives to TestPyPI

Run Twine to upload the archives under dist:
```bash
root_dir_iode>cd gui
gui> twine upload --repository testpypi dist/iode_gui-<version>*
```
You will be prompted for a username and password.

## Uploading the distribution archives to PyPI

Run Twine to upload the archives under dist:
```bash
root_dir_iode>cd gui
gui> twine upload dist/iode_gui-<version>* 
```

# Working On An Issue

To work on (an) issue(s), create a new local branch from the remote origin/master branch.
The name of the branch must follow the template: \<your initials\>\_\<keyword\>\_\<rest\> 
where `keyword` is:
- `gui` when working on the graphical user interface
- `python` when working on the Python binding for IODE
- `doc` when working on the user or dev documentation
- `release` when preparing a new release 

Each keyword triggers a specific job in the defined Github Actions workflows (see below).
If none of the keywords above is used, the C and C++ API will be built and tested.

**IMPORTANT**: Do not forget to update the change log file of the current version. 
The change log files for each version are located in the directory doc/source/changes.

# AI Coding Agents (Claude Code, ...)

AI coding agents read the file `CLAUDE.md` at the root of the repository. It summarises the 
architecture, the build and test commands and the conventions of the project.

**AI agents must never perform a release autonomously** (see the section 
*Releases are human-only* in `CLAUDE.md`). Releases are always done by a maintainer.

## Claude `iode` skill for IODE users

The directory `doc/iode_skill` contains the sources of a Claude skill that IODE users can copy into 
their own projects, so that Claude can write IODE reports (`.rep` files) and Python scripts using 
the `iode` package. To build it:
```bash
> cmake --preset windows-release
> cmake --build --preset windows-release --target iode_cython
> cmake --build --preset windows-release --target iode_skill
```
The output directory `out/build/windows-release/iode_skill` contains the package to give to the 
users, `iode_skill_<version>.zip`. The users need neither CMake nor Python: the package contains a 
Windows installer `install_iode_skill.bat` and the instructions `INSTALL.md`.

The files `doc/iode_skill/iode/examples/<name>.md` are generated from the notebooks 
`doc/source/tutorial/<name>.ipynb` (`getting_started`, `pandas`, `numpy` and `larray`): CMake 
regenerates them at the next build of any target each time a notebook is modified. Commit them 
together with the notebooks.

See `doc/iode_skill/README.md` for more details (installation in a user project, upload to claude.ai). 
The Claude Code skill `.claude/skills/maintain-iode-skill` helps maintaining these files.

## Blocking release commands for Claude Code

The rule above is enforced for Claude Code by the project settings file `.claude/settings.json`, 
which is committed in the repository. Its `permissions.deny` list contains patterns of commands 
that Claude Code always refuses to run, whatever the permission mode. For example:
```json
{
  "permissions": {
    "deny": [
      "Bash(git tag *)",
      "Bash(git push --tags*)",
      "Bash(twine *)",
      "PowerShell(twine *)"
    ]
  }
}
```
- Each rule has the form `<Tool>(<command pattern>)`, where `*` matches any sequence of characters.
- Every pattern is declared twice, once for the `Bash` tool and once for the `PowerShell` tool. 
  On Windows, Claude Code can run commands with either shell.
- The list currently blocks:
  - creating, deleting and pushing git tags;
  - `gh release`;
  - building packages: `python -m build`, `pip wheel`, `makepy.bat`, `conda build`;
  - publishing packages: `twine`, `anaconda`;
  - installing or upgrading Python packages: `pip install`, `python -m pip install`, 
    `conda install`, `conda create`, `conda update`, `conda env create/update` 
    (and the `mamba` equivalents). Developers install the required packages themselves 
    (see *Requirements* and *Preparing Python IODE Build* above).

### Adding or removing a rule

- **Adding a rule**: add a new pattern for both tools (`Bash(...)` and `PowerShell(...)`) to the 
  `deny` list in `.claude/settings.json`. Commit the change so it applies to every developer. 
  Claude Code reloads the file automatically; if a new rule is not picked up, restart Claude Code.
- **Removing a rule**: edit `.claude/settings.json`. A deny rule cannot be overridden by an `allow` 
  rule, nor by a personal `.claude/settings.local.json` file (which is ignored by git), because 
  deny rules always take precedence.
- **Checking a rule**: ask Claude Code to run a harmless command matching the rule 
  (e.g. `git tag --list`). It should answer that the permission has been denied.

Note: `git tag --list` is blocked too. To list the tags from Claude Code, use 
`git for-each-ref refs/tags` or `git describe --tags`.

### Limits

The deny rules match command patterns. They do not catch a release command hidden in a script or 
spelled in an unexpected way, so they are a safety net and not a complete barrier. 
Maintainers should also keep publishing credentials (PyPI/TestPyPI API tokens, `~/.pypirc`, 
the Anaconda login) out of reach of AI agents, and type the release commands themselves in 
their own terminal.

# Create A Release

**Releases are done by a maintainer only, never by an AI agent** (see *AI Coding Agents* above).
Run the commands below yourself in a terminal: they are blocked inside Claude Code.

## Before the release

1. Create a local branch based on `origin master` with the name containing the keyword `release`.
2. Build the *iode* Python package (see below) and install it locally. 
3. Rerun all Jupyter notebooks in the directory doc/source/tutorial (make sure that 
   the kernel is running with the version of *iode* to be released).
4. Commit your changes. 
5. Replace "In development" in the last change log file (directory doc/source/changes) by "Released on `<current date>`".
6. Commit your changes (the commit message should be something like `RELEASE: released version <tag>`)
7. Create an annotated tag on the new commit.
   The name of the tag is the name of the last change log file in doc/source/changes (`v<major>.<minor>.<patch>(-beta.<beta>)`).
   The annotation should be something like `RELEASE: release <tag> on <current date>`.

## Push The New Tag To Github

Push the tag to Github: git push origin <tag_name>.
Pushing a tag matching `v*.*.*` triggers the workflow `github-actions-release.yml` which creates a new release on Github.

## Buid and Test the Python packages

### Cleanup

Cleanup the pyiode/dist and gui/dist folder:
```bash
root_dir_iode> cd pyiode
pyiode> del dist\*
pyiode> cd ..
root_dir_iode> cd gui
gui> del dist\*
gui> cd ..
```

### Build

Build the *iode* package:
```bash
root_dir_iode> cd pyiode
pyiode> python -m build --sdist --wheel
```
and the *iode_gui* Python packages:
```bash
root_dir_iode> cd gui
gui> python -m build --sdist --wheel
```

### Test

To test the new versions of *iode*, first reinstall it using the new Wheel files:
```bash
root_dir_iode> cd pyiode
pyiode> pip uninstall iode
pyiode> pip install dist\iode-x.x.x-(...).whl
```
Then, test the installed package
```bash
pyiode> cd ..
root_dir_iode> python -m pytest --pyargs iode --doctest-modules --doctest-continue-on-failure --verbose
```

To test the new version of *iode-gui*, first reinstall from the new Wheel file:
```bash
root_dir_iode> cd gui
gui> pip uninstall iode-gui
gui> pip install dist\iode_gui-x.x.x-(...).whl
gui> cd ..
```

Then, test the command `iode-gui` from the terminal
```bash
root_dir_iode> iode-gui
```
The Graphical User Interface should show up.

## Upload the Python packages to PyPI

Upload the *iode* and *iode_gui* Python packages to PyPI:
```bash
pyiode> twine upload dist/iode-<version>*
```
```bash
gui> twine upload dist/iode_gui-<version>*
```

## Build and upload the conda packages

The script `meta.yaml` is used by conda-build to build the conda packages. 
The are located in the sub-directories *condarecipe/<package>* from the top directories *pyiode* and *gui*. First, make sure you have the conda-build tool installed on your system (*conda install conda-build*). 
The *iode-gui* conda package requires the *iode* conda package of the same version: build and upload 
the *iode* package first, then build and upload the *iode-gui* package.

To build the conda packages for *iode* and *iode_gui*, you have to open a *Developer Command Prompt* (Windows) and see:
```bash
  **********************************************************************
  ** Visual Studio 2022 Developer Command Prompt v17.14.0
  ** Copyright (c) 2022 Microsoft Corporation
  **********************************************************************

  C:\Program Files\Microsoft Visual Studio\2022\Community>
```

### Build the iode conda package

Run the following commands:
```bash 
C:\Program Files\Microsoft Visual Studio\2022\Community> cd <path-to-iode-repo>
root_dir_iode> cd pyiode
pyiode> conda build . --python=3.12 --no-anaconda-upload
```
The extension module `iode_cython.pyd` is built against the Python stable ABI (abi3), so a single 
*iode* conda package works with all Python versions >= the one used during the build. 
Build it once with the minimum supported Python version (3.12). The tests of the recipe only run with 
that version: also check the package in a Python 3.13 and a Python 3.14 environment.

To check that the conda package has been built correctly, you can run the following command:
```bash
root_dir_iode> conda install --use-local iode
```

### Upload the iode conda package

To upload the *iode* conda package to the Anaconda repository, run:
```bash
root_dir_iode> anaconda login
root_dir_iode> anaconda upload --user plan-be <path-to-miniconda>/conda-bld/win-64/iode-<version>-abi3_<build_number>.conda
```
where `<build_number>` is the value of `build/number` in pyiode/condarecipe/iode/meta.yaml.in.

### Build the iode-gui conda package

Once the *iode* conda package has been uploaded, build the conda package for the GUI:
```bash
root_dir_iode> cd gui
gui> conda build . -c plan-be --no-anaconda-upload
```
The *iode-gui* package requires the *iode* package of the same version, which is not available on the 
default channels: the `-c plan-be` option tells conda-build where to find it. 
To test the GUI with the local *iode* package before uploading it, pass instead the folder in which 
it has been built (see the `conda build` output of the *iode* package):
```bash
gui> conda build . -c <path-to-miniconda>/conda-bld --no-anaconda-upload
```

To check that the conda package has been built correctly, you can run the following command:
```bash
root_dir_iode> conda install --use-local iode-gui
```

### Upload the iode-gui conda package

To upload the *iode-gui* conda package to the Anaconda repository, run:
```bash
root_dir_iode> anaconda upload --user plan-be <path-to-miniconda>/conda-bld/noarch/iode-gui-<version>-py*.conda
```

## After the release

1. Update the version number in the root CMakeLists.txt file (in project(...)). Check that the version has been updated everywhere in the project.
2. In the directory doc/source/changes, create a copy of the template.rst.inc file and named it as <next_version_tag>.rst.inc.
3. Add the line `.. include:: ./changes/<next_version_tag>.rst.inc` at the top of the list in the changes.rst file in the directory doc/source.
4. Commit the changes.
5. Create a Pull Request and push to master.

# Github Actions

The Github Actions workflows for IODE are defined in the directory ./.github/workflows.

The workflow ./.github/workflows/github-actions-pull-request.yml is run on each pull request. 
Its jobs call the reusable workflows below according to keywords present in the name of the 
source branch of the pull request:
- `build_and_test` (github-actions-build-and-test.yml) -> builds and tests the C/C++ API (Debug mode, 
  plus a job with the sanitizer). NOT triggered if the branch name contains the word `gui`, `python`, `doc` or `release`
- `build_python` (github-actions-python.yml) -> builds and tests the Python API (Release mode).
  Triggered if the branch name contains the word `python`
- `build_gui` (github-actions-gui.yml) -> tests the GUI. Triggered if the branch name contains the word `gui`
- `build_doc` (github-actions-doc.yml) -> builds the user documentation. Triggered if the branch name contains the word `doc`

The workflow ./.github/workflows/github-actions-release.yml is triggered when a tag `v*.*.*` 
is pushed and creates a new release on Github.

# Troubleshooting

## VS Code - IntelliSense

The IntelliSense feature (= autocomplete for C/C++) of VS Code may not be able to find where the headers files of the 
std and Qt libraries are located. 

First, add a `c_cpp_properties.json` file as indicated in the documentation for 
[developing with the C/C++ compiler MSVC with VS Code](https://code.visualstudio.com/docs/cpp/config-msvc#_cc-configurations).

Then, in the `c_cpp_properties.json` file:

1. add the following content for `includePath`:
```
	"includePath": [
        "${workspaceFolder}/**",
        "${workspaceFolder}",
        "${workspaceFolder}/scr4",
        "C:/Qt/6.4.2/msvc2019_64/include",
        "C:/Qt/6.4.2/msvc2019_64/include/QtCore",
        "C:/Qt/6.4.2/msvc2019_64/include/QtGui",
        "C:/Qt/6.4.2/msvc2019_64/include/QtWidgets",
        "C:/Qt/6.4.2/msvc2019_64/include/QtCharts",
        "C:/Qt/6.4.2/msvc2019_64/include/QtPrintSupport"
  ],
```
You may have to adapt the path to the Qt libraries depending on where those libraries are installed on your computer.

2. Update the value of `configurationProvider` and `compilerPath`. To find the path to your MSVC compiler, open a 
`Developer Command Prompt` and type:
```
> where cl
C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\14.38.33130\bin\Hostx64\x64\cl.exe
```

3. Restart VS Code
