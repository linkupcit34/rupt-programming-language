#include "rupt.h"
#include "bc.h"
#include <stdlib.h>
#include <string.h>

#define VM_STACK_INIT 256

VM *vm_new(void) {
    VM *vm = calloc(1, sizeof(VM));
    vm->cap = VM_STACK_INIT;
    vm->stack = calloc(vm->cap, sizeof(Value*));
    vm->sp = 0;
    vm->env = env_new(NULL);
    vm->signal = SIG_NONE;
    vm->retval = NULL;
    return vm;
}

void vm_free(VM *vm) {
    if (!vm) return;
    for (int i = 0; i < vm->sp; i++) {
        if (vm->stack[i]) val_release(vm->stack[i]);
    }
    free(vm->stack);
    if (vm->env) {
        /* env is managed separately, don't free here unless we own it */
    }
    free(vm);
}

static void vm_push(VM *vm, Value *v) {
    if (vm->sp == vm->cap) {
        vm->cap *= 2;
        vm->stack = realloc(vm->stack, vm->cap * sizeof(Value*));
    }
    vm->stack[vm->sp++] = v;
}

static Value *vm_pop(VM *vm) {
    if (vm->sp == 0) return NULL;
    return vm->stack[--vm->sp];
}

static Value *vm_peek(VM *vm) {
    if (vm->sp == 0) return NULL;
    return vm->stack[vm->sp - 1];
}

static Value *vm_get_var(VM *vm, const char *name) {
    Value *v = env_get(vm->env, name);
    return v ? val_retain(v) : NULL;
}

static void vm_set_var(VM *vm, const char *name, Value *v) {
    env_set(vm->env, name, v);
}

/* Builtin dispatch */
static Value *vm_call_builtin(VM *vm, const char *name, int argc, Value **args) {
    BuiltinFn bf = builtin_lookup(name);
    if (bf) return bf(argc, args);
    /* User function */
    Value *fv = env_get(vm->env, name);
    if (fv && fv->type == VAL_FUNC) {
        return call_function(fv->as.func, args, argc, vm->env);
    }
    return NULL;
}

Value *vm_run(VM *vm, BCFunc *main_func) {
    vm->func = main_func;
    vm->pc = 0;
    vm->signal = SIG_NONE;
    vm->retval = NULL;

    int code_count = main_func->count;
    BCInst *code = main_func->code;

    while (vm->pc < code_count && vm->signal == SIG_NONE) {
        BCInst *ins = &code[vm->pc];
        vm->pc++;

        switch (ins->op) {
            case BC_HALT:
                vm->signal = SIG_NONE;
                goto done;

            case BC_LOAD_CONST: {
                Value *c = main_func->consts[ins->arg];
                vm_push(vm, val_retain(c));
                break;
            }
            case BC_LOAD_NULL:
                vm_push(vm, val_null());
                break;
            case BC_LOAD_BOOL:
                vm_push(vm, val_bool(ins->arg));
                break;
            case BC_LOAD_VAR: {
                Value *v = vm_get_var(vm, main_func->varnames[ins->arg]);
                if (!v) v = val_null();
                else v = val_retain(v);
                vm_push(vm, v);
                break;
            }
            case BC_STORE_VAR: {
                Value *v = vm_pop(vm);
                if (!v) v = val_null();
                vm_set_var(vm, main_func->varnames[ins->arg], v);
                val_release(v);
                break;
            }
            case BC_LOAD_ATTR: {
                Value *t = vm_pop(vm);
                if (!t) t = val_null();
                Value *r = val_null();
                if (t->type == VAL_INSTANCE) {
                    Instance *inst = t->as.inst;
                    for (int i = 0; i < inst->field_count; i++) {
                        if (strcmp(inst->fields[i], main_func->varnames[ins->arg]) == 0) {
                            r = val_retain(inst->field_vals[i]);
                            break;
                        }
                    }
                    if (r->type == VAL_NULL && r->refcount == 1) {
                        /* try method */
                        Function *m = find_method(inst->cls, main_func->varnames[ins->arg]);
                        if (m) {
                            Function *b = calloc(1, sizeof(Function));
                            b->name = strdup(m->name);
                            b->param_count = m->param_count - 1;
                            if (b->param_count > 0) {
                                b->params = malloc(b->param_count * sizeof(char*));
                                for (int i = 0; i < b->param_count; i++)
                                    b->params[i] = strdup(m->params[i + 1]);
                            }
                            b->body = m->body;
                            Env *ce = env_new(m->closure ? m->closure : vm->env);
                            env_set(ce, m->params[0], t);
                            b->closure = ce;
                            Value *fv = val_new(VAL_FUNC);
                            fv->as.func = b;
                            r = fv;
                        }
                    }
                } else if (t->type == VAL_MAP) {
                    Value *mv = map_get(t, main_func->varnames[ins->arg]);
                    if (mv) r = val_retain(mv);
                }
                val_release(t);
                vm_push(vm, r);
                break;
            }
            case BC_STORE_ATTR: {
                Value *v = vm_pop(vm);
                Value *t = vm_pop(vm);
                if (!t) t = val_null();
                if (!v) v = val_null();
                if (t->type == VAL_INSTANCE) {
                    Instance *inst = t->as.inst;
                    int found = 0;
                    for (int i = 0; i < inst->field_count; i++) {
                        if (strcmp(inst->fields[i], main_func->varnames[ins->arg]) == 0) {
                            val_release(inst->field_vals[i]);
                            inst->field_vals[i] = val_retain(v);
                            found = 1;
                            break;
                        }
                    }
                    if (!found) {
                        if (inst->field_count == inst->field_cap) {
                            inst->field_cap = inst->field_cap ? inst->field_cap * 2 : 4;
                            inst->fields = realloc(inst->fields, inst->field_cap * sizeof(char*));
                            inst->field_vals = realloc(inst->field_vals, inst->field_cap * sizeof(Value*));
                        }
                        inst->fields[inst->field_count] = strdup(main_func->varnames[ins->arg]);
                        inst->field_vals[inst->field_count] = val_retain(v);
                        inst->field_count++;
                    }
                }
                val_release(t);
                val_release(v);
                break;
            }
            case BC_LOAD_INDEX: {
                Value *idx = vm_pop(vm);
                Value *t = vm_pop(vm);
                if (!t) t = val_null();
                if (!idx) idx = val_null();
                Value *r = val_null();
                if (t->type == VAL_LIST) {
                    long long i = (idx->type == VAL_INT) ? idx->as.integer : (long long)idx->as.floating;
                    if (i < 0) i += t->as.list.count;
                    if (i >= 0 && i < t->as.list.count) r = val_retain(t->as.list.items[i]);
                } else if (t->type == VAL_STR) {
                    long long i = (idx->type == VAL_INT) ? idx->as.integer : (long long)idx->as.floating;
                    if (i < 0) i += strlen(t->as.string);
                    if (i >= 0 && i < (long long)strlen(t->as.string)) {
                        char buf[2] = { t->as.string[i], 0 };
                        r = val_str(buf);
                    }
                } else if (t->type == VAL_MAP) {
                    if (idx->type == VAL_STR) {
                        Value *mv = map_get(t, idx->as.string);
                        if (mv) r = val_retain(mv);
                    }
                }
                val_release(t);
                val_release(idx);
                vm_push(vm, r);
                break;
            }
            case BC_STORE_INDEX: {
                Value *v = vm_pop(vm);
                Value *idx = vm_pop(vm);
                Value *t = vm_pop(vm);
                if (!t) t = val_null();
                if (!v) v = val_null();
                if (!idx) idx = val_null();
                if (t->type == VAL_LIST) {
                    long long i = (idx->type == VAL_INT) ? idx->as.integer : (long long)idx->as.floating;
                    if (i < 0) i += t->as.list.count;
                    if (i >= 0 && i < t->as.list.count) {
                        val_release(t->as.list.items[i]);
                        t->as.list.items[i] = val_retain(v);
                    }
                } else if (t->type == VAL_MAP && idx->type == VAL_STR) {
                    map_set(t, idx->as.string, v);
                }
                val_release(t);
                val_release(idx);
                val_release(v);
                break;
            }
            case BC_CALL: {
                int argc = ins->arg;
                Value **args = argc ? malloc(argc * sizeof(Value*)) : NULL;
                for (int i = argc - 1; i >= 0; i--) {
                    args[i] = vm_pop(vm);
                }
                Value *callee = vm_pop(vm);
                if (!callee) callee = val_null();
                Value *result = NULL;
                if (callee->type == VAL_STR) {
                    /* Builtin function call by name */
                    BuiltinFn bf = builtin_lookup(callee->as.string);
                    if (bf) {
                        result = bf(argc, args);
                    } else {
                        fprintf(stderr, "NameError: %s is not defined\n", callee->as.string);
                        vm->signal = SIG_EXCEPTION;
                        result = val_null();
                    }
                } else if (callee->type == VAL_FUNC) {
                    result = call_function(callee->as.func, args, argc, vm->env);
                } else {
                    result = val_null();
                }
                val_release(callee);
                for (int i = 0; i < argc; i++) {
                    if (args[i]) val_release(args[i]);
                }
                free(args);
                if (!result) result = val_null();
                vm_push(vm, result);
                break;
            }
            case BC_RETURN: {
                Value *ret = vm_pop(vm);
                if (!ret) ret = val_null();
                vm->retval = ret;
                vm->signal = SIG_RETURN;
                goto done;
            }
            case BC_BUILD_LIST: {
                int cnt = ins->arg;
                Value *l = val_list();
                for (int i = 0; i < cnt; i++) {
                    Value *item = vm_pop(vm);
                    list_append(l, item);
                    if (item) val_release(item);
                }
                vm_push(vm, l);
                break;
            }
            case BC_BUILD_MAP: {
                int cnt = ins->arg;
                Value *m = val_map();
                for (int i = 0; i < cnt; i++) {
                    Value *val = vm_pop(vm);
                    Value *key = vm_pop(vm);
                    if (key && key->type == VAL_STR) {
                        map_set(m, key->as.string, val ? val : val_null());
                    }
                    if (key) val_release(key);
                    if (val) val_release(val);
                }
                vm_push(vm, m);
                break;
            }
            case BC_BUILD_RANGE: {
                Value *step = vm_pop(vm);
                Value *stop = vm_pop(vm);
                Value *start = vm_pop(vm);
                if (!start) start = val_int(0);
                if (!stop) stop = val_int(0);
                if (!step) step = val_int(1);
                long long s = start->type == VAL_INT ? start->as.integer : (long long)start->as.floating;
                long long e = stop->type == VAL_INT ? stop->as.integer : (long long)stop->as.floating;
                long long st = step->type == VAL_INT ? step->as.integer : (long long)step->as.floating;
                val_release(start);
                val_release(stop);
                val_release(step);
                Value *r = calloc(1, sizeof(Value));
                r->type = VAL_RANGE;
                r->refcount = 1;
                r->as.range.cur = s;
                r->as.range.end = e;
                r->as.range.step = st;
                r->as.range.done = 0;
                vm_push(vm, r);
                break;
            }
            case BC_ITER_NEXT: {
                Value *r = vm_pop(vm);
                if (!r || r->type != VAL_RANGE) {
                    vm_push(vm, val_int(0));
                    break;
                }
                long long cur = r->as.range.cur;
                long long end = r->as.range.end;
                long long step = r->as.range.step;
                int has_next;
                if (step > 0) has_next = (cur < end);
                else has_next = (cur > end);
                if (has_next) {
                    vm_push(vm, val_int(cur)); /* push current value */
                    r->as.range.cur += step;   /* advance range */
                    vm_push(vm, val_int(1));   /* has_next = true */
                    /* range is NOT pushed back - caller duplicated it */
                } else {
                    val_release(r);
                    vm_push(vm, val_int(0));   /* has_next = false */
                }
                break;
            }
            case BC_JUMP:
                vm->pc = ins->arg;
                break;
            case BC_JUMP_IF_FALSE: {
                Value *v = vm_pop(vm);
                int truthy = v ? val_truthy(v) : 0;
                if (v) val_release(v);
                if (!truthy) vm->pc = ins->arg;
                break;
            }
            case BC_JUMP_IF_TRUE: {
                Value *v = vm_pop(vm);
                int truthy = v ? val_truthy(v) : 0;
                if (v) val_release(v);
                if (truthy) vm->pc = ins->arg;
                break;
            }
            case BC_POP: {
                Value *v = vm_pop(vm);
                if (v) val_release(v);
                break;
            }
            case BC_DUP: {
                Value *v = vm_peek(vm);
                if (v) vm_push(vm, val_retain(v));
                break;
            }
            /* Binary ops */
            case BC_ADD: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                Value *res = val_null();
                if (l->type == VAL_STR || r->type == VAL_STR) {
                    char buf[4096];
                    char *ls = strdup(val_to_str(l));
                    char *rs = strdup(val_to_str(r));
                    snprintf(buf, 4096, "%s%s", ls, rs);
                    free(ls); free(rs);
                    res = val_str(buf);
                } else if (l->type == VAL_LIST && r->type == VAL_LIST) {
                    res = val_list();
                    for (int i = 0; i < l->as.list.count; i++) list_append(res, l->as.list.items[i]);
                    for (int i = 0; i < r->as.list.count; i++) list_append(res, r->as.list.items[i]);
                } else if (l->type == VAL_INT && r->type == VAL_INT) {
                    res = val_int(l->as.integer + r->as.integer);
                } else {
                    double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                    double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                    res = val_float(dl + dr);
                }
                val_release(l);
                val_release(r);
                vm_push(vm, res);
                break;
            }
            case BC_SUB: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                Value *res = val_null();
                if (l->type == VAL_INT && r->type == VAL_INT) {
                    res = val_int(l->as.integer - r->as.integer);
                } else {
                    double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                    double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                    res = val_float(dl - dr);
                }
                val_release(l);
                val_release(r);
                vm_push(vm, res);
                break;
            }
            case BC_MUL: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                Value *res = val_null();
                if (l->type == VAL_INT && r->type == VAL_INT) {
                    res = val_int(l->as.integer * r->as.integer);
                } else {
                    double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                    double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                    res = val_float(dl * dr);
                }
                val_release(l);
                val_release(r);
                vm_push(vm, res);
                break;
            }
            case BC_DIV: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                val_release(l);
                val_release(r);
                vm_push(vm, val_float(dl / dr));
                break;
            }
            case BC_EQ: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                int e = val_equals(l, r);
                val_release(l);
                val_release(r);
                vm_push(vm, val_bool(e));
                break;
            }
            case BC_NE: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                int e = val_equals(l, r);
                val_release(l);
                val_release(r);
                vm_push(vm, val_bool(!e));
                break;
            }
            case BC_LT: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                int res = 0;
                if (l->type == VAL_STR && r->type == VAL_STR) res = strcmp(l->as.string, r->as.string) < 0;
                else {
                    double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                    double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                    res = dl < dr;
                }
                val_release(l);
                val_release(r);
                vm_push(vm, val_bool(res));
                break;
            }
            case BC_GT: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                int res = 0;
                if (l->type == VAL_STR && r->type == VAL_STR) res = strcmp(l->as.string, r->as.string) > 0;
                else {
                    double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                    double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                    res = dl > dr;
                }
                val_release(l);
                val_release(r);
                vm_push(vm, val_bool(res));
                break;
            }
            case BC_LE: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                int res = 0;
                if (l->type == VAL_STR && r->type == VAL_STR) res = strcmp(l->as.string, r->as.string) <= 0;
                else {
                    double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                    double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                    res = dl <= dr;
                }
                val_release(l);
                val_release(r);
                vm_push(vm, val_bool(res));
                break;
            }
            case BC_GE: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                int res = 0;
                if (l->type == VAL_STR && r->type == VAL_STR) res = strcmp(l->as.string, r->as.string) >= 0;
                else {
                    double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                    double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                    res = dl >= dr;
                }
                val_release(l);
                val_release(r);
                vm_push(vm, val_bool(res));
                break;
            }
            case BC_AND: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                int lt = l ? val_truthy(l) : 0;
                int rt = r ? val_truthy(r) : 0;
                if (l) val_release(l);
                if (r) val_release(r);
                vm_push(vm, val_bool(lt && rt));
                break;
            }
            case BC_OR: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                int lt = l ? val_truthy(l) : 0;
                int rt = r ? val_truthy(r) : 0;
                if (l) val_release(l);
                if (r) val_release(r);
                vm_push(vm, val_bool(lt || rt));
                break;
            }
            case BC_NOT: {
                Value *v = vm_pop(vm);
                int t = v ? val_truthy(v) : 0;
                if (v) val_release(v);
                vm_push(vm, val_bool(!t));
                break;
            }
            case BC_IS: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                int e = (l == r);
                val_release(l);
                val_release(r);
                vm_push(vm, val_bool(e));
                break;
            }
            case BC_ISNOT: {
                Value *r = vm_pop(vm);
                Value *l = vm_pop(vm);
                if (!l) l = val_null();
                if (!r) r = val_null();
                int e = (l != r);
                val_release(l);
                val_release(r);
                vm_push(vm, val_bool(!e));
                break;
            }
            case BC_NEG: {
                Value *v = vm_pop(vm);
                if (!v) v = val_null();
                Value *res = val_null();
                if (v->type == VAL_INT) res = val_int(-v->as.integer);
                else if (v->type == VAL_FLOAT) res = val_float(-v->as.floating);
                else res = val_null();
                val_release(v);
                vm_push(vm, res);
                break;
            }
            default:
                break;
        }
    }
done:;
    return vm->retval ? vm->retval : val_null();
}
