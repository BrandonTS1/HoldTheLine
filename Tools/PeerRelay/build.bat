@echo off
setlocal
cd /d "%~dp0"
go mod tidy
if errorlevel 1 exit /b 1
go build -ldflags "-H windowsgui -s -w" -o HoldTheLineRelay.exe .
if errorlevel 1 exit /b 1
copy /Y HoldTheLineRelay.exe "..\..\Binaries\Win64\HoldTheLineRelay.exe" >nul
echo Built HoldTheLineRelay.exe
