@echo off
chcp 65001 >nul
set TCC=C:\Users\lugov\Videos\aline\tools\tcc\tcc\tcc.exe
set SRC_DIR=src
set INCLUDE_DIR=include

echo Building RUPT Bot CLI...
"%TCC%" -o rupt-bot.exe %SRC_DIR%\main.c %SRC_DIR%\core\core.c %SRC_DIR%\cmd\cmd_auth.c %SRC_DIR%\cmd\cmd_bot.c %SRC_DIR%\cmd\cmd_manage.c %SRC_DIR%\cmd\cmd_build.c %SRC_DIR%\cmd\cmd_deploy.c %SRC_DIR%\cmd\cmd_diag.c -I %INCLUDE_DIR%
if errorlevel 1 (
    echo Build failed.
    pause
    exit /b 1
)
echo Build successful: rupt-bot.exe
