#include "rupt-bot.h"
#include <time.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

static char g_config_dir[1024];
static char g_config_path[1024];
static char g_credentials_path[1024];
static char g_manifest_path[1024];

void ensure_dir(const char *path) {
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0700);
#endif
}

char *str_dup(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char *d = (char *)malloc(len);
    if (d) memcpy(d, s, len);
    return d;
}

CommandResult *cmd_result_create(bool success, const char *message, int exit_code) {
    CommandResult *r = (CommandResult *)calloc(1, sizeof(CommandResult));
    r->success = success;
    r->message = str_dup(message);
    r->exit_code = exit_code;
    return r;
}

void cmd_result_free(CommandResult *result) {
    if (!result) return;
    free(result->message);
    free(result);
}

char *get_config_dir(void) {
    if (g_config_dir[0] != 0) return g_config_dir;
    const char *home = getenv("HOME");
    if (!home) home = getenv("USERPROFILE");
    if (!home) home = ".";
    snprintf(g_config_dir, sizeof(g_config_dir), "%s/%s", home, RUPT_BOT_CONFIG_DIR);
    return g_config_dir;
}

char *get_config_path(void) {
    if (g_config_path[0] != 0) return g_config_path;
    snprintf(g_config_path, sizeof(g_config_path), "%s/%s", get_config_dir(), RUPT_BOT_CONFIG_FILE);
    return g_config_path;
}

char *get_credentials_path(void) {
    if (g_credentials_path[0] != 0) return g_credentials_path;
    snprintf(g_credentials_path, sizeof(g_credentials_path), "%s/%s", get_config_dir(), RUPT_BOT_CREDENTIALS_FILE);
    return g_credentials_path;
}

char *get_manifest_path(void) {
    if (g_manifest_path[0] != 0) return g_manifest_path;
    snprintf(g_manifest_path, sizeof(g_manifest_path), "%s/%s", ".", RUPT_BOT_MANIFEST_FILE);
    return g_manifest_path;
}

Credentials *credentials_load(void) {
    FILE *f = fopen(get_credentials_path(), "r");
    if (!f) return NULL;

    Credentials *c = (Credentials *)calloc(1, sizeof(Credentials));
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = 0;
        if (strncmp(line, "access_token=", 13) == 0)
            c->access_token = str_dup(line + 13);
        else if (strncmp(line, "refresh_token=", 14) == 0)
            c->refresh_token = str_dup(line + 14);
        else if (strncmp(line, "user_id=", 8) == 0)
            c->user_id = str_dup(line + 8);
        else if (strncmp(line, "username=", 9) == 0)
            c->username = str_dup(line + 9);
        else if (strncmp(line, "expires_at=", 11) == 0)
            c->expires_at = str_dup(line + 11);
        else if (strncmp(line, "hosting_id=", 11) == 0)
            c->hosting_id = str_dup(line + 11);
    }
    fclose(f);
    return c;
}

void credentials_save(Credentials *creds) {
    ensure_dir(get_config_dir());
    FILE *f = fopen(get_credentials_path(), "w");
    if (!f) return;
    if (creds->access_token) fprintf(f, "access_token=%s\n", creds->access_token);
    if (creds->refresh_token) fprintf(f, "refresh_token=%s\n", creds->refresh_token);
    if (creds->user_id) fprintf(f, "user_id=%s\n", creds->user_id);
    if (creds->username) fprintf(f, "username=%s\n", creds->username);
    if (creds->expires_at) fprintf(f, "expires_at=%s\n", creds->expires_at);
    if (creds->hosting_id) fprintf(f, "hosting_id=%s\n", creds->hosting_id);
    fclose(f);
}

void credentials_clear(void) {
    remove(get_credentials_path());
}

bool credentials_is_valid(Credentials *creds) {
    if (!creds) return false;
    if (!creds->access_token || !creds->user_id) return false;
    if (creds->expires_at) {
        time_t now = time(NULL);
        time_t exp = atol(creds->expires_at);
        if (now >= exp) return false;
    }
    return true;
}

BotConfig *bot_config_load(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return NULL;

    BotConfig *c = (BotConfig *)calloc(1, sizeof(BotConfig));
    c->status = BOT_STATUS_CREATED;
    c->is_published = false;
    c->tag_count = 0;
    c->tags = NULL;

    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = 0;
        if (strncmp(line, "bot_id=", 7) == 0)
            c->bot_id = str_dup(line + 7);
        else if (strncmp(line, "name=", 5) == 0)
            c->name = str_dup(line + 5);
        else if (strncmp(line, "description=", 12) == 0)
            c->description = str_dup(line + 12);
        else if (strncmp(line, "version=", 8) == 0)
            c->version = str_dup(line + 8);
        else if (strncmp(line, "entry_point=", 12) == 0)
            c->entry_point = str_dup(line + 12);
        else if (strncmp(line, "runtime=", 8) == 0)
            c->runtime = str_dup(line + 8);
        else if (strncmp(line, "status=", 7) == 0)
            c->status = bot_status_from_string(line + 7);
        else if (strncmp(line, "owner_id=", 9) == 0)
            c->owner_id = str_dup(line + 9);
        else if (strncmp(line, "is_published=", 13) == 0)
            c->is_published = strcmp(line + 13, "true") == 0;
    }
    fclose(f);
    return c;
}

void bot_config_free(BotConfig *config) {
    if (!config) return;
    free(config->bot_id); free(config->name); free(config->description);
    free(config->version); free(config->entry_point); free(config->runtime);
    free(config->owner_id); free(config->created_at); free(config->updated_at);
    for (int i = 0; i < config->tag_count; i++) free(config->tags[i]);
    free(config->tags);
    free(config);
}

HostOS detect_os(void) {
#ifdef _WIN32
    return OS_WINDOWS;
#elif __linux__
    return OS_LINUX;
#elif __APPLE__
    return OS_MACOS;
#else
    return OS_UNKNOWN;
#endif
}

HostArch detect_arch(void) {
#ifdef _M_X64
    return ARCH_X86_64;
#elif __x86_64__
    return ARCH_X86_64;
#elif _M_ARM64 || __aarch64__
    return ARCH_ARM64;
#elif _M_IX86 || __i386__
    return ARCH_X86;
#else
    return ARCH_UNKNOWN;
#endif
}

const char *bot_status_to_string(BotStatus status) {
    switch (status) {
        case BOT_STATUS_CREATED: return "CREATED";
        case BOT_STATUS_BUILDING: return "BUILDING";
        case BOT_STATUS_BUILT: return "BUILT";
        case BOT_STATUS_PUBLISHED: return "PUBLISHED";
        case BOT_STATUS_INSTALLING: return "INSTALLING";
        case BOT_STATUS_CONNECTING: return "CONNECTING";
        case BOT_STATUS_RUNNING: return "RUNNING";
        case BOT_STATUS_STOPPING: return "STOPPING";
        case BOT_STATUS_STOPPED: return "STOPPED";
        case BOT_STATUS_DISCONNECTED: return "DISCONNECTED";
        case BOT_STATUS_ERROR: return "ERROR";
        case BOT_STATUS_DISABLED: return "DISABLED";
        default: return "UNKNOWN";
    }
}

BotStatus bot_status_from_string(const char *str) {
    if (!str) return BOT_STATUS_CREATED;
    if (strcmp(str, "BUILDING") == 0) return BOT_STATUS_BUILDING;
    if (strcmp(str, "BUILT") == 0) return BOT_STATUS_BUILT;
    if (strcmp(str, "PUBLISHED") == 0) return BOT_STATUS_PUBLISHED;
    if (strcmp(str, "INSTALLING") == 0) return BOT_STATUS_INSTALLING;
    if (strcmp(str, "CONNECTING") == 0) return BOT_STATUS_CONNECTING;
    if (strcmp(str, "RUNNING") == 0) return BOT_STATUS_RUNNING;
    if (strcmp(str, "STOPPING") == 0) return BOT_STATUS_STOPPING;
    if (strcmp(str, "STOPPED") == 0) return BOT_STATUS_STOPPED;
    if (strcmp(str, "DISCONNECTED") == 0) return BOT_STATUS_DISCONNECTED;
    if (strcmp(str, "ERROR") == 0) return BOT_STATUS_ERROR;
    if (strcmp(str, "DISABLED") == 0) return BOT_STATUS_DISABLED;
    return BOT_STATUS_CREATED;
}

CommandResult *api_request(const char *method, const char *path, const char *body, Credentials *creds) {
    char url[1024];
    snprintf(url, sizeof(url), "%s/%s%s", RUPT_BOT_API_BASE, RUPT_BOT_API_VERSION, path);

    printf("[API] %s %s\n", method, url);
    if (body) printf("[API] Body: %s\n", body);
    if (creds && creds->access_token) {
        printf("[API] Auth: Bearer ***\n");
    }

    return cmd_result_create(true, "API request simulated", 0);
}
