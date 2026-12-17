@echo off
setlocal
cd /d "%~dp0"
set "PATH=C:\msys64\mingw64\bin;%PATH%"
set "LANG=C"
set "LC_ALL=C"
g++ -std=c++20 -Wall -O2 -static -s -municode -mwindows main.cpp -o AgCut.exe -lmfplay -lmfplat -lmfuuid -lole32 -lcomctl32 -lcomdlg32 -lshell32 -lgdi32 -luuid
if errorlevel 1 pause
