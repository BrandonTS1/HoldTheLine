@echo off
setlocal
cd /d "%~dp0"
go build -ldflags "-H windowsgui -s -w" -o HoldTheLineUpdater.exe .
if errorlevel 1 exit /b 1
copy /Y HoldTheLineUpdater.exe "..\..\Binaries\Win64\HoldTheLineUpdater.exe" >nul
echo Built HoldTheLineUpdater.exe
