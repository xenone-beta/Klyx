@echo off
cd /d "%~dp0"
title Klyx 1.4.0
echo K L Y X     /     1.4.0     /     Windows x64
echo.
".\klyx.exe" install
if errorlevel 1 pause
