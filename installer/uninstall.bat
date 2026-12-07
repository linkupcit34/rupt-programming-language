@echo off
:: RUPT Uninstaller wrapper

echo.
echo  Удаление RUPT...
echo.

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1"

pause
