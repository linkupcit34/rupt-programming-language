#include "rupt.h"
#include <string.h>

static unsigned int hash_str(const char *s) {
    unsigned int h = 5381;
    while (*s) h = ((h << 5) + h) + (unsigned char)*s++;
    return h;
}

Env *env_new(Env *parent) {
    Env *e = calloc(1, sizeof(Env));
    e->cap = ENV_INIT_CAP;
    e->keys = calloc(e->cap, sizeof(char*));
    e->vals = calloc(e->cap, sizeof(Value*));
    e->parent = parent;
    return e;
}

static void env_grow(Env *e) {
    int old_cap = e->cap;
    char **old_keys = e->keys;
    Value **old_vals = e->vals;
    
    e->cap = old_cap * 2;
    e->keys = calloc(e->cap, sizeof(char*));
    e->vals = calloc(e->cap, sizeof(Value*));
    
    for (int i = 0; i < old_cap; i++) {
        if (old_keys[i]) {
            unsigned int idx = hash_str(old_keys[i]) & (e->cap - 1);
            while (e->keys[idx]) idx = (idx + 1) & (e->cap - 1);
            e->keys[idx] = old_keys[i];
            e->vals[idx] = old_vals[i];
        }
    }
    free(old_keys);
    free(old_vals);
}

Value *env_get(Env *e, const char *name) {
    while (e) {
        unsigned int idx = hash_str(name) & (e->cap - 1);
        while (e->keys[idx]) {
            if (strcmp(e->keys[idx], name) == 0) return e->vals[idx];
            idx = (idx + 1) & (e->cap - 1);
        }
        e = e->parent;
    }
    return NULL;
}

int env_has(Env *e, const char *name) {
    while (e) {
        unsigned int idx = hash_str(name) & (e->cap - 1);
        while (e->keys[idx]) {
            if (strcmp(e->keys[idx], name) == 0) return 1;
            idx = (idx + 1) & (e->cap - 1);
        }
        e = e->parent;
    }
    return 0;
}

void env_set(Env *e, const char *name, Value *v) {
    unsigned int idx = hash_str(name) & (e->cap - 1);
    
    // Check if key already exists
    while (e->keys[idx]) {
        if (strcmp(e->keys[idx], name) == 0) {
            val_release(e->vals[idx]);
            e->vals[idx] = val_retain(v);
            return;
        }
        idx = (idx + 1) & (e->cap - 1);
    }
    
    // Grow if load factor > 0.7
    if ((e->count + 1) * 10 >= e->cap * 7) {
        env_grow(e);
        idx = hash_str(name) & (e->cap - 1);
        while (e->keys[idx]) idx = (idx + 1) & (e->cap - 1);
    }
    
    e->keys[idx] = strdup(name);
    e->vals[idx] = val_retain(v);
    e->count++;
}
