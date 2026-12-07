# RUPT Uninstaller
# ================

# Настройка кодировки UTF-8 для кириллицы
[Console]::OutputEncoding = [System.Text.UTF8Encoding]::UTF8
[Console]::InputEncoding = [System.Text.UTF8Encoding]::UTF8
$OutputEncoding = [System.Text.UTF8Encoding]::UTF8

$COLOR_RESET = [char]27 + "[0m"
$COLOR_BOLD = [char]27 + "[1m"
$COLOR_RED = [char]27 + "[31m"
$COLOR_GREEN = [char]27 + "[32m"
$COLOR_YELLOW = [char]27 + "[33m"
$COLOR_CYAN = [char]27 + "[36m"

Write-Host ""
Write-Host "  $COLOR_RED╔══════════════════════════════════════════╗$COLOR_RESET"
Write-Host "  $COLOR_RED║$COLOR_RESET   RUPT Uninstaller / Деинсталлятор   $COLOR_RED║$COLOR_RESET"
Write-Host "  $COLOR_RED╚═══════════════════════════════════════════╝$COLOR_RESET"
Write-Host ""

$defaultPath = "$env:LOCALAPPDATA\Rupt"
Write-Host "  $COLOR_YELLOW?$COLOR_RESET Путь установки ($defaultPath): " -NoNewline
$userPath = Read-Host
if ([string]::IsNullOrWhiteSpace($userPath)) { $installPath = $defaultPath } else { $installPath = $userPath }

if (-not (Test-Path $installPath)) {
    Write-Err "Директория не найдена: $installPath"
    Read-Host "Нажмите Enter для выхода"
    exit 1
}

Write-Host ""
Write-Host "  Удаление: $installPath"
Remove-Item $installPath -Recurse -Force

# Удаляем из PATH (Machine)
$binPath = Join-Path $installPath "bin"
$currentPath = [Environment]::GetEnvironmentVariable("Path", [EnvironmentVariableTarget]::Machine)
if ($currentPath -like "*$binPath*") {
    $newPath = $currentPath -replace [regex]::Escape(";$binPath"), ""
    $newPath = $newPath -replace [regex]::Escape($binPath + ";"), ""
    [Environment]::SetEnvironmentVariable("Path", $newPath, [EnvironmentVariableTarget]::Machine)
    Write-Host "  Удалено из PATH"
}

Write-Host ""
Write-Host "  $COLOR_GREENГотово. RUPT удалён.$COLOR_RESET"
Write-Host ""
