@echo off
rem Copies the built Tidewire.vst3 into the system VST3 folder so FL Studio finds it. Close FL Studio first.
rem Windows asks for administrator permission because that folder is in Program Files.
rem Optional: install-plugin.bat "D:\My VST3" copies it into that folder instead, without administrator permission.
setlocal
set "SRC=%~dp0Tidewire.vst3"
if not exist "%SRC%" set "SRC=%~dp0build\Tidewire_artefacts\Release\VST3\Tidewire.vst3"
if not exist "%SRC%" (
  echo Tidewire.vst3 not found. Unzip the whole download first, then run this from the unzipped folder.
  pause
  exit /b 1
)
if not "%~1"=="" (
  set "DST=%~1\Tidewire.vst3"
  goto copy
)
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
set "COMMON=%CommonProgramW6432%"
if "%COMMON%"=="" set "COMMON=%CommonProgramFiles%"
set "DST=%COMMON%\VST3\Tidewire.vst3"
:copy
"%SystemRoot%\System32\tasklist.exe" /fi "imagename eq FL64.exe" 2>nul | "%SystemRoot%\System32\find.exe" /i "FL64.exe" >nul
if not errorlevel 1 (
  echo FL Studio is still open. Close it, then run this again.
  pause
  exit /b 1
)
robocopy "%SRC%" "%DST%" /MIR /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 (
  echo INSTALL FAILED - could not copy to %DST%
  pause
  exit /b 1
)
echo Installed: %DST%
echo In FL Studio: Options, Manage plugins, Find installed plugins. Then add Tidewire as a generator.
pause
exit /b 0
