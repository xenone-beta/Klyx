@echo off
setlocal
cd /d "%~dp0"
title Klyx 1.4.0  /  Quick check
chcp 65001 >nul
echo.
echo   K L Y X                                     1.4.0
echo   -------------------------------------------------
echo.
echo   01    Native compiler check
".\klyx.exe" --version || goto fail
".\klyx.exe" check Samples\features140.kx --native || goto fail
echo.
echo   02    Task isolation and completion
".\klyx.exe" run --native Samples\workers130.kx || goto fail
echo.
echo   03    Build and run a standalone program
".\klyx.exe" build --native Samples\syntax140.kx -o build\Example.exe || goto fail
".\build\Example.exe" || goto fail
echo.
echo   All checks passed. Open Guide.html to continue.
pause
exit /b 0
:fail
echo.
echo   Check failed. See the message above.
pause
exit /b 1
