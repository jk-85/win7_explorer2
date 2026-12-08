@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Usage: build-installer.cmd [full-path-to-makensis.exe]
rem The script packages the existing bundled Explorer2.exe; rebuild it first after source changes.
set "MAKENSIS="
if not "%~1"=="" set "MAKENSIS=%~f1"
pushd "%~dp0" || exit /b 1
if defined MAKENSIS goto check_compiler
if defined NSIS_HOME if exist "%NSIS_HOME%\makensis.exe" set "MAKENSIS=%NSIS_HOME%\makensis.exe"
if not defined MAKENSIS if exist "%ProgramFiles(x86)%\NSIS\makensis.exe" set "MAKENSIS=%ProgramFiles(x86)%\NSIS\makensis.exe"
if not defined MAKENSIS if exist "%ProgramFiles%\NSIS\makensis.exe" set "MAKENSIS=%ProgramFiles%\NSIS\makensis.exe"
if not defined MAKENSIS for %%I in (makensis.exe) do set "MAKENSIS=%%~$PATH:I"
:check_compiler
if not defined MAKENSIS goto missing_compiler
if not exist "%MAKENSIS%" goto missing_compiler
rem Let the NSIS preprocessor enforce version 3.08. No nested cmd.exe or FOR /F.
echo Using "%MAKENSIS%"
if not exist "bin\Explorer2.exe" (
    echo ERROR: Bundled Explorer2.exe is missing. Build the release first. 1>&2
    goto failed
)
if not exist "installer\Explorer2.nsi" goto failed
rem Remove the old output before invoking NSIS; the .nsi checks its compiler version.
if exist "bin\Explorer2-Setup-x64.exe" del /q "bin\Explorer2-Setup-x64.exe"
if exist "bin\Explorer2-Setup-x64.exe" (
    echo ERROR: Cannot replace the previous installer. 1>&2
    goto failed
)
"%MAKENSIS%" /V3 "installer\Explorer2.nsi"
if errorlevel 1 goto failed_compile
if not exist "bin\Explorer2-Setup-x64.exe" goto failed_compile
echo Installer created: "%CD%\bin\Explorer2-Setup-x64.exe"
popd
exit /b 0
:missing_compiler
echo ERROR: NSIS 3.08 makensis.exe not found. Install NSIS or supply its full path. 1>&2
goto failed
:failed_compile
if exist "bin\Explorer2-Setup-x64.exe" del /q "bin\Explorer2-Setup-x64.exe"
echo ERROR: Installer compilation failed. 1>&2
:failed
popd
exit /b 1
