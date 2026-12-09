#include "rupt.h"
#include "bc.h"
#include <stdio.h>
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(sz + 1);
    fread(buf, 1, sz, f);
    buf[sz] = 0;
    fclose(f);
    return buf;
}

static void run_source(const char *src, Env *env) {
    const char *p = src;
    if (strncmp(p, "\xEF\xBB\xBF", 3) == 0) p += 3;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    if (strncmp(p, "rupt", 4) != 0 || (p[4] != ' ' && p[4] != '\t' && p[4] != '\n' && p[4] != '\r' && p[4] != 0)) {
        fprintf(stderr, "Error: file must start with 'rupt'\n");
        return;
    }
    ASTNode *prog = parse_source(p);
    Frame fr; fr.signal = SIG_NONE; fr.retval = NULL; fr.exc = NULL;
    exec_block(prog, env, &fr);
    if (fr.signal == SIG_EXCEPTION) {
        fprintf(stderr, "Error: exception occurred\n");
    }
    printf("by duzzter by nixx\n");
}

static void repl(Env *env) {
    char line[4096];
    printf("Rupt REPL (type 'exit' to quit)\n");
    for (;;) {
        printf(">>> ");
        if (!fgets(line, sizeof(line), stdin)) break;
        if (strncmp(line, "exit", 4) == 0) break;
        run_source(line, env);
    }
}

int main(int argc, char **argv) {
    setlocale(LC_ALL, "");
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    Env *env = env_new(NULL);
    if (argc == 1) {
        repl(env);
        return 0;
    }
    if (strcmp(argv[1], "run") == 0 && argc >= 3) {
        char *src = read_file(argv[2]);
        if (!src) { fprintf(stderr, "Cannot open file %s\n", argv[2]); return 1; }
        run_source(src, env);
        free(src);
        return 0;
    }
    char *src = read_file(argv[1]);
    if (src) {
        run_source(src, env);
        free(src);
        return 0;
    }
    fprintf(stderr, "Usage: rupt [run] <file.rupt>\n");
    return 1;
}
