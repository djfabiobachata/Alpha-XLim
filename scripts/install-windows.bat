@echo off
REM Alpha XLim - manual installer for Windows (VST3). Right click > "Run as administrator".
set "DEST=%CommonProgramFiles%\VST3"
if not exist "%DEST%" mkdir "%DEST%"
if exist "%DEST%\Alpha XLim.vst3" rmdir /s /q "%DEST%\Alpha XLim.vst3"
xcopy "%~dp0Alpha XLim.vst3" "%DEST%\Alpha XLim.vst3\" /E /I /Y >nul
if errorlevel 1 (
  echo.
  echo ERROR: copy failed. Right click this file and choose "Run as administrator".
  pause
  exit /b 1
)
echo.
echo Alpha XLim VST3 installed in: %DEST%
echo Rescan your plug-ins (FL Studio: Options - Manage plugins - Find more plugins).
pause
