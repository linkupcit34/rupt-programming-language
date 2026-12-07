@echo off
chcp 65001 >nul
set GPP=g++
set SRC_DIR=src\agent
set INCLUDE_DIR=include

echo Building Duzzter Runtime Agent...
"%GPP%" -std=c++17 -o duzzter-agent.exe %SRC_DIR%\agent_main.cpp %SRC_DIR%\agent.cpp -I %INCLUDE_DIR% -lws2_32 -lwininet
if errorlevel 1 (
    echo Build failed.
    pause
    exit /b 1
)
echo Build successful: duzzter-agent.exe
