@echo off
setlocal
"%~dp0..\.venv\Scripts\python.exe" "%~dp0build.py" %*
exit /b %errorlevel%
