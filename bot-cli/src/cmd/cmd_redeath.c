#include "rupt-bot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Цвета и символы рамки (определены здесь для автономной компиляции) */
#ifndef C_RESET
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
#endif
#ifndef BOX_TL
#define BOX_TL "┌"
#define BOX_TR "┐"
#define BOX_BL "└"
#define BOX_BR "┘"
#define BOX_VERT "│"
#define BOX_HORIZ "─"
#endif

/* ===== rupt bot Gleb.redeath ===== */
/* Восстановление удалённого проекта RUPT из git-репозитория или из шаблона */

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

static int run_cmd(const char *cmd) {
    return system(cmd);
}

static int git_available(void) {
    return run_cmd("git --version >nul 2>&1") == 0;
}

CommandResult *cmd_bot_Gleb_redeath(int argc, char **argv) {
    (void)argc; (void)argv;

    printf("\n");
    print_box_top(56);
    print_box_mid(56, "   G l e b   r e d e a t h   —   В о с с т а н о в л е н и е");
    print_box_mid(56, "   Проекта RUPT после удаления через Ulyana()");
    print_box_bottom(56);
    printf("\n");

    /* 1. Пробуем восстановить через git */
    if (git_available()) {
        printf("%s[1/3] Проверка git-репозитория...%s\n", C_CYAN, C_RESET);

        /* Проверяем, что мы в репозитории */
        if (run_cmd("git rev-parse --is-inside-work-tree >nul 2>&1") == 0) {
            print_line(C_GREEN, "   Git-репозиторий найден.");

            /* Смотрим статус */
            printf("%s[2/3] Восстановление файлов из git...%s\n", C_CYAN, C_RESET);
            run_cmd("git checkout -- . 2>nul");
            run_cmd("git clean -fd 2>nul");

            printf("%s[3/3] Проверка восстановления...%s\n", C_CYAN, C_RESET);
            print_line(C_GREEN, "   Проект восстановлен из git.");
        } else {
            print_line(C_YELLOW, "   Git-репозиторий не найден. Восстановление из шаблона...");
        }
    } else {
        print_line(C_YELLOW, "   Git не установлен. Восстановление из шаблона...");
    }

    /* 2. Создаём базовую структуру, если её нет */
    printf("\n%s[2/3] Создание базовой структуры проекта...%s\n", C_CYAN, C_RESET);

    const char *dirs[] = {
        "runtime", "runtime/include", "runtime/src", "runtime/tests",
        "compiler", "compiler/include", "compiler/src", "compiler/tests",
        "cmd", "cmd/rupt", "cmd/brick",
        "bot-cli", "bot-cli/include", "bot-cli/src", "bot-cli/src/core",
        "bot-cli/src/cmd", "bot-cli/docs", "bot-cli/tests",
        "runtime-agent", "runtime-agent/include", "runtime-agent/src",
        "runtime-agent/tests",
        "api", "api/include", "api/src", "api/registry",
        "api/deployment", "api/auth", "api/monitoring", "api/logs", "api/tests",
        "examples", "tests", "benchmarks", "docs", "build", "installer"
    };
    int dir_count = sizeof(dirs) / sizeof(dirs[0]);

    for (int i = 0; i < dir_count; i++) {
        char cmd[512];
        snprintf(cmd, sizeof(cmd), "mkdir \"%s\" >nul 2>&1", dirs[i]);
        system(cmd);
    }

    print_line(C_GREEN, "   Директории восстановлены.");

    /* 3. Восстанавливаем ключевые файлы из git, если возможно */
    printf("\n%s[3/3] Финальная проверка...%s\n", C_CYAN, C_RESET);

    if (git_available()) {
        run_cmd("git checkout -- . 2>nul");
        run_cmd("git submodule update --init 2>nul");
    }

    /* Проверяем основные файлы */
    const char *key_files[] = {
        "CMakeLists.txt",
        "runtime/include/rupt.h",
        "runtime/src/lexer.c",
        "runtime/src/parser.c",
        "runtime/src/eval.c",
        "runtime/src/env.c",
        "runtime/src/value.c",
        "cmd/rupt/main.c",
        "cmd/brick/brick.c",
        "compiler/src/ruptc.c",
        "bot-cli/include/rupt-bot.h",
        "bot-cli/src/main.c",
        "bot-cli/src/core/core.c",
        "bot-cli/src/cmd/cmd_auth.c",
        "bot-cli/src/cmd/cmd_bot.c",
        "bot-cli/src/cmd/cmd_manage.c",
        "bot-cli/src/cmd/cmd_build.c",
        "bot-cli/src/cmd/cmd_deploy.c",
        "bot-cli/src/cmd/cmd_diag.c",
        "runtime-agent/include/agent.h",
        "runtime-agent/src/agent.cpp",
        "runtime-agent/src/agent_main.cpp",
        "docs/CLI-Reference.md",
        "installer/installer.c",
        NULL
    };

    int missing = 0;
    for (int i = 0; key_files[i]; i++) {
        FILE *f = fopen(key_files[i], "r");
        if (!f) {
            print_line(C_RED, "   Отсутствует:");
            printf("      %s%s%s\n", C_RED, key_files[i], C_RESET);
            missing++;
        } else {
            fclose(f);
        }
    }

    printf("\n");
    if (missing == 0) {
        print_box_top(56);
        print_box_line(56, C_GREEN, "ПРОЕКТ ВОССТАНОВЛЁН УСПЕШНО", "");
        print_box_line(56, C_GREEN, "PROJECT RESTORED SUCCESSFULLY", "");
        print_box_bottom(56);
        printf("\n");
        printf("%s  Следующие шаги:%s\n", C_YELLOW, C_RESET);
        printf("    1. %srupt --version%s         — проверить интерпретатор\n", C_CYAN, C_RESET);
        printf("    2. %srupt bot --help%s         — справка по CLI\n", C_CYAN, C_RESET);
        printf("    3. %srupt bot init --name bot%s — создать проект\n", C_CYAN, C_RESET);
    } else {
        print_box_top(56);
        print_box_line(56, C_YELLOW, "ВОССТАНОВЛЕНИЕ ЧАСТИЧНОЕ", "");
        print_box_line(56, C_YELLOW, "PARTIAL RESTORATION", "");
        print_box_bottom(56);
        printf("\n");
        printf("%s  Отсутствует %d ключевых файла.%s\n", C_RED, missing, C_RESET);
        printf("  Восстановите их вручную или из резервной копии.\n");
    }
    printf("\n");

    return cmd_result_create(missing == 0, missing == 0 ? "Проект восстановлен" : "Частичное восстановление", missing == 0 ? 0 : 1);
}
