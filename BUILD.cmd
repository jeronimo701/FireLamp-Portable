@echo off
setlocal
chcp 65001 >nul
set "builder_args=%*"
if "%~1"=="" set "builder_args=--menu"
set "PYTHONIOENCODING=utf-8"
set "PYTHONUTF8=1"
if exist "%~dp0..\FireLamp_Portable_ESP8266\tools\python\python.exe" goto use_bundle
where py >nul 2>nul
if not errorlevel 1 goto use_py
where python >nul 2>nul
if not errorlevel 1 goto use_python
echo Use FireLamp_Portable_ESP8266 for a fully offline build. See FORK_SETUP_RU.txt.
set "build_result=1"
goto done
:use_bundle
set "PLATFORMIO_CORE_DIR=%~dp0..\FireLamp_Portable_ESP8266\tools\platformio"
"%~dp0..\FireLamp_Portable_ESP8266\tools\python\python.exe" "%~dp0build.py" %builder_args%
set "build_result=%errorlevel%"
goto done
:use_py
py -3 "%~dp0build.py" %builder_args%
set "build_result=%errorlevel%"
goto done
:use_python
python "%~dp0build.py" %builder_args%
set "build_result=%errorlevel%"
:done
echo.
if not defined FIRELAMP_NO_PAUSE pause
exit /b %build_result%
