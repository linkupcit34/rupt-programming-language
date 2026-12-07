#ifndef RUPT_BOT_H
#define RUPT_BOT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>

#define RUPT_BOT_CLI_VERSION "1.0.0"
#define RUPT_BOT_API_VERSION "v1"
#define RUPT_BOT_API_BASE "https://api.duzzter.com"

#define RUPT_BOT_CONFIG_DIR ".rupt-bot"
#define RUPT_BOT_CONFIG_FILE "config.json"
#define RUPT_BOT_CREDENTIALS_FILE "credentials.json"
#define RUPT_BOT_MANIFEST_FILE "rupt-bot.json"

typedef enum {
    BOT_STATUS_CREATED,
    BOT_STATUS_BUILDING,
    BOT_STATUS_BUILT,
    BOT_STATUS_PUBLISHED,
    BOT_STATUS_INSTALLING,
    BOT_STATUS_CONNECTING,
    BOT_STATUS_RUNNING,
    BOT_STATUS_STOPPING,
    BOT_STATUS_STOPPED,
    BOT_STATUS_DISCONNECTED,
    BOT_STATUS_ERROR,
    BOT_STATUS_DISABLED
} BotStatus;

typedef enum {
    OS_UNKNOWN,
    OS_LINUX,
    OS_WINDOWS,
    OS_MACOS
} HostOS;

typedef enum {
    ARCH_UNKNOWN,
    ARCH_X86_64,
    ARCH_ARM64,
    ARCH_X86
} HostArch;

typedef struct {
    char *bot_id;
    char *name;
    char *description;
    char *version;
    char *entry_point;
    char *runtime;
    BotStatus status;
    char *owner_id;
    char *created_at;
    char *updated_at;
    char **tags;
    int tag_count;
    bool is_published;
} BotConfig;

typedef struct {
    char *access_token;
    char *refresh_token;
    char *user_id;
    char *username;
    char *expires_at;
    char *hosting_id;
} Credentials;

typedef struct {
    char *hosting_id;
    char *hostname;
    HostOS os;
    HostArch arch;
    bool agent_connected;
    char *agent_version;
    char *connected_at;
    int bot_count;
} HostingStatus;

typedef struct {
    bool success;
    char *message;
    int exit_code;
} CommandResult;

char *str_dup(const char *s);
void ensure_dir(const char *path);

CommandResult *cmd_result_create(bool success, const char *message, int exit_code);
void cmd_result_free(CommandResult *result);
BotConfig *bot_config_load(const char *path);
void bot_config_free(BotConfig *config);
Credentials *credentials_load(void);
void credentials_save(Credentials *creds);
void credentials_clear(void);
bool credentials_is_valid(Credentials *creds);
HostOS detect_os(void);
HostArch detect_arch(void);
const char *bot_status_to_string(BotStatus status);
BotStatus bot_status_from_string(const char *str);

char *get_config_dir(void);
char *get_config_path(void);
char *get_credentials_path(void);
char *get_manifest_path(void);

CommandResult *api_request(const char *method, const char *path, const char *body, Credentials *creds);

#endif
