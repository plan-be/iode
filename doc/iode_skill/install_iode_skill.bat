@echo off
rem ==========================================================================
rem  Installs the Claude "iode" skill (no Python or CMake needed).
rem
rem  Usage:
rem    install_iode_skill.bat <project_folder>
rem        copies the skill to <project_folder>\.claude\skills\iode\ and
rem        CLAUDE.md to <project_folder>\ (only if there is no CLAUDE.md yet)
rem    install_iode_skill.bat --user
rem        copies the skill to %USERPROFILE%\.claude\skills\iode\
rem        (the skill is then available in all your projects)
rem    install_iode_skill.bat
rem        (or double-click) asks for the project folder
rem
rem  This file must stay next to the folder "iode" and the file "CLAUDE.md".
rem ==========================================================================
setlocal

set "SRC=%~dp0"
if not exist "%SRC%iode\SKILL.md" (
    echo ERROR: the folder "iode" with the file SKILL.md was not found next to this script.
    goto :error
)

set "TARGET=%~1"
if "%TARGET%"=="" (
    set /p "TARGET=Folder of your project (or --user for all your projects): "
)
if "%TARGET%"=="" (
    echo ERROR: no folder given.
    goto :error
)

if /i "%TARGET%"=="--user" (
    set "SKILLS_DIR=%USERPROFILE%\.claude\skills"
    set "PROJECT_DIR="
) else (
    if not exist "%TARGET%\" (
        echo ERROR: the folder "%TARGET%" does not exist.
        goto :error
    )
    for %%I in ("%TARGET%") do set "PROJECT_DIR=%%~fI"
)
if defined PROJECT_DIR set "SKILLS_DIR=%PROJECT_DIR%\.claude\skills"

rem ---- copy the skill (an existing copy is replaced) ----
if exist "%SKILLS_DIR%\iode\" rmdir /s /q "%SKILLS_DIR%\iode"
robocopy "%SRC%iode" "%SKILLS_DIR%\iode" /E /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 (
    echo ERROR: could not copy the skill to "%SKILLS_DIR%\iode".
    goto :error
)
echo The iode skill has been installed in "%SKILLS_DIR%\iode".

rem ---- copy CLAUDE.md (never overwrite an existing one) ----
if defined PROJECT_DIR (
    if exist "%PROJECT_DIR%\CLAUDE.md" (
        echo "%PROJECT_DIR%\CLAUDE.md" already exists and has not been changed.
        echo Copy the content of "%SRC%CLAUDE.md" into it if needed.
    ) else (
        copy "%SRC%CLAUDE.md" "%PROJECT_DIR%\CLAUDE.md" >nul
        echo "%PROJECT_DIR%\CLAUDE.md" has been created.
    )
)
goto :end

:error
endlocal
if "%~1"=="" pause
exit /b 1

:end
endlocal
if "%~1"=="" pause
exit /b 0
