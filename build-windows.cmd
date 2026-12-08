@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Rebuild both x64 executables on Windows 7 SP1; requires Clang/LLD and Python 3.8.
pushd "%~dp0" || exit /b 1
if not defined LLVM_BIN if exist "%ProgramFiles%\LLVM\bin\clang.exe" set "LLVM_BIN=%ProgramFiles%\LLVM\bin"
if not defined LLVM_BIN if exist "%ProgramFiles(x86)%\LLVM\bin\clang.exe" set "LLVM_BIN=%ProgramFiles(x86)%\LLVM\bin"
rem PYTHON_EXE may point to a specific installed python.exe (without embedded quotes).
if defined PYTHON_EXE goto explicit_python
py -3.8 -c "import sys" >nul 2>nul
if not errorlevel 1 goto python_launcher
python.exe -c "import sys; sys.exit(0 if sys.version_info[:2] == (3,8) else 1)" >nul 2>nul
if errorlevel 1 goto missing_python
python.exe "scripts\build-windows.py" %*
goto result
:python_launcher
py -3.8 "scripts\build-windows.py" %*
goto result
:explicit_python
"%PYTHON_EXE%" "scripts\build-windows.py" %*
goto result
:missing_python
echo ERROR: Python 3.8 is required for the Windows 7 source build. 1>&2
echo Install Python 3.8.10 or set PYTHON_EXE to its full path. 1>&2
popd
exit /b 1
:result
set "BUILD_RESULT=%ERRORLEVEL%"
popd
exit /b %BUILD_RESULT%
