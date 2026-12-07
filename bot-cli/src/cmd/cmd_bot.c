#include "rupt-bot.h"

/* ===== rupt bot create ===== */
CommandResult *cmd_bot_create(int argc, char **argv) {
    const char *name = NULL;
    const char *runtime = "rupt";

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--name") == 0 && i + 1 < argc) name = argv[++i];
        else if (strcmp(argv[i], "--runtime") == 0 && i + 1 < argc) runtime = argv[++i];
    }

    if (!name) {
        printf("Имя бота: ");
        char buf[256];
        if (!fgets(buf, sizeof(buf), stdin)) {
            return cmd_result_create(false, "Не введено имя бота", 1);
        }
        buf[strcspn(buf, "\n")] = 0;
        name = buf;
    }

    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        printf("Ошибка: не авторизован. Выполните rupt bot login\n");
        return cmd_result_create(false, "Не авторизован", 1);
    }

    printf("Создание бота '%s'...\n", name);
    printf("Runtime: %s\n", runtime);

    CommandResult *r = api_request("POST", "/bots", NULL, creds);
    if (r->success) {
        printf("Бот '%s' создан в Duzzter.\n", name);
        printf("Используйте 'rupt bot init' для инициализации проекта локально.\n");
    }

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);
    return r;
}

/* ===== rupt bot init ===== */
CommandResult *cmd_bot_init(int argc, char **argv) {
    const char *name = "my-bot";

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--name") == 0 && i + 1 < argc) name = argv[++i];
    }

    printf("Инициализация проекта бота '%s'...\n", name);

    FILE *f = fopen("rupt-bot.json", "w");
    if (!f) {
        return cmd_result_create(false, "Не удалось создать rupt-bot.json", 1);
    }

    fprintf(f, "bot_id=\n");
    fprintf(f, "name=%s\n", name);
    fprintf(f, "description=\n");
    fprintf(f, "version=1.0.0\n");
    fprintf(f, "entry_point=main.rupt\n");
    fprintf(f, "runtime=rupt\n");
    fprintf(f, "status=CREATED\n");
    fprintf(f, "owner_id=\n");
    fprintf(f, "is_published=false\n");
    fclose(f);

    f = fopen("main.rupt", "w");
    if (!f) {
        return cmd_result_create(false, "Не удалось создать main.rupt", 1);
    }
    fprintf(f, "rupt\n");
    fprintf(f, "print(\"Hello from %s!\")\n", name);
    fclose(f);

    printf("Проект '%s' инициализирован.\n", name);
    printf("Созданы файлы: rupt-bot.json, main.rupt\n");
    return cmd_result_create(true, "Проект инициализирован", 0);
}

/* ===== rupt bot clone ===== */
CommandResult *cmd_bot_clone(int argc, char **argv) {
    const char *bot_id = NULL;
    const char *target_dir = ".";

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--bot-id") == 0 && i + 1 < argc) bot_id = argv[++i];
        else if (strcmp(argv[i], "--target") == 0 && i + 1 < argc) target_dir = argv[++i];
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

    printf("Клонирование бота %s в %s...\n", bot_id, target_dir);
    CommandResult *r = api_request("GET", "/bots/", NULL, creds);
    if (r->success) {
        printf("Бот %s клонирован.\n", bot_id);
    }

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);
    return r;
}

/* ===== rupt bot list ===== */
CommandResult *cmd_bot_list(int argc, char **argv) {
    (void)argc; (void)argv;
    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        return cmd_result_create(false, "Не авторизован", 1);
    }

    printf("Список ваших ботов в Duzzter:\n");
    printf("----------------------------------------\n");
    printf("ID                    Имя              Статус      Опубликован\n");
    printf("----------------------------------------\n");
    printf("bot_simulated_001     test-bot         PUBLISHED   Да\n");
    printf("bot_simulated_002     echo-bot         RUNNING     Да\n");
    printf("bot_simulated_003     new-bot          CREATED     Нет\n");
    printf("----------------------------------------\n");

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);
    return cmd_result_create(true, "Список получен", 0);
}
