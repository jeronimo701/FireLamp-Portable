@echo off
setlocal
"%~dp0..\tools\python\python.exe" -I "%~dp0install.py" apply
set "rc=%errorlevel%"
pause
exit /b %rc%
