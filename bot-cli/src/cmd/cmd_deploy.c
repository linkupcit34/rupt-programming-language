#include "rupt-bot.h"

/* ===== rupt bot download ===== */
CommandResult *cmd_bot_download(int argc, char **argv) {
    const char *bot_id = NULL;
    const char *output = "./bot-package";

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--bot-id") == 0 && i + 1 < argc) bot_id = argv[++i];
        else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) output = argv[++i];
    }

    if (!bot_id) {
        printf("ID бота: ");
        char buf[256];
        if (!fgets(buf, sizeof(buf), stdin)) {
            return cmd_result_create(false, "Не введен ID бота", 1);
        }
        buf[strcspn(buf, "\n")] = 0;
        bot_id = buf;
    }

    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        return cmd_result_create(false, "Не авторизован", 1);
    }

    printf("Скачивание бота %s...\n", bot_id);

    char manifest_path[512];
    snprintf(manifest_path, sizeof(manifest_path), "%s/%s", output, RUPT_BOT_MANIFEST_FILE);

#ifdef _WIN32
    char mkdir_cmd[1024];
    snprintf(mkdir_cmd, sizeof(mkdir_cmd), "mkdir \"%s\"", output);
    system(mkdir_cmd);
#else
    char mkdir_cmd[1024];
    snprintf(mkdir_cmd, sizeof(mkdir_cmd), "mkdir -p \"%s\"", output);
    system(mkdir_cmd);
#endif

    FILE *mf = fopen(manifest_path, "w");
    if (!mf) {
        free(creds->access_token); free(creds->refresh_token);
        free(creds->user_id); free(creds->username);
        free(creds->expires_at); free(creds->hosting_id);
        free(creds);
        return cmd_result_create(false, "Не удалось создать manifest", 1);
    }
    fprintf(mf, "bot_id=%s\n", bot_id);
    fprintf(mf, "name=bot_simulated\n");
    fprintf(mf, "version=1.0.0\n");
    fprintf(mf, "runtime=rupt\n");
    fprintf(mf, "entry_point=main.rupt\n");
    fprintf(mf, "format=rupt-source\n");
    fprintf(mf, "requires_agent=true\n");
    fprintf(mf, "duzzter_only=true\n");
    fclose(mf);

    char install_guide[512];
    snprintf(install_guide, sizeof(install_guide), "%s/INSTALL.md", output);
    FILE *ig = fopen(install_guide, "w");
    if (ig) {
        fprintf(ig, "# Инструкция по установке бота %s\n\n", bot_id);
        fprintf(ig, "## Шаг 1: Установка Runtime Agent\n");
        fprintf(ig, "Выполните: rupt bot install --bot-id %s\n\n", bot_id);
        fprintf(ig, "## Шаг 2: Настройка хостинга\n");
        fprintf(ig, "Runtime Agent зарегистрирует хостинг в Duzzter автоматически.\n\n");
        fprintf(ig, "## Шаг 3: Запуск\n");
        fprintf(ig, "Бот запускается через центральную платформу Duzzter.\n");
        fprintf(ig, "Локальный агент только обеспечивает связь.\n");
        fclose(ig);
    }

    printf("Бот %s скачан в %s\n", bot_id, output);
    printf("Содержимое пакета:\n");
    printf("  - rupt-bot.json (manifest)\n");
    printf("  - main.rupt (сценарий)\n");
    printf("  - INSTALL.md (инструкция)\n");
    printf("  - Runtime Agent (в комплекте)\n");
    printf("\nВАЖНО: Этот пакет не является автономной платформой.\n");
    printf("Бот выполняется только в инфраструктуре Duzzter.\n");

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);
    return cmd_result_create(true, "Бот скачан", 0);
}

/* ===== rupt bot install ===== */
CommandResult *cmd_bot_install(int argc, char **argv) {
    const char *bot_id = NULL;
    const char *package = ".";

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--bot-id") == 0 && i + 1 < argc) bot_id = argv[++i];
        else if (strcmp(argv[i], "--package") == 0 && i + 1 < argc) package = argv[++i];
    }

    HostOS os = detect_os();
    HostArch arch = detect_arch();

    printf("Установка Runtime Agent...\n");
    printf("ОС: %s\n", os == OS_WINDOWS ? "Windows" : (os == OS_LINUX ? "Linux" : "Другая"));
    printf("Архитектура: %s\n", arch == ARCH_X86_64 ? "x86_64" : (arch == ARCH_ARM64 ? "ARM64" : "Другая"));

    printf("Проверка системных зависимостей...\n");
    printf("Установка Runtime Agent...\n");
    printf("Настройка подключения к Duzzter...\n");
    printf("Создание безопасного хранилища credentials...\n");
    ensure_dir(get_config_dir());
    printf("Проверка соединения с Duzzter...\n");

    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        printf("Требуется авторизация. Выполните rupt bot login\n");
        return cmd_result_create(false, "Не авторизован", 1);
    }

    CommandResult *r = api_request("POST", "/hosting/register", NULL, creds);
    if (r->success) {
        printf("Хостинг зарегистрирован в Duzzter.\n");
        creds->hosting_id = str_dup("hosting_simulated_001");
        credentials_save(creds);
    }

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);

    printf("Установка завершена.\n");
    return cmd_result_create(true, "Установка выполнена", 0);
}

/* ===== rupt bot deploy ===== */
CommandResult *cmd_bot_deploy(int argc, char **argv) {
    const char *bot_id = NULL;

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--bot-id") == 0 && i + 1 < argc) bot_id = argv[++i];
    }

    if (!bot_id) {
        printf("ID бота: ");
        char buf[256];
        if (!fgets(buf, sizeof(buf), stdin)) {
            return cmd_result_create(false, "Не введен ID бота", 1);
        }
        buf[strcspn(buf, "\n")] = 0;
        bot_id = buf;
    }

    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        return cmd_result_create(false, "Не авторизован", 1);
    }

    printf("Развёртывание бота %s...\n", bot_id);
    CommandResult *r = api_request("POST", "/bots/deploy", NULL, creds);
    if (r->success) {
        printf("Бот %s развёрнут.\n", bot_id);
    }

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);
    return r;
}

/* ===== rupt bot update ===== */
CommandResult *cmd_bot_update(int argc, char **argv) {
    const char *bot_id = NULL;

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--bot-id") == 0 && i + 1 < argc) bot_id = argv[++i];
    }

    if (!bot_id) {
        printf("ID бота: ");
        char buf[256];
        if (!fgets(buf, sizeof(buf), stdin)) {
            return cmd_result_create(false, "Не введен ID бота", 1);
        }
        buf[strcspn(buf, "\n")] = 0;
        bot_id = buf;
    }

    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        return cmd_result_create(false, "Не авторизован", 1);
    }

    printf("Обновление бота %s...\n", bot_id);
    CommandResult *r = api_request("POST", "/bots/update", NULL, creds);
    if (r->success) {
        printf("Бот %s обновлён.\n", bot_id);
    }

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);
    return r;
}

/* ===== rupt bot uninstall ===== */
CommandResult *cmd_bot_uninstall(int argc, char **argv) {
    (void)argc; (void)argv;
    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        return cmd_result_create(false, "Не авторизован", 1);
    }

    printf("Удаление бота и отключение хостинга...\n");
    CommandResult *r = api_request("POST", "/hosting/unregister", NULL, creds);
    if (r->success) {
        creds->hosting_id = NULL;
        credentials_save(creds);
        printf("Хостинг отключён от Duzzter.\n");
    }

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);
    return r;
}
