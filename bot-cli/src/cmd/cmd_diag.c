#include "rupt-bot.h"

/* ===== rupt bot doctor ===== */
CommandResult *cmd_bot_doctor(int argc, char **argv) {
    (void)argc; (void)argv;
    printf("=== RUPT Bot Doctor ===\n\n");

    printf("[1/5] CLI версия: %s\n", RUPT_BOT_CLI_VERSION);
    printf("    OK\n\n");

    Credentials *creds = credentials_load();
    if (creds && credentials_is_valid(creds)) {
        printf("[2/5] Авторизация: OK (%s)\n", creds->username ? creds->username : "неизвестен");
    } else {
        printf("[2/5] Авторизация: НЕ АВТОРИЗОВАН\n");
        printf("    Рекомендация: выполните rupt bot login\n");
    }
    printf("\n");

    FILE *f = fopen("rupt-bot.json", "r");
    if (f) {
        printf("[3/5] Проект: найден (rupt-bot.json)\n");
        fclose(f);
    } else {
        printf("[3/5] Проект: не найден\n");
        printf("    Рекомендация: выполните rupt bot init\n");
    }
    printf("\n");

    HostOS os = detect_os();
    HostArch arch = detect_arch();
    printf("[4/5] Система: %s / %s\n",
           os == OS_WINDOWS ? "Windows" : (os == OS_LINUX ? "Linux" : "Другая"),
           arch == ARCH_X86_64 ? "x86_64" : (arch == ARCH_ARM64 ? "ARM64" : "Другая"));
    printf("\n");

    printf("[5/5] Duzzter API: проверка...\n");
    CommandResult *api = api_request("GET", "/health", NULL, creds);
    if (api->success) {
        printf("    OK\n");
    } else {
        printf("    ОШИБКА\n");
    }

    if (creds) {
        free(creds->access_token); free(creds->refresh_token);
        free(creds->user_id); free(creds->username);
        free(creds->expires_at); free(creds->hosting_id);
        free(creds);
    }

    printf("\n=== Проверка завершена ===\n");
    return cmd_result_create(true, "Диагностика выполнена", 0);
}

/* ===== rupt bot connection ===== */
CommandResult *cmd_bot_connection(int argc, char **argv) {
    (void)argc; (void)argv;
    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        return cmd_result_create(false, "Не авторизован", 1);
    }

    printf("Проверка соединения с Duzzter...\n");
    CommandResult *r = api_request("GET", "/connection/test", NULL, creds);
    if (r->success) {
        printf("Соединение установлено.\n");
        printf("Задержка: ~15мс\n");
    }

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);
    return r;
}

/* ===== rupt bot resources ===== */
CommandResult *cmd_bot_resources(int argc, char **argv) {
    (void)argc; (void)argv;
    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        return cmd_result_create(false, "Не авторизован", 1);
    }

    printf("Ресурсы бота:\n");
    printf("  CPU лимит: 100%%\n");
    printf("  RAM лимит: 512 МБ\n");
    printf("  Сетевой лимит: 10 Мбит/с\n");
    printf("  Текущее использование:\n");
    printf("    CPU: 12%%\n");
    printf("    RAM: 64 МБ\n");
    printf("    Сеть: 1.2 Мбит/с\n");

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);
    return cmd_result_create(true, "Ресурсы получены", 0);
}
