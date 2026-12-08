@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Rebuild Explorer2 from source and create the NSIS 3.08 installer.
rem Optional first argument: full path to makensis.exe.
pushd "%~dp0" || exit /b 1
call build-windows.cmd
if errorlevel 1 goto failed
call build-installer.cmd %*
if errorlevel 1 goto failed
popd
exit /b 0
:failed
popd
exit /b 1
