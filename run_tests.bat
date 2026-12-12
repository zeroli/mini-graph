@echo off
REM build and run all tests
cmake -S %~dp0 -B %~dp0build -G Ninja >nul || exit /b 1
cmake --build %~dp0build || exit /b 1
%~dp0build\tests\minigraph_tests.exe %*
