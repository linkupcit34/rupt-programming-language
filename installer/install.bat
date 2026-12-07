@echo off
chcp 65001 >nul
:: RUPT Installer wrapper
:: Запуск красивого установщика на PowerShell

echo.
echo  Запуск установщика RUPT...
echo.

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1"

pause
