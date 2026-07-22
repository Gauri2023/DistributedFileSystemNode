@echo off
REM ============================================================
REM Build and run the distributed key-value loading system
REM ============================================================
REM Usage: build_and_run.bat [config_file]
REM Requires: Visual Studio Developer Command Prompt or cl.exe in PATH
REM ============================================================

set CONFIG_FILE=%1
if "%CONFIG_FILE%"=="" set CONFIG_FILE=cluster.cfg

set BUILD_DIR=build
set EXECUTABLE=dkv_loader.exe

echo === Building ===
if not exist %BUILD_DIR% mkdir %BUILD_DIR%

cl /std:c++14 /EHsc /O2 /Fe:%BUILD_DIR%\%EXECUTABLE% ^
    config.cpp data_generator.cpp node.cpp main.cpp

if %ERRORLEVEL% neq 0 (
    echo Build FAILED
    exit /b 1
)

echo Build successful: %BUILD_DIR%\%EXECUTABLE%
echo.
echo === Running with config: %CONFIG_FILE% ===
%BUILD_DIR%\%EXECUTABLE% %CONFIG_FILE%