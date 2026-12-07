#include "rupt-bot.h"

/* Прототипы команд */
CommandResult *cmd_bot_login(int argc, char **argv);
CommandResult *cmd_bot_logout(int argc, char **argv);
CommandResult *cmd_bot_auth_status(int argc, char **argv);
CommandResult *cmd_bot_create(int argc, char **argv);
CommandResult *cmd_bot_init(int argc, char **argv);
CommandResult *cmd_bot_clone(int argc, char **argv);
CommandResult *cmd_bot_list(int argc, char **argv);
CommandResult *cmd_bot_run(int argc, char **argv);
CommandResult *cmd_bot_stop(int argc, char **argv);
CommandResult *cmd_bot_restart(int argc, char **argv);
CommandResult *cmd_bot_status(int argc, char **argv);
CommandResult *cmd_bot_logs(int argc, char **argv);
CommandResult *cmd_bot_build(int argc, char **argv);
CommandResult *cmd_bot_test(int argc, char **argv);
CommandResult *cmd_bot_validate(int argc, char **argv);
CommandResult *cmd_bot_debug(int argc, char **argv);
CommandResult *cmd_bot_publish(int argc, char **argv);
CommandResult *cmd_bot_unpublish(int argc, char **argv);
CommandResult *cmd_bot_version(int argc, char **argv);
CommandResult *cmd_bot_rollback(int argc, char **argv);
CommandResult *cmd_bot_download(int argc, char **argv);
CommandResult *cmd_bot_install(int argc, char **argv);
CommandResult *cmd_bot_deploy(int argc, char **argv);
CommandResult *cmd_bot_update(int argc, char **argv);
CommandResult *cmd_bot_uninstall(int argc, char **argv);
CommandResult *cmd_bot_doctor(int argc, char **argv);
CommandResult *cmd_bot_connection(int argc, char **argv);
CommandResult *cmd_bot_resources(int argc, char **argv);
CommandResult *cmd_bot_Gleb_redeath(int argc, char **argv);

static void print_help(void) {
    printf("RUPT Bot CLI v%s\n", RUPT_BOT_CLI_VERSION);
    printf("Официальная CLI для управления ботами Duzzter\n\n");
    printf("Использование: rupt bot <команда> [параметры]\n\n");
    printf("Создание:\n");
    printf("  create     Создать бота в Duzzter\n");
    printf("  init       Инициализировать проект локально\n");
    printf("  clone      Клонировать бота из Duzzter\n");
    printf("  list       Список ботов\n\n");
    printf("Авторизация:\n");
    printf("  login      Войти в Duzzter\n");
    printf("  logout     Выйти из Duzzter\n");
    printf("  auth status Статус авторизации\n\n");
    printf("Разработка:\n");
    printf("  build      Собрать бота\n");
    printf("  test       Запустить тесты\n");
    printf("  validate   Проверить проект\n");
    printf("  debug      Режим отладки\n\n");
    printf("Управление:\n");
    printf("  run        Запустить бота\n");
    printf("  stop       Остановить бота\n");
    printf("  restart    Перезапустить бота\n");
    printf("  status     Статус бота\n");
    printf("  logs       Логи бота\n\n");
    printf("Публикация:\n");
    printf("  publish    Опубликовать бота\n");
    printf("  unpublish  Снять с публикации\n");
    printf("  version    Версия бота\n");
    printf("  rollback   Откат версии\n\n");
    printf("Скачивание и установка:\n");
    printf("  download   Скачать пакет бота\n");
    printf("  install    Установить Runtime Agent\n");
    printf("  deploy     Развернуть бота\n");
    printf("  update     Обновить бота\n");
    printf("  uninstall  Удалить бота\n\n");
    printf("Диагностика:\n");
    printf("  doctor     Проверка системы\n");
    printf("  connection Проверка соединения\n");
    printf("  resources  Ресурсы бота\n\n");
    printf("Восстановление:\n");
    printf("  Gleb.redeath  Восстановить проект после Ulyana()\n\n");
}

int main(int argc, char **argv) {
    if (argc < 2) {
        print_help();
        return 0;
    }

    int cmd_start = 1;
    if (argc >= 3 && strcmp(argv[1], "bot") == 0) {
        cmd_start = 2;
    }

    if (cmd_start >= argc) {
        print_help();
        return 0;
    }

    const char *command = argv[cmd_start];
    int cmd_argc = argc - cmd_start - 1;
    char **cmd_argv = &argv[cmd_start + 1];

    CommandResult *result = NULL;

    if (strcmp(command, "login") == 0) {
        result = cmd_bot_login(cmd_argc, cmd_argv);
    } else if (strcmp(command, "logout") == 0) {
        result = cmd_bot_logout(cmd_argc, cmd_argv);
    } else if (strcmp(command, "auth") == 0 && cmd_argc > 0 && strcmp(cmd_argv[0], "status") == 0) {
        result = cmd_bot_auth_status(cmd_argc - 1, cmd_argv + 1);
    } else if (strcmp(command, "create") == 0) {
        result = cmd_bot_create(cmd_argc, cmd_argv);
    } else if (strcmp(command, "init") == 0) {
        result = cmd_bot_init(cmd_argc, cmd_argv);
    } else if (strcmp(command, "clone") == 0) {
        result = cmd_bot_clone(cmd_argc, cmd_argv);
    } else if (strcmp(command, "list") == 0) {
        result = cmd_bot_list(cmd_argc, cmd_argv);
    } else if (strcmp(command, "run") == 0) {
        result = cmd_bot_run(cmd_argc, cmd_argv);
    } else if (strcmp(command, "stop") == 0) {
        result = cmd_bot_stop(cmd_argc, cmd_argv);
    } else if (strcmp(command, "restart") == 0) {
        result = cmd_bot_restart(cmd_argc, cmd_argv);
    } else if (strcmp(command, "status") == 0) {
        result = cmd_bot_status(cmd_argc, cmd_argv);
    } else if (strcmp(command, "logs") == 0) {
        result = cmd_bot_logs(cmd_argc, cmd_argv);
    } else if (strcmp(command, "build") == 0) {
        result = cmd_bot_build(cmd_argc, cmd_argv);
    } else if (strcmp(command, "test") == 0) {
        result = cmd_bot_test(cmd_argc, cmd_argv);
    } else if (strcmp(command, "validate") == 0) {
        result = cmd_bot_validate(cmd_argc, cmd_argv);
    } else if (strcmp(command, "debug") == 0) {
        result = cmd_bot_debug(cmd_argc, cmd_argv);
    } else if (strcmp(command, "publish") == 0) {
        result = cmd_bot_publish(cmd_argc, cmd_argv);
    } else if (strcmp(command, "unpublish") == 0) {
        result = cmd_bot_unpublish(cmd_argc, cmd_argv);
    } else if (strcmp(command, "version") == 0) {
        result = cmd_bot_version(cmd_argc, cmd_argv);
    } else if (strcmp(command, "rollback") == 0) {
        result = cmd_bot_rollback(cmd_argc, cmd_argv);
    } else if (strcmp(command, "download") == 0) {
        result = cmd_bot_download(cmd_argc, cmd_argv);
    } else if (strcmp(command, "install") == 0) {
        result = cmd_bot_install(cmd_argc, cmd_argv);
    } else if (strcmp(command, "deploy") == 0) {
        result = cmd_bot_deploy(cmd_argc, cmd_argv);
    } else if (strcmp(command, "update") == 0) {
        result = cmd_bot_update(cmd_argc, cmd_argv);
    } else if (strcmp(command, "uninstall") == 0) {
        result = cmd_bot_uninstall(cmd_argc, cmd_argv);
    } else if (strcmp(command, "doctor") == 0) {
        result = cmd_bot_doctor(cmd_argc, cmd_argv);
    } else if (strcmp(command, "connection") == 0) {
        result = cmd_bot_connection(cmd_argc, cmd_argv);
    } else if (strcmp(command, "resources") == 0) {
        result = cmd_bot_resources(cmd_argc, cmd_argv);
    } else if (strcmp(command, "Gleb.redeath") == 0) {
        result = cmd_bot_Gleb_redeath(cmd_argc, cmd_argv);
    } else if (strcmp(command, "--version") == 0 || strcmp(command, "-v") == 0) {
        printf("RUPT Bot CLI v%s\n", RUPT_BOT_CLI_VERSION);
        result = cmd_result_create(true, "", 0);
    } else if (strcmp(command, "--help") == 0 || strcmp(command, "-h") == 0) {
        print_help();
        result = cmd_result_create(true, "", 0);
    } else {
        printf("Неизвестная команда: %s\n", command);
        printf("Выполните 'rupt bot --help' для справки.\n");
        result = cmd_result_create(false, "Неизвестная команда", 1);
    }

    if (result) {
        if (result->message && result->message[0] != 0) {
            printf("%s\n", result->message);
        }
        int code = result->exit_code;
        cmd_result_free(result);
        return code;
    }

    return 0;
}
