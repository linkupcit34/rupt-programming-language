/* ========================================================================
   RUPT Installer — beautiful native Windows EXE installer
   Compiles with TCC: tcc installer.c -o install.exe
   ======================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <sys/stat.h>
#include <direct.h>

/* ---------- ANSI colors ---------- */
#define C_RESET   "\x1b[0m"
#define C_BOLD    "\x1b[1m"
#define C_DIM     "\x1b[2m"
#define C_RED     "\x1b[31m"
#define C_GREEN   "\x1b[32m"
#define C_YELLOW  "\x1b[33m"
#define C_BLUE    "\x1b[34m"
#define C_MAGENTA "\x1b[35m"
#define C_CYAN    "\x1b[36m"
#define C_WHITE   "\x1b[37m"

#define BOX_HORIZ "─"
#define BOX_VERT  "│"
#define BOX_TL    "┌"
#define BOX_TR    "┐"
#define BOX_BL    "└"
#define BOX_BR    "┘"
#define BOX_CROSS "├"
#define BOX_RIGHT "┤"

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

static void enable_ansi(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    if (GetConsoleMode(hOut, &dwMode)) {
        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, dwMode);
    }
}

static void print_line(const char *color, const char *text) {
    printf("%s%s%s\n", color, text, C_RESET);
}

static void print_box_top(int w) {
    printf("%s%s", C_CYAN, BOX_TL);
    for (int i = 0; i < w; i++) printf("%s", BOX_HORIZ);
    printf("%s%s\n", BOX_TR, C_RESET);
}

static void print_box_mid(int w, const char *text) {
    int tlen = (int)strlen(text);
    int pad = w - tlen - 2;
    if (pad < 0) pad = 0;
    int left = pad / 2;
    int right = pad - left;
    printf("%s%s", C_CYAN, BOX_VERT);
    printf("%s", C_RESET);
    for (int i = 0; i < left; i++) printf(" ");
    printf("%s", text);
    for (int i = 0; i < right; i++) printf(" ");
    printf("%s%s\n", C_CYAN, BOX_VERT);
}

static void print_box_bottom(int w) {
    printf("%s%s", C_CYAN, BOX_BL);
    for (int i = 0; i < w; i++) printf("%s", BOX_HORIZ);
    printf("%s%s\n", BOX_BR, C_RESET);
}

static void print_box_line(int w, const char *color, const char *label, const char *value) {
    int tlen = (int)strlen(label) + (int)strlen(value) + 3;
    int pad = w - tlen - 2;
    if (pad < 0) pad = 0;
    printf("%s%s", C_CYAN, BOX_VERT);
    printf("%s", C_RESET);
    printf("%s%s%s", color, label, C_RESET);
    printf(": %s", value);
    for (int i = 0; i < pad; i++) printf(" ");
    printf("%s%s\n", C_CYAN, BOX_VERT);
}

static void progress_bar(int current, int total, const char *label) {
    int w = 40;
    int filled = (int)((double)current / total * w);
    printf("%s  [", C_CYAN);
    for (int i = 0; i < w; i++) {
        if (i < filled) printf("%s█%s", C_GREEN, C_RESET);
        else printf("%s░%s", C_DIM, C_RESET);
    }
    printf("] %3d%%  %s%s\n", (int)((double)current / total * 100), label, C_RESET);
}

static void ensure_dir(const char *p) {
    CreateDirectoryA(p, NULL);
}

static int file_exists(const char *p) {
    DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES;
}

static int copy_file(const char *src, const char *dst) {
    if (!file_exists(src)) return -1;
    if (!CopyFileA(src, dst, FALSE)) return -2;
    return 0;
}

static int add_to_path_machine(const char *new_dir) {
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                      "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment",
                      0, KEY_READ | KEY_WRITE, &hKey) != ERROR_SUCCESS) {
        return -1;
    }
    char cur[4096];
    DWORD sz = sizeof(cur);
    if (RegQueryValueExA(hKey, "Path", NULL, NULL, (LPBYTE)cur, &sz) != ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return -2;
    }
    if (strstr(cur, new_dir) != NULL) {
        RegCloseKey(hKey);
        return 1; /* already present */
    }
    char newbuf[8192];
    snprintf(newbuf, sizeof(newbuf), "%s;%s", cur, new_dir);
    if (RegSetValueExA(hKey, "Path", 0, REG_EXPAND_SZ, (const BYTE *)newbuf, (DWORD)strlen(newbuf) + 1) != ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return -3;
    }
    RegCloseKey(hKey);
    /* Broadcast WM_SETTINGCHANGE */
    HWND hwnd = HWND_BROADCAST;
    SendMessageTimeoutA(hwnd, WM_SETTINGCHANGE, 0, (LPARAM)"Environment", SMTO_ABORTIFHUNG | SMTO_NOTIMEOUTIFNOTHUNG, 5000, NULL);
    return 0;
}

static void remove_from_path_machine(const char *dir) {
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                      "SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment",
                      0, KEY_READ | KEY_WRITE, &hKey) != ERROR_SUCCESS) return;
    char cur[4096];
    DWORD sz = sizeof(cur);
    if (RegQueryValueExA(hKey, "Path", NULL, NULL, (LPBYTE)cur, &sz) != ERROR_SUCCESS) { RegCloseKey(hKey); return; }
    char *p = cur;
    char result[8192];
    result[0] = 0;
    char *tok = strtok(p, ";");
    int first = 1;
    while (tok) {
        if (strcmp(tok, dir) != 0) {
            if (!first) strcat(result, ";");
            strcat(result, tok);
            first = 0;
        }
        tok = strtok(NULL, ";");
    }
    RegSetValueExA(hKey, "Path", 0, REG_EXPAND_SZ, (const BYTE *)result, (DWORD)strlen(result) + 1);
    RegCloseKey(hKey);
    HWND hwnd = HWND_BROADCAST;
    SendMessageTimeoutA(hwnd, WM_SETTINGCHANGE, 0, (LPARAM)"Environment", SMTO_ABORTIFHUNG | SMTO_NOTIMEOUTIFNOTHUNG, 5000, NULL);
}

int main(void) {
    enable_ansi();

    /* Get installer directory (where install.exe lives) */
    char srcdir[MAX_PATH];
    GetModuleFileNameA(NULL, srcdir, MAX_PATH);
    char *last = strrchr(srcdir, '\\');
    if (last) *last = 0;

    /* Target directory */
    char target[MAX_PATH];
    char *local = getenv("LOCALAPPDATA");
    if (!local) local = "C:\\Rupt";
    snprintf(target, MAX_PATH, "%s\\Rupt", local);

    char bin[MAX_PATH], std[MAX_PATH], reg[MAX_PATH], bricks[MAX_PATH];
    snprintf(bin, MAX_PATH, "%s\\bin", target);
    snprintf(std, MAX_PATH, "%s\\std", target);
    snprintf(reg, MAX_PATH, "%s\\registry", target);
    snprintf(bricks, MAX_PATH, "%s\\bricks", target);

    int choice = 0;
    printf("%s", C_CYAN);
    print_box_top(56);
    print_box_mid(56, "   R  U  P  T   B  O T   C  L I   I N S T A L L E R");
    print_box_mid(56, "   Движок и интерпретатор языка RUPT");
    print_box_mid(56, "   Авторы: nixx, about   |   Duzzter Infra");
    print_box_bottom(56);
    printf("%s\n", C_RESET);

    printf("%s  1. Установить RUPT / Install RUPT%s\n", C_GREEN, C_RESET);
    printf("%s  2. Удалить RUPT / Uninstall RUPT%s\n", C_RED, C_RESET);
    printf("%s  3. Выход / Exit%s\n", C_YELLOW, C_RESET);
    printf("\n%s  Выберите опцию / Choose option [1-3]: %s", C_CYAN, C_RESET);
    if (scanf("%d", &choice) != 1) choice = 0;
    while (getchar() != '\n'); /* clear buffer */

    if (choice == 2) {
        /* ---------- UNINSTALL ---------- */
        printf("\n%s%s\n", C_RED, BOX_TL);
        for (int i = 0; i < 54; i++) printf("%s", BOX_HORIZ);
        printf("%s%s\n", BOX_TR, C_RESET);
        printf("%s%s  Удаление RUPT / Uninstalling RUPT%s\n", C_CYAN, BOX_VERT, C_RESET);
        printf("%s%s\n", C_CYAN, BOX_VERT);
        print_box_line(54, C_CYAN, "Путь", target);
        printf("%s%s\n", C_CYAN, BOX_VERT);
        printf("%s%s  Бинарники: %s%s\n", C_CYAN, BOX_VERT, bin, C_RESET);
        printf("%s%s\n", C_CYAN, BOX_VERT);
        printf("%s%s  PATH будет очищен от bin каталога%s\n", C_CYAN, BOX_VERT, C_RESET);
        printf("%s%s\n", C_CYAN, BOX_BL);
        for (int i = 0; i < 54; i++) printf("%s", BOX_HORIZ);
        printf("%s%s\n", BOX_BR, C_RESET);

        printf("\n%s  Продолжить? (y/n): %s", C_YELLOW, C_RESET);
        char ans[16];
        if (fgets(ans, sizeof(ans), stdin)) {
            if (ans[0] == 'y' || ans[0] == 'Y') {
                printf("\n%s  Удаление файлов...%s\n", C_CYAN, C_RESET);
                /* Remove binaries */
                char binrupt[MAX_PATH], binbrick[MAX_PATH];
                snprintf(binrupt, MAX_PATH, "%s\\rupt.exe", bin);
                snprintf(binbrick, MAX_PATH, "%s\\brick.exe", bin);
                DeleteFileA(binrupt);
                DeleteFileA(binbrick);
                /* Remove dirs */
                RemoveDirectoryA(bin);
                RemoveDirectoryA(std);
                RemoveDirectoryA(reg);
                RemoveDirectoryA(bricks);
                RemoveDirectoryA(target);
                /* Remove from PATH */
                remove_from_path_machine(bin);
                printf("%s  Готово. RUPT удалён.%s\n", C_GREEN, C_RESET);
            } else {
                printf("%s  Отменено.%s\n", C_YELLOW, C_RESET);
            }
        }
        printf("\n%s  Нажмите Enter для выхода...%s", C_DIM, C_RESET);
        getchar();
        return 0;
    }

    if (choice != 1) {
        printf("\n%s  Неверный выбор.%s\n", C_RED, C_RESET);
        return 1;
    }

    /* ---------- INSTALL ---------- */
    printf("\n");
    print_box_top(56);
    print_box_line(56, C_CYAN, "Путь установки", target);
    print_box_line(56, C_CYAN, "Бинарники", bin);
    print_box_line(56, C_CYAN, "Стандартная библиотека", std);
    print_box_line(56, C_CYAN, "Реестр", reg);
    print_box_line(56, C_CYAN, "Кирпичи (bricks)", bricks);
    print_box_bottom(56);

    printf("\n%s  Продолжить установку? (y/n): %s", C_YELLOW, C_RESET);
    char ans[16];
    if (fgets(ans, sizeof(ans), stdin)) {
        if (ans[0] != 'y' && ans[0] != 'Y') {
            printf("%s  Отменено.%s\n", C_YELLOW, C_RESET);
            return 0;
        }
    }

    /* Step 1: directories */
    printf("\n%s[1/5] Создание директорий...%s\n", C_CYAN, C_RESET);
    ensure_dir(target);
    progress_bar(1, 5, target);
    ensure_dir(bin);
    progress_bar(2, 5, bin);
    ensure_dir(std);
    progress_bar(3, 5, std);
    ensure_dir(reg);
    progress_bar(4, 5, reg);
    ensure_dir(bricks);
    progress_bar(5, 5, bricks);
    print_line(C_GREEN, "  Директории созданы.");

    /* Step 2: binaries */
    printf("\n%s[2/5] Копирование бинарников...%s\n", C_CYAN, C_RESET);
    char srcrupt[MAX_PATH], srcbrick[MAX_PATH];
    snprintf(srcrupt, MAX_PATH, "%s\\rupt.exe", srcdir);
    snprintf(srcbrick, MAX_PATH, "%s\\brick.exe", srcdir);
    char dstrupt[MAX_PATH], dstbrick[MAX_PATH];
    snprintf(dstrupt, MAX_PATH, "%s\\rupt.exe", bin);
    snprintf(dstbrick, MAX_PATH, "%s\\brick.exe", bin);

    int r1 = copy_file(srcrupt, dstrupt);
    progress_bar(1, 2, "rupt.exe");
    if (r1 == 0) print_line(C_GREEN, "   rupt.exe скопирован.");
    else print_line(C_RED, "   rupt.exe не найден или ошибка копирования.");

    int r2 = copy_file(srcbrick, dstbrick);
    progress_bar(2, 2, "brick.exe");
    if (r2 == 0) print_line(C_GREEN, "   brick.exe скопирован.");
    else print_line(C_RED, "   brick.exe не найден или ошибка копирования.");

    /* Step 3: std, registry, bricks */
    printf("\n%s[3/5] Копирование стандартных библиотек...%s\n", C_CYAN, C_RESET);
    char srcstd[MAX_PATH], srcreg[MAX_PATH], srcbrks[MAX_PATH];
    snprintf(srcstd, MAX_PATH, "%s\\std", srcdir);
    snprintf(srcreg, MAX_PATH, "%s\\registry", srcdir);
    snprintf(srcbrks, MAX_PATH, "%s\\bricks", srcdir);
    if (file_exists(srcstd)) {
        /* recursive copy via xcopy */
        char cmd[4096];
        snprintf(cmd, sizeof(cmd), "xcopy /e /i /y \"%s\" \"%s\" >nul 2>&1", srcstd, std);
        system(cmd);
        print_line(C_GREEN, "   std/ скопировано.");
    } else {
        print_line(C_YELLOW, "   std/ не найдено, пропущено.");
    }
    if (file_exists(srcreg)) {
        char cmd[4096];
        snprintf(cmd, sizeof(cmd), "xcopy /e /i /y \"%s\" \"%s\" >nul 2>&1", srcreg, reg);
        system(cmd);
        print_line(C_GREEN, "   registry/ скопировано.");
    } else {
        print_line(C_YELLOW, "   registry/ не найдено, пропущено.");
    }
    if (file_exists(srcbrks)) {
        char cmd[4096];
        snprintf(cmd, sizeof(cmd), "xcopy /e /i /y \"%s\" \"%s\" >nul 2>&1", srcbrks, bricks);
        system(cmd);
        print_line(C_GREEN, "   bricks/ скопировано.");
    } else {
        print_line(C_YELLOW, "   bricks/ не найдено, пропущено.");
    }

    /* Step 4: PATH */
    printf("\n%s[4/5] Настройка PATH...%s\n", C_CYAN, C_RESET);
    int pr = add_to_path_machine(bin);
    if (pr == 0) {
        print_line(C_GREEN, "   Добавлено в PATH (Machine):");
        printf("      %s%s%s\n", C_CYAN, bin, C_RESET);
    } else if (pr == 1) {
        print_line(C_YELLOW, "   Уже есть в PATH:");
        printf("      %s%s%s\n", C_CYAN, bin, C_RESET);
    } else {
        print_line(C_RED, "   Ошибка добавления в PATH. Добавьте вручную:");
        printf("      %s%s%s\n", C_CYAN, bin, C_RESET);
    }

    /* Step 5: done */
    printf("\n%s[5/5] Завершение...%s\n", C_CYAN, C_RESET);
    progress_bar(1, 1, "Готово");

    printf("\n");
    print_box_top(56);
    print_box_line(56, C_GREEN, "УСТАНОВКА ЗАВЕРШЕНА", "");
    print_box_line(56, C_GREEN, "INSTALLATION COMPLETE", "");
    print_box_bottom(56);
    printf("\n");
    print_box_line(56, C_CYAN, "Путь установки", target);
    print_box_line(56, C_CYAN, "Бинарники", bin);
    print_box_bottom(56);
    printf("\n");
    printf("%s  Следующие шаги:%s\n", C_YELLOW, C_RESET);
    printf("    1. %sПерезапустите терминал%s (PowerShell / CMD)\n", C_DIM, C_RESET);
    printf("    2. Проверка:    %srupt --version%s\n", C_CYAN, C_RESET);
    printf("    3. Справка:     %srupt bot --help%s\n", C_CYAN, C_RESET);
    printf("    4. Пример:      %srupt bot init --name my-bot%s\n", C_CYAN, C_RESET);
    printf("\n%s  Нажмите Enter для выхода...%s", C_DIM, C_RESET);
    getchar();
    return 0;
}
