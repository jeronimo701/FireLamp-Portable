@echo off
setlocal
"%~dp0..\tools\python\python.exe" -I "%~dp0install.py" undo
set "rc=%errorlevel%"
pause
exit /b %rc%
