# RUPT Installer — красивый установщик для Windows
# ==================================================

# Настройка кодировки UTF-8 для кириллицы
[Console]::OutputEncoding = [System.Text.UTF8Encoding]::UTF8
[Console]::InputEncoding = [System.Text.UTF8Encoding]::UTF8
$OutputEncoding = [System.Text.UTF8Encoding]::UTF8

# Цвета консоли
$COLOR_RESET = [char]27 + "[0m"
$COLOR_BOLD = [char]27 + "[1m"
$COLOR_CYAN = [char]27 + "[36m"
$COLOR_GREEN = [char]27 + "[32m"
$COLOR_YELLOW = [char]27 + "[33m"
$COLOR_RED = [char]27 + "[31m"
$COLOR_MAGENTA = [char]27 + "[35m"
$COLOR_BLUE = [char]27 + "[34m"

function Write-Header {
    Clear-Host
    Write-Host ""
    Write-Host "  $COLOR_CYAN╔═════════════════════════════════════════════════════╗$COLOR_RESET" -NoNewline
    Write-Host ""
    Write-Host "  $COLOR_CYAN║$COLOR_RESET     $COLOR_BOLD$COLOR_MAGENTA R  U  P  T   B  O  T   C  L I$COLOR_RESET     $COLOR_CYAN║$COLOR_RESET" -NoNewline
    Write-Host ""
    Write-Host "  $COLOR_CYAN║$COLOR_RESET      Движок и интерпретатор языка RUPT      $COLOR_CYAN║$COLOR_RESET" -NoNewline
    Write-Host ""
    Write-Host "  $COLOR_CYAN║$COLOR_RESET   Авторы: nixx, about   |   Duzzter Infra   $COLOR_CYAN║$COLOR_RESET" -NoNewline
    Write-Host ""
    Write-Host "  $COLOR_CYAN╚══════════════════════════════════════════════════════╝$COLOR_RESET"
    Write-Host ""
}

function Write-Step {
    param($Text)
    Write-Host ""
    Write-Host "  $COLOR_BLUE▶$COLOR_RESET $Text" -ForegroundColor Cyan
}

function Write-Ok {
    param($Text)
    Write-Host "    $COLOR_GREEN✓$COLOR_RESET $Text" -ForegroundColor Green
}

function Write-Warn {
    param($Text)
    Write-Host "    $COLOR_YELLOW⚠$COLOR_RESET $Text" -ForegroundColor Yellow
}

function Write-Err {
    param($Text)
    Write-Host "    $COLOR_RED✗$COLOR_RESET $Text" -ForegroundColor Red
}

function Write-Info {
    param($Text)
    Write-Host "      $Text" -ForegroundColor Gray
}

function Show-Progress {
    param($Current, $Total, $Label)
    $percent = [int](($Current / $Total) * 100)
    $barLength = 30
    $filled = [int]($barLength * $percent / 100)
    $bar = ("█" * $filled) + ("░" * ($barLength - $filled))
    Write-Host "    $COLOR_CYAN[$bar]$COLOR_RESET $percent%  $Label" -NoNewline
    Write-Host ""
}

# ==================================================
# Шаг 1: Заголовок
# ==================================================
Write-Header

# ==================================================
# Шаг 2: Выбор места установки
# ==================================================
$defaultPath = "$env:LOCALAPPDATA\Rupt"
Write-Host "  $COLOR_YELLOW?$COLOR_RESET Путь установки ($defaultPath): " -NoNewline
$userPath = Read-Host
if ([string]::IsNullOrWhiteSpace($userPath)) {
    $installPath = $defaultPath
} else {
    $installPath = $userPath
}

$binPath = Join-Path $installPath "bin"
$stdPath = Join-Path $installPath "std"
$regPath = Join-Path $installPath "registry"
$bricksPath = Join-Path $installPath "bricks"

Write-Host ""
Write-Host "  $COLOR_BLUE●$COLOR_RESET Путь: $installPath"
Write-Host "  $COLOR_BLUE●$COLOR_RESET Bin:  $binPath"

# ==================================================
# Шаг 3: Проверка исходных файлов
# ==================================================
Write-Header
Write-Step "Проверка исходных файлов..."

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
$srcBin = Join-Path $scriptDir "rupt.exe"
$srcBrick = Join-Path $scriptDir "brick.exe"
$srcStd = Join-Path $scriptDir "std"
$srcReg = Join-Path $scriptDir "registry"
$srcBricks = Join-Path $scriptDir "bricks"

$missing = @()
if (-not (Test-Path $srcBin)) { $missing += "rupt.exe" }
if (-not (Test-Path $srcBrick)) { $missing += "brick.exe" }

if ($missing.Count -gt 0) {
    Write-Err "Не найдены файлы: $($missing -join ', ')"
    Write-Host ""
    Write-Host "  Положите install.exe рядом с rupt.exe и brick.exe"
    Write-Host ""
    Read-Host "Нажмите Enter для выхода"
    exit 1
}

Write-Ok "Исходные файлы найдены"

# ==================================================
# Шаг 4: Создание директорий
# ==================================================
Write-Header
Write-Step "Создание директорий..."

$dirs = @($installPath, $binPath, $stdPath, $regPath, $bricksPath)
$i = 0
foreach ($d in $dirs) {
    $i++
    Show-Progress $i $dirs.Count "Создание $d"
    if (-not (Test-Path $d)) {
        New-Item -ItemType Directory -Path $d -Force | Out-Null
        Write-Ok "Создано: $d"
    } else {
        Write-Info "Уже существует: $d"
    }
}

# ==================================================
# Шаг 5: Копирование файлов
# ==================================================
Write-Header
Write-Step "Копирование файлов..."

$copyItems = @(
    @{src=$srcBin; dst=$binPath; name="rupt.exe"},
    @{src=$srcBrick; dst=$binPath; name="brick.exe"}
)
$i = 0
foreach ($item in $copyItems) {
    $i++
    Show-Progress $i $copyItems.Count "Копирование $($item.name)..."
    Copy-Item $item.src -Destination $item.dst -Force
    Write-Ok "Скопировано: $($item.name) → $($item.dst)"
}

# Копируем std, registry, bricks если есть
$dirCopy = @(
    @{src=$srcStd; dst=$stdPath; name="std"},
    @{src=$srcReg; dst=$regPath; name="registry"},
    @{src=$srcBricks; dst=$bricksPath; name="bricks"}
)
foreach ($dc in $dirCopy) {
    if (Test-Path $dc.src) {
        Copy-Item $dc.src -Destination $dc.dst -Recurse -Force
        Write-Ok "Скопировано: $($dc.name)/"
    }
}

# ==================================================
# Шаг 6: PATH
# ==================================================
Write-Header
Write-Step "Настройка PATH..."

$currentPath = [Environment]::GetEnvironmentVariable("Path", [EnvironmentVariableTarget]::Machine)
if ($currentPath -notlike "*$binPath*") {
    $newPath = $currentPath + ";" + $binPath
    [Environment]::SetEnvironmentVariable("Path", $newPath, [EnvironmentVariableTarget]::Machine)
    Write-Ok "Добавлено в PATH (Machine): $binPath"
    Write-Warn "Перезапустите терминал, чтобы изменения вступили в силу"
} else {
    Write-Ok "PATH уже настроен"
}

# ==================================================
# Шаг 7: Готово
# ==================================================
Write-Header
Write-Host "  $COLOR_GREEN╔══════════════════════════════════════════════════════╗$COLOR_RESET"
Write-Host "  $COLOR_GREEN║$COLOR_RESET         УСТАНОВКА ЗАВЕРШЕНА УСПЕШНО         $COLOR_GREEN║$COLOR_RESET"
Write-Host "  $COLOR_GREEN╚═══════════════════════════════════════════════════════╝$COLOR_RESET"
Write-Host ""
Write-Host "  Установлено в: $installPath"
Write-Host "  Исполняемые файлы: $binPath"
Write-Host ""
Write-Host "  $COLOR_YELLOWСледующие шаги:$COLOR_RESET"
Write-Host "    1. Перезапустите терминал (PowerShell / CMD)"
Write-Host "    2. Проверьте установку:  rupt --version"
Write-Host "    3. Справка:              rupt bot --help"
Write-Host ""
Write-Host "  Пример запуска:"
Write-Host "    rupt bot init --name my-bot"
Write-Host "    rupt bot run"
Write-Host ""
