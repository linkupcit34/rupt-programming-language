#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "rupt.h"

static Value *rupt_call_func(Env *env, const char *name, int argc, Value **args) {
    Value *fv = env_get(env, name);
    if (fv && fv->type == VAL_FUNC) return call_function(fv->as.func, args, argc, env);
    if (strcmp(name, "print") == 0) {
        for (int i = 0; i < argc; i++) { if (i) printf(" "); printf("%s", val_to_str(args[i])); }
        printf("\n"); return val_null(); }
    return val_null();
}

static Value *rupt_unary(const char *op, Value *v) {
    if (strcmp(op, "-") == 0) { if (v->type == VAL_INT) return val_int(-v->as.integer); if (v->type == VAL_FLOAT) return val_float(-v->as.floating); return v; }
    if (strcmp(op, "not") == 0) return val_bool(!val_truthy(v)); return v;
}

static Value *rupt_binary(const char *op, Value *l, Value *r) {
    if (strcmp(op, "+") == 0) { if (l->type == VAL_INT && r->type == VAL_INT) return val_int(l->as.integer + r->as.integer); return val_float((l->type==VAL_INT?(double)l->as.integer:l->as.floating) + (r->type==VAL_INT?(double)r->as.integer:r->as.floating)); }
    if (strcmp(op, "-") == 0) { if (l->type == VAL_INT && r->type == VAL_INT) return val_int(l->as.integer - r->as.integer); return val_float((l->type==VAL_INT?(double)l->as.integer:l->as.floating) - (r->type==VAL_INT?(double)r->as.integer:r->as.floating)); }
    if (strcmp(op, "*") == 0) { if (l->type == VAL_INT && r->type == VAL_INT) return val_int(l->as.integer * r->as.integer); return val_float((l->type==VAL_INT?(double)l->as.integer:l->as.floating) * (r->type==VAL_INT?(double)r->as.integer:r->as.floating)); }
    if (strcmp(op, "/") == 0) return val_float((l->type==VAL_INT?(double)l->as.integer:l->as.floating) / (r->type==VAL_INT?(double)r->as.integer:r->as.floating));
    if (strcmp(op, "==") == 0) return val_bool(val_equals(l, r));
    if (strcmp(op, "!=") == 0) return val_bool(!val_equals(l, r));
    if (strcmp(op, "<") == 0 || strcmp(op, ">") == 0 || strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0) {
        double dl = l->type == VAL_INT ? (double)l->as.integer : l->as.floating;
        double dr = r->type == VAL_INT ? (double)r->as.integer : r->as.floating;
        if (strcmp(op, "<") == 0) return val_bool(dl < dr);
        if (strcmp(op, ">") == 0) return val_bool(dl > dr);
        if (strcmp(op, "<=") == 0) return val_bool(dl <= dr);
        return val_bool(dl >= dr); }
}

int main(int argc, char **argv) {
    Env *env = env_new(NULL);
    Frame fr; fr.signal = SIG_NONE; fr.retval = NULL; fr.exc = NULL;
        { Value *__v = rupt_call_func(env, "print", 1, (Value*[]){val_str("Hello from RUPT runtime test!")}); if (__v) val_release(__v); }
        { Value *__v = val_int(42); env_set(env, "x", __v); if (__v) val_release(__v); }
        { Value *__v = rupt_call_func(env, "print", 1, (Value*[]){env_get(env, "x")}); if (__v) val_release(__v); }
        if (!val_truthy(rupt_binary(">", env_get(env, "x"), val_int(10)))) goto L0;
        { Value *__v = rupt_call_func(env, "print", 1, (Value*[]){val_str("big")}); if (__v) val_release(__v); }
goto L0;
L0:
        /* fn add: runtime function definition needed */
        { Value *__v = rupt_call_func(env, "print", 1, (Value*[]){rupt_call_func(env, "add", 2, (Value*[]){val_int(3), val_int(4)})}); if (__v) val_release(__v); }
    printf("by cit\n");
    return 0;
}
