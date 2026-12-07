#include "rupt-bot.h"

/* ===== rupt bot login ===== */
CommandResult *cmd_bot_login(int argc, char **argv) {
    const char *email = NULL;
    const char *password = NULL;

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--email") == 0 && i + 1 < argc) email = argv[++i];
        else if (strcmp(argv[i], "--password") == 0 && i + 1 < argc) password = argv[++i];
    }

    if (!email) {
        printf("Email: ");
        char buf[256];
        if (!fgets(buf, sizeof(buf), stdin)) {
            return cmd_result_create(false, "Не введен email", 1);
        }
        buf[strcspn(buf, "\n")] = 0;
        email = str_dup(buf);
    }

    if (!password) {
        printf("Password: ");
        char buf[256];
        if (!fgets(buf, sizeof(buf), stdin)) {
            return cmd_result_create(false, "Не введен пароль", 1);
        }
        buf[strcspn(buf, "\n")] = 0;
        password = str_dup(buf);
    }

    printf("Авторизация пользователя %s...\n", email);

    Credentials *creds = (Credentials *)calloc(1, sizeof(Credentials));
    creds->access_token = str_dup("acc_simulated_token");
    creds->refresh_token = str_dup("ref_simulated_token");
    creds->user_id = str_dup("user_simulated_123");
    creds->username = str_dup(email);
    time_t now = time(NULL);
    creds->expires_at = (char *)malloc(32);
    snprintf(creds->expires_at, 32, "%ld", now + 86400);

    credentials_save(creds);

    printf("Успешно: пользователь %s авторизован\n", email);
    printf("Токен истекает: %s\n", creds->expires_at);

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at);
    free(creds);
    if (email != argv[0]) free((void *)email);
    if (password != argv[0]) free((void *)password);

    return cmd_result_create(true, "Авторизация выполнена", 0);
}

/* ===== rupt bot logout ===== */
CommandResult *cmd_bot_logout(int argc, char **argv) {
    (void)argc; (void)argv;
    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        printf("Вы не авторизованы.\n");
        return cmd_result_create(false, "Не авторизован", 1);
    }

    credentials_clear();
    printf("Успешно: выход выполнен\n");
    return cmd_result_create(true, "Выход выполнен", 0);
}

/* ===== rupt bot auth status ===== */
CommandResult *cmd_bot_auth_status(int argc, char **argv) {
    (void)argc; (void)argv;
    Credentials *creds = credentials_load();
    if (!creds || !credentials_is_valid(creds)) {
        printf("Статус авторизации: НЕ АВТОРИЗОВАН\n");
        printf("Выполните: rupt bot login\n");
        return cmd_result_create(false, "Не авторизован", 1);
    }

    printf("Статус авторизации: АВТОРИЗОВАН\n");
    printf("Пользователь: %s\n", creds->username ? creds->username : "неизвестен");
    printf("User ID: %s\n", creds->user_id ? creds->user_id : "неизвестен");
    if (creds->expires_at) {
        printf("Токен истекает: %s\n", creds->expires_at);
    }
    if (creds->hosting_id) {
        printf("Hosting ID: %s\n", creds->hosting_id);
    }

    free(creds->access_token); free(creds->refresh_token);
    free(creds->user_id); free(creds->username);
    free(creds->expires_at); free(creds->hosting_id);
    free(creds);

    return cmd_result_create(true, "Статус получен", 0);
}
