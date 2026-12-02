@echo off
setlocal EnableDelayedExpansion
title ERROR-LINK flasher (ESP32-C3 OLED)
rem ===========================================================================
rem  flash.bat: puts ERROR-LINK on an ESP32-C3 board with the 0.42" OLED over USB.
rem  Only needed once per board: after this the board gets new code from error.blue.
rem  Erases the board first. Needs no key presses; everything goes into flash-log.txt.
rem    flash.bat          finds the board's COM port by itself (only one ESP plugged in)
rem    flash.bat COM7     uses COM7
rem ===========================================================================
cd /d "%~dp0"
set "LOG=%~dp0flash-log.txt"
>"%LOG%" echo ERROR-LINK flash  %date% %time%
for %%f in (bootloader.bin partitions.bin boot_app0.bin link.bin findport.ps1) do (
  if not exist "%%f" ( >>"%LOG%" echo %%f is missing & goto fail )
)

rem ---- find esptool (the Arduino IDE's, or next to this file, or pip's)
set ESPTOOL=
if exist "%~dp0esptool.exe" set "ESPTOOL=%~dp0esptool.exe"
if not defined ESPTOOL (
  for /d %%d in ("%LOCALAPPDATA%\Arduino15\packages\esp32\tools\esptool_py\*") do (
    if exist "%%d\esptool.exe" set "ESPTOOL=%%d\esptool.exe"
  )
)
if not defined ESPTOOL ( py -m esptool version >nul 2>&1 && set "ESPTOOL=py -m esptool" )
if not defined ESPTOOL ( python -m esptool version >nul 2>&1 && set "ESPTOOL=python -m esptool" )
if not defined ESPTOOL ( >>"%LOG%" echo NO ESPTOOL FOUND & goto fail )
if exist "%ESPTOOL%" ( set "RUN="%ESPTOOL%"" ) else ( set "RUN=%ESPTOOL%" )
>>"%LOG%" echo esptool: %ESPTOOL%

rem ---- the board's port: the one Espressif USB device (VID 303A) plugged in
set "PORT=%~1"
if not defined PORT (
  for /f "usebackq delims=" %%p in (`powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0findport.ps1"`) do set "PORT=%%p"
)
>>"%LOG%" echo port: %PORT%
if "%PORT%"=="NONE" ( >>"%LOG%" echo NO ESP BOARD FOUND: plug it in with a data cable & goto fail )
if "%PORT:~0,4%"=="MANY" ( >>"%LOG%" echo MORE THAN ONE ESP BOARD PLUGGED IN: unplug the others, or run flash.bat COMx & goto fail )

echo.
echo  ERROR-LINK ^> ESP32-C3 on %PORT%  (erase + write, about 30 seconds)
echo.
%RUN% --chip esp32c3 --port %PORT% --baud 921600 write_flash -e 0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 link.bin >> "%LOG%" 2>&1
if errorlevel 1 (
  >>"%LOG%" echo FLASH FAILED. Try: hold BOOT, press and let go of RST, let go of BOOT, run flash.bat again.
  goto fail
)
>>"%LOG%" echo RESULT: OK. The board restarts and shows PHONE SETUP.
type "%LOG%"
timeout /t 25 >nul
exit /b 0
:fail
>>"%LOG%" echo RESULT: FAILED
type "%LOG%"
timeout /t 60 >nul
exit /b 1
