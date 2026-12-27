@echo off
setlocal
cd /d "%~dp0"
chcp 65001 >nul
if exist "kp.exe" (
  kp.exe
) else if exist "x64\Release\kp.exe" (
  "x64\Release\kp.exe"
) else if exist "x64\Debug\kp.exe" (
  "x64\Debug\kp.exe"
) else (
  echo Build kp.slnx in Visual Studio for x64 first.
)
pause
