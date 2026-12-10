#!/usr/bin/env bash
# SLEEVE launcher for macOS / Linux
cd "$(dirname "$0")"
if [ ! -x venv/bin/python ]; then
  echo "First run: setting things up..."
  python3 -m venv venv || { echo "Could not create a Python venv (is python3 installed?)"; exit 1; }
  venv/bin/python -m pip install --disable-pip-version-check -q --upgrade pip
  venv/bin/python -m pip install --disable-pip-version-check -r requirements.txt || exit 1
else
  echo "Checking for updates..."
  venv/bin/python -m pip install --disable-pip-version-check -q -r requirements.txt
  venv/bin/python -m pip install --disable-pip-version-check -q -U "yt-dlp[default]"
fi
exec venv/bin/python server.py "$@"
