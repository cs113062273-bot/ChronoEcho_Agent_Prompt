@echo off
REM 執行遊戲（DLL 已由 build.bat / make dist 複製到這個資料夾）
cd /d "%~dp0"
start "" ChronoEcho.exe
