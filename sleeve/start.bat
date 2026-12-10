@echo off
title SLEEVE - YouTube to MP3
cd /d "%~dp0"

set "PY="
where py >nul 2>nul && set "PY=py -3"
if not defined PY (
  where python >nul 2>nul && set "PY=python"
)
if not defined PY (
  echo.
  echo  Python was not found.
  echo  Install it from https://www.python.org/downloads/
  echo  and tick "Add python.exe to PATH" during setup. Then run this again.
  echo.
  pause
  exit /b 1
)

if not exist "venv\Scripts\python.exe" (
  echo.
  echo  First run: setting things up. This takes a minute or two...
  echo.
  %PY% -m venv venv
  if errorlevel 1 ( echo  Could not create the Python environment. & pause & exit /b 1 )
  "venv\Scripts\python.exe" -m pip install --disable-pip-version-check -q --upgrade pip
  "venv\Scripts\python.exe" -m pip install --disable-pip-version-check -r requirements.txt
  if errorlevel 1 ( echo  Installing packages failed. Check your internet connection and try again. & pause & exit /b 1 )
) else (
  echo  Checking for updates...
  "venv\Scripts\python.exe" -m pip install --disable-pip-version-check -q -r requirements.txt
  "venv\Scripts\python.exe" -m pip install --disable-pip-version-check -q -U "yt-dlp[default]"
)

"venv\Scripts\python.exe" server.py %*
pause
