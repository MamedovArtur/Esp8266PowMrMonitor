@echo off
setlocal
"%~dp0..\.venv\Scripts\python.exe" "%~dp0flash.py" %*
exit /b %errorlevel%
