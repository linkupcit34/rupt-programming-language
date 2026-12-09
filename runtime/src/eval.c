#include "rupt.h"
#include <setjmp.h>
#include <time.h>
#include <stdint.h>
#include <windows.h>
#include <math.h>
#include <string.h>

#define C_RESET   "\x1b[0m"
#define C_BOLD    "\x1b[1m"
#define C_DIM     "\x1b[2m"
#define C_RED     "\x1b[31m"
#define C_GREEN   "\x1b[32m"
#define C_YELLOW  "\x1b[33m"
#define C_BLUE    "\x1b[34m"
#define C_MAGENTA "\x1b[35m"
#define C_CYAN    "\x1b[36m"
#define C_WHITE   "\x1b[37m"

Value *call_function(Function *fn, Value **args, int argc, Env *callEnv);
Function *find_method(Class *cls, const char *name);
static Function *find_static_method(Class *cls, const char *name);
static Value *find_static_field(Class *cls, const char *name);
static int class_is_instance_of(Class *cls, Class *target);
static Value *instantiate(Class *cls, Value **args, int argc);
static Frame *FR = NULL;

/* ===== Builtin function hash table ===== */
#define BUILTIN_TABLE_SIZE 64

typedef Value *(*BuiltinFn)(int argc, Value **args);

typedef struct {
    char *name;
    BuiltinFn fn;
} BuiltinEntry;

static BuiltinEntry *builtin_table = NULL;
static int builtin_count = 0;

static unsigned int hash_builtin(const char *s) {
    unsigned int h = 5381;
    while (*s) h = ((h << 5) + h) + (unsigned char)*s++;
    return h;
}

/* Forward declarations for builtins */
static Value *builtin_print(int argc, Value **args);
static Value *builtin_len(int argc, Value **args);
static Value *builtin_range(int argc, Value **args);
static Value *builtin_type(int argc, Value **args);
static Value *builtin_max(int argc, Value **args);
static Value *builtin_min(int argc, Value **args);
static Value *builtin_abs(int argc, Value **args);
static Value *builtin_round(int argc, Value **args);
static Value *builtin_herobrine(int argc, Value **args);
static Value *builtin_Ulyana(int argc, Value **args);
static Value *builtin_isinstance(int argc, Value **args);
static void builtin_register(const char *name, BuiltinFn fn);

static void builtin_init(void) {
    if (builtin_table) return;
    builtin_table = calloc(BUILTIN_TABLE_SIZE, sizeof(BuiltinEntry));
    builtin_register("print", builtin_print);
    builtin_register("len", builtin_len);
    builtin_register("range", builtin_range);
    builtin_register("type", builtin_type);
    builtin_register("max", builtin_max);
    builtin_register("min", builtin_min);
    builtin_register("abs", builtin_abs);
    builtin_register("round", builtin_round);
    builtin_register("huesosises", builtin_herobrine);
    builtin_register("herobrine", builtin_herobrine);
    builtin_register("Ulyana", builtin_Ulyana);
    builtin_register("isinstance", builtin_isinstance);
}

static void builtin_register(const char *name, BuiltinFn fn) {
    if (!builtin_table) builtin_init();
    unsigned int idx = hash_builtin(name) & (BUILTIN_TABLE_SIZE - 1);
    while (builtin_table[idx].name) idx = (idx + 1) & (BUILTIN_TABLE_SIZE - 1);
    builtin_table[idx].name = strdup(name);
    builtin_table[idx].fn = fn;
    builtin_count++;
}

BuiltinFn builtin_lookup(const char *name) {
    if (!builtin_table) builtin_init();
    unsigned int idx = hash_builtin(name) & (BUILTIN_TABLE_SIZE - 1);
    while (builtin_table[idx].name) {
        if (strcmp(builtin_table[idx].name, name) == 0) return builtin_table[idx].fn;
        idx = (idx + 1) & (BUILTIN_TABLE_SIZE - 1);
    }
    return NULL;
}

/* Builtin implementations */
Value *builtin_print(int argc, Value **args) {
    for (int i = 0; i < argc; i++) {
        if (i) printf(" ");
        printf("%s", val_to_str(args[i]));
    }
    printf("\n");
    return val_null();
}

Value *builtin_len(int argc, Value **args) {
    long long l = 0;
    if (argc > 0 && args[0]) {
        if (args[0]->type == VAL_LIST) l = args[0]->as.list.count;
        else if (args[0]->type == VAL_STR) l = strlen(args[0]->as.string);
        else if (args[0]->type == VAL_MAP) l = args[0]->as.map.count;
    }
    return val_int(l);
}

Value *builtin_range(int argc, Value **args) {
    long long start = 0, end = 0, step = 1;
    if (argc == 1) { end = (args[0]->type == VAL_INT) ? args[0]->as.integer : (long long)args[0]->as.floating; }
    else if (argc >= 2) {
        start = args[0]->type == VAL_INT ? args[0]->as.integer : (long long)args[0]->as.floating;
        end = args[1]->type == VAL_INT ? args[1]->as.integer : (long long)args[1]->as.floating;
        if (argc >= 3) step = args[2]->type == VAL_INT ? args[2]->as.integer : (long long)args[2]->as.floating;
    }
    Value *r = calloc(1, sizeof(Value));
    r->type = VAL_RANGE; r->refcount = 1;
    r->as.range.cur = start; r->as.range.end = end; r->as.range.step = step; r->as.range.done = 0;
    return r;
}

static Value *builtin_type(int argc, Value **args) {
    if (argc < 1) return val_null();
    const char *tn = "null";
    switch (args[0]->type) {
        case VAL_NULL: tn = "null"; break;
        case VAL_BOOL: tn = "bool"; break;
        case VAL_INT: tn = "int"; break;
        case VAL_FLOAT: tn = "float"; break;
        case VAL_STR: tn = "str"; break;
        case VAL_LIST: tn = "list"; break;
        case VAL_MAP: tn = "map"; break;
        case VAL_FUNC: tn = "func"; break;
        case VAL_CLASS: tn = "class"; break;
        case VAL_INSTANCE: tn = "instance"; break;
        case VAL_MODULE: tn = "module"; break;
        case VAL_RANGE: tn = "range"; break;
        case VAL_TUPLE: tn = "tuple"; break;
        case VAL_SET: tn = "set"; break;
        case VAL_NONE: tn = "none"; break;
    }
    return val_str(tn);
}

static Value *builtin_max(int argc, Value **args) {
    if (argc < 1) return val_null();
    Value *best = args[0];
    for (int i = 1; i < argc; i++) {
        if ((args[i]->type == VAL_INT || args[i]->type == VAL_FLOAT) &&
            (best->type == VAL_INT || best->type == VAL_FLOAT)) {
            double a = args[i]->type == VAL_INT ? (double)args[i]->as.integer : args[i]->as.floating;
            double b = best->type == VAL_INT ? (double)best->as.integer : best->as.floating;
            if (a > b) best = args[i];
        }
    }
    return val_retain(best);
}

static Value *builtin_min(int argc, Value **args) {
    if (argc < 1) return val_null();
    Value *best = args[0];
    for (int i = 1; i < argc; i++) {
        if ((args[i]->type == VAL_INT || args[i]->type == VAL_FLOAT) &&
            (best->type == VAL_INT || best->type == VAL_FLOAT)) {
            double a = args[i]->type == VAL_INT ? (double)args[i]->as.integer : args[i]->as.floating;
            double b = best->type == VAL_INT ? (double)best->as.integer : best->as.floating;
            if (a < b) best = args[i];
        }
    }
    return val_retain(best);
}

static Value *builtin_abs(int argc, Value **args) {
    if (argc < 1) return val_null();
    if (args[0]->type == VAL_INT) {
        long long v = args[0]->as.integer;
        return val_int(v < 0 ? -v : v);
    } else if (args[0]->type == VAL_FLOAT) {
        double v = args[0]->as.floating;
        return val_float(v < 0 ? -v : v);
    }
    return val_null();
}

static Value *builtin_round(int argc, Value **args) {
    if (argc < 1) return val_null();
    if (args[0]->type == VAL_INT) {
        return val_retain(args[0]);
    } else if (args[0]->type == VAL_FLOAT) {
        double v = args[0]->as.floating;
        long long r = (long long)(v + 0.5);
        if (v < 0) r = (long long)(v - 0.5);
        return val_int(r);
    }
    return val_null();
}

static Value *builtin_herobrine(int argc, Value **args) {
    printf("herobrine i love u ur brother nothing no understand\n");
    return val_null();
}

static Value *builtin_isinstance(int argc, Value **args) {
    if (argc < 2) return val_bool(0);
    if (args[0] && args[0]->type == VAL_INSTANCE && args[1] && args[1]->type == VAL_CLASS) {
        int is_inst = class_is_instance_of(args[0]->as.inst->cls, args[1]->as.cls);
        return val_bool(is_inst);
    }
    return val_bool(0);
}

static Value *builtin_Ulyana(int argc, Value **args) {
    printf("\n");
    printf("%s  ВНИМАНИЕ: Функция Ulyana() удаляет весь проект RUPT!%s\n", C_RED, C_RESET);
    printf("%s  Это действие необратимо. Все файлы проекта будут удалены.%s\n", C_YELLOW, C_RESET);
    printf("\n");
    printf("  Удаление src/...\n");
    system("rmdir /s /q src 2>nul");
    printf("  Удаление include/...\n");
    system("rmdir /s /q include 2>nul");
    printf("  Удаление cmd/...\n");
    system("rmdir /s /q cmd 2>nul");
    printf("  Удаление compiler/...\n");
    system("rmdir /s /q compiler 2>nul");
    printf("  Удаление bot-cli/...\n");
    system("rmdir /s /q bot-cli 2>nul");
    printf("  Удаление runtime-agent/...\n");
    system("rmdir /s /q runtime-agent 2>nul");
    printf("  Удаление api/...\n");
    system("rmdir /s /q api 2>nul");
    printf("  Удаление tests/...\n");
    system("rmdir /s /q tests 2>nul");
    printf("  Удаление docs/...\n");
    system("rmdir /s /q docs 2>nul");
    printf("  Удаление examples/...\n");
    system("rmdir /s /q examples 2>nul");
    printf("  Удаление benchmarks/...\n");
    system("rmdir /s /q benchmarks 2>nul");
    printf("  Удаление build/...\n");
    system("rmdir /s /q build 2>nul");
    printf("  Удаление installer/...\n");
    system("rmdir /s /q installer 2>nul");
    printf("\n");
    printf("%s  Проект RUPT полностью удален.%s\n", C_GREEN, C_RESET);
    return val_null();
}

Value *eval_expr(ASTNode *node, Env *env) {
    if (!node) return val_null();
    switch (node->type) {
        case N_LITERAL:
            if (node->op && strcmp(node->op, "str") == 0) return val_str(node->sval ? node->sval : "");
            if (node->bval) return val_float(node->fval);
            if (node->sval && (strchr(node->sval, '.') || strchr(node->sval, 'e') || strchr(node->sval, 'E'))) return val_float(node->fval);
            return val_int(node->ival);
        case N_BOOL: return val_bool(node->bval);
        case N_NONE: return val_null();
        case N_IDENT: {
            Value *v = env_get(env, node->sval);
            if (!v) { if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("NameError"); } return NULL; }
            return val_retain(v);
        }
        case N_UNARY: {
            Value *o = eval_expr(node->operand, env);
            if (!o) return NULL;
            if (node->opcode == OP_NEG) {
                if (o->type == VAL_INT) { long long r=-o->as.integer; val_release(o); return val_int(r); }
                if (o->type == VAL_FLOAT) { double r=-o->as.floating; val_release(o); return val_float(r); }
            }
            if (node->opcode == OP_NOT) { int t = val_truthy(o); val_release(o); return val_bool(!t); }
            return o;
        }
        case N_BINARY: {
            OpCode op = node->opcode;
            if (op == OP_AND) { Value *l = eval_expr(node->left, env); if (!l) return NULL; if (!val_truthy(l)) return l; val_release(l); return eval_expr(node->right, env); }
            if (op == OP_OR) { Value *l = eval_expr(node->left, env); if (!l) return NULL; if (val_truthy(l)) return l; val_release(l); return eval_expr(node->right, env); }
            Value *l = eval_expr(node->left, env); if (!l) return NULL;
            Value *r = eval_expr(node->right, env);
            if (!r) { val_release(l); return NULL; }
            if (op == OP_ADD) {
                if (l->type == VAL_STR || r->type == VAL_STR) {
                    char buf[4096];
                    char *ls = strdup(val_to_str(l));
                    char *rs = strdup(val_to_str(r));
                    snprintf(buf, 4096, "%s%s", ls, rs);
                    free(ls); free(rs);
                    val_release(l); val_release(r);
                    return val_str(buf);
                }
                if (l->type == VAL_LIST && r->type == VAL_LIST) {
                    Value *res = val_list();
                    for (int i=0; i<l->as.list.count; i++) list_append(res, l->as.list.items[i]);
                    for (int i=0; i<r->as.list.count; i++) list_append(res, r->as.list.items[i]);
                    val_release(l); val_release(r);
                    return res;
                }
                if (l->type == VAL_INT && r->type == VAL_INT) {
                    long long x = l->as.integer + r->as.integer;
                    val_release(l); val_release(r);
                    return val_int(x);
                }
                double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                val_release(l); val_release(r);
                return val_float(dl+dr);
            }
            if (op == OP_SUB) {
                if (l->type == VAL_INT && r->type == VAL_INT) {
                    long long x = l->as.integer - r->as.integer;
                    val_release(l); val_release(r);
                    return val_int(x);
                }
                double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                val_release(l); val_release(r);
                return val_float(dl-dr);
            }
            if (op == OP_MUL) {
                if (l->type == VAL_STR && r->type == VAL_INT) {
                    int n = r->as.integer;
                    char buf[4096]; buf[0]=0; int pos=0;
                    for (int i=0; i<n && pos<4090; i++) { int ls=strlen(l->as.string); if (pos+ls<4090) {memcpy(buf+pos, l->as.string, ls); pos+=ls;} }
                    buf[pos]=0;
                    val_release(l); val_release(r);
                    return val_str(buf);
                }
                if (l->type == VAL_INT && r->type == VAL_INT) {
                    long long x = l->as.integer * r->as.integer;
                    val_release(l); val_release(r);
                    return val_int(x);
                }
                double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                val_release(l); val_release(r);
                return val_float(dl*dr);
            }
            if (op == OP_DIV) {
                double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                val_release(l); val_release(r);
                return val_float(dl/dr);
            }
            if (op == OP_MOD) {
                if (l->type == VAL_INT && r->type == VAL_INT) {
                    long long x = l->as.integer % r->as.integer;
                    val_release(l); val_release(r);
                    return val_int(x);
                }
                double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                val_release(l); val_release(r);
                return val_float(fmod(dl,dr));
            }
            if (op == OP_POW) {
                double dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                double dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                val_release(l); val_release(r);
                return val_float(pow(dl,dr));
            }
            if (op == OP_EQ) { int e=val_equals(l,r); val_release(l); val_release(r); return val_bool(e); }
            if (op == OP_NE) { int e=val_equals(l,r); val_release(l); val_release(r); return val_bool(!e); }
            if (op == OP_LT || op == OP_GT || op == OP_LE || op == OP_GE) {
                double dl, dr;
                if (l->type == VAL_STR && r->type == VAL_STR) {
                    int c = strcmp(l->as.string, r->as.string);
                    int res=0;
                    if (op == OP_LT) res = c<0;
                    else if (op == OP_GT) res = c>0;
                    else if (op == OP_LE) res = c<=0;
                    else res = c>=0;
                    val_release(l); val_release(r);
                    return val_bool(res);
                }
                dl = l->type == VAL_INT ? l->as.integer : l->as.floating;
                dr = r->type == VAL_INT ? r->as.integer : r->as.floating;
                int res=0;
                if (op == OP_LT) res = dl<dr;
                else if (op == OP_GT) res = dl>dr;
                else if (op == OP_LE) res = dl<=dr;
                else res = dl>=dr;
                val_release(l); val_release(r);
                return val_bool(res);
            }
            if (op == OP_IS) { int e = (l==r); val_release(l); val_release(r); return val_bool(e); }
            if (op == OP_ISNOT) { int e = (l!=r); val_release(l); val_release(r); return val_bool(!e); }
            val_release(l); val_release(r);
            return val_null();
        }
        case N_CALL: {
            Value *callee = NULL;
            if (node->target) callee = eval_expr(node->target, env);
            else if (node->left) callee = eval_expr(node->left, env);
            int argc = node->arg_count;
            Value **args = argc? malloc(argc*sizeof(Value*)):NULL;
            for (int i=0; i<argc; i++) {
                args[i] = eval_expr(node->args[i], env);
                if (!args[i]) args[i]=val_null();
            }
            Value *result = NULL;
            if (callee && callee->type == VAL_FUNC) {
                result = call_function(callee->as.func, args, argc, env);
            } else if (callee && callee->type == VAL_CLASS) {
                result = instantiate(callee->as.cls, args, argc);
            } else if (callee && callee->type == VAL_INSTANCE) {
                result = val_null();
            } else if (callee && callee->type == VAL_NULL) {
                result = val_null();
            }
            char *fname = NULL;
            if (node->target && node->target->type == N_IDENT) fname = node->target->sval;
            if (!result && fname) {
                BuiltinFn bf = builtin_lookup(fname);
                if (bf) {
                    result = bf(argc, args);
                } else {
                    if (strcmp(fname,"print")==0) {
                    for (int i=0; i<argc; i++) {
                        if (i) printf(" ");
                        printf("%s", val_to_str(args[i]));
                    }
                    printf("\n");
                    result = val_null();
                } else if (strcmp(fname,"len")==0) {
                    long long l=0;
                    if (argc>0 && args[0]) {
                        if (args[0]->type==VAL_LIST) l=args[0]->as.list.count;
                        else if (args[0]->type==VAL_STR) l=strlen(args[0]->as.string);
                        else if (args[0]->type==VAL_MAP) l=args[0]->as.map.count;
                    }
                    result = val_int(l);
                } else if (strcmp(fname,"range")==0) {
                    long long start=0,end=0,step=1;
                    if (argc==1) { end = (args[0]->type==VAL_INT)?args[0]->as.integer:(long long)args[0]->as.floating; }
                    else if (argc>=2) {
                        start = args[0]->type==VAL_INT?args[0]->as.integer:(long long)args[0]->as.floating;
                        end = args[1]->type==VAL_INT?args[1]->as.integer:(long long)args[1]->as.floating;
                        if (argc>=3) step = args[2]->type==VAL_INT?args[2]->as.integer:(long long)args[2]->as.floating;
                    }
                    Value *r = calloc(1,sizeof(Value));
                    r->type = VAL_RANGE; r->refcount=1;
                    r->as.range.cur = start; r->as.range.end = end; r->as.range.step = step; r->as.range.done=0;
                    result = r;
                } else if (strcmp(fname,"int")==0) {
                    long long x=0;
                    if (argc>0 && args[0]) {
                        if (args[0]->type==VAL_INT) x=args[0]->as.integer;
                        else if (args[0]->type==VAL_FLOAT) x=(long long)args[0]->as.floating;
                        else if (args[0]->type==VAL_STR) x=atoll(args[0]->as.string);
                        else if (args[0]->type==VAL_BOOL) x=args[0]->as.boolean;
                    }
                    result = val_int(x);
                } else if (strcmp(fname,"float")==0) {
                    double x=0;
                    if (argc>0 && args[0]) {
                        if (args[0]->type==VAL_INT) x=args[0]->as.integer;
                        else if (args[0]->type==VAL_FLOAT) x=args[0]->as.floating;
                        else if (args[0]->type==VAL_STR) x=atof(args[0]->as.string);
                    }
                    result = val_float(x);
                } else if (strcmp(fname,"str")==0) {
                    result = val_str(argc>0?val_to_str(args[0]):"");
                } else if (strcmp(fname,"bool")==0) {
                    result = val_bool(argc>0?val_truthy(args[0]):0);
                } else if (strcmp(fname,"list")==0) {
                    result = val_list();
                    if (argc>0 && args[0] && args[0]->type==VAL_LIST) {
                        for (int i=0;i<args[0]->as.list.count;i++) list_append(result, args[0]->as.list.items[i]);
                    }
                } else if (strcmp(fname,"input")==0) {
                    char buf[1024];
                    if (argc>0) printf("%s", val_to_str(args[0]));
                    if (fgets(buf,1024,stdin)) {
                        size_t l=strlen(buf); if (l>0 && buf[l-1]=='\n') buf[l-1]=0;
                        result = val_str(buf);
                    } else result = val_str("");
                } else if (strcmp(fname,"huesosises")==0) {
                    printf("Авторы Duzzter и RUPT:\n");
                    printf("  nixx\n");
                    printf("  about\n");
                    result = val_null();
                } else if (strcmp(fname,"Ulyana")==0) {
                    printf("\n");
                    printf("%s  ВНИМАНИЕ: Функция Ulyana() удаляет весь проект RUPT!%s\n", C_RED, C_RESET);
                    printf("%s  Это действие необратимо. Все файлы проекта будут удалены.%s\n", C_YELLOW, C_RESET);
                    printf("\n");
                    printf("  Удаление src/...\n");
                    system("rmdir /s /q src 2>nul");
                    printf("  Удаление include/...\n");
                    system("rmdir /s /q include 2>nul");
                    printf("  Удаление cmd/...\n");
                    system("rmdir /s /q cmd 2>nul");
                    printf("  Удаление compiler/...\n");
                    system("rmdir /s /q compiler 2>nul");
                    printf("  Удаление bot-cli/...\n");
                    system("rmdir /s /q bot-cli 2>nul");
                    printf("  Удаление runtime-agent/...\n");
                    system("rmdir /s /q runtime-agent 2>nul");
                    printf("  Удаление api/...\n");
                    system("rmdir /s /q api 2>nul");
                    printf("  Удаление tests/...\n");
                    system("rmdir /s /q tests 2>nul");
                    printf("  Удаление docs/...\n");
                    system("rmdir /s /q docs 2>nul");
                    printf("  Удаление examples/...\n");
                    system("rmdir /s /q examples 2>nul");
                    printf("  Удаление benchmarks/...\n");
                    system("rmdir /s /q benchmarks 2>nul");
                    printf("  Удаление build/...\n");
                    system("rmdir /s /q build 2>nul");
                    printf("  Удаление installer/...\n");
                    system("rmdir /s /q installer 2>nul");
                    printf("\n");
                    printf("%s  Проект RUPT полностью удален.%s\n", C_GREEN, C_RESET);
                    result = val_null();
                } else if (strcmp(fname,"type")==0) {
                    if (argc < 1) {
                        fprintf(stderr, "TypeError: type() requires 1 argument\n");
                        if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("TypeError"); }
                        result = NULL;
                    } else {
                        const char *tn = "null";
                        switch (args[0]->type) {
                            case VAL_NULL: tn = "null"; break;
                            case VAL_BOOL: tn = "bool"; break;
                            case VAL_INT: tn = "int"; break;
                            case VAL_FLOAT: tn = "float"; break;
                            case VAL_STR: tn = "str"; break;
                            case VAL_LIST: tn = "list"; break;
                            case VAL_MAP: tn = "map"; break;
                            case VAL_FUNC: tn = "func"; break;
                            case VAL_CLASS: tn = "class"; break;
                            case VAL_INSTANCE: tn = "instance"; break;
                            case VAL_MODULE: tn = "module"; break;
                            case VAL_RANGE: tn = "range"; break;
                            case VAL_TUPLE: tn = "tuple"; break;
                            case VAL_SET: tn = "set"; break;
                            case VAL_NONE: tn = "none"; break;
                        }
                        result = val_str(tn);
                    }
                } else if (strcmp(fname,"max")==0) {
                    if (argc < 1) {
                        fprintf(stderr, "TypeError: max() requires at least 1 argument\n");
                        if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("TypeError"); }
                        result = NULL;
                    } else {
                        Value *best = args[0];
                        for (int i = 1; i < argc; i++) {
                            if ((args[i]->type == VAL_INT || args[i]->type == VAL_FLOAT) &&
                                (best->type == VAL_INT || best->type == VAL_FLOAT)) {
                                double a = args[i]->type == VAL_INT ? (double)args[i]->as.integer : args[i]->as.floating;
                                double b = best->type == VAL_INT ? (double)best->as.integer : best->as.floating;
                                if (a > b) best = args[i];
                            }
                        }
                        result = val_retain(best);
                    }
                } else if (strcmp(fname,"min")==0) {
                    if (argc < 1) {
                        fprintf(stderr, "TypeError: min() requires at least 1 argument\n");
                        if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("TypeError"); }
                        result = NULL;
                    } else {
                        Value *best = args[0];
                        for (int i = 1; i < argc; i++) {
                            if ((args[i]->type == VAL_INT || args[i]->type == VAL_FLOAT) &&
                                (best->type == VAL_INT || best->type == VAL_FLOAT)) {
                                double a = args[i]->type == VAL_INT ? (double)args[i]->as.integer : args[i]->as.floating;
                                double b = best->type == VAL_INT ? (double)best->as.integer : best->as.floating;
                                if (a < b) best = args[i];
                            }
                        }
                        result = val_retain(best);
                    }
                } else if (strcmp(fname,"abs")==0) {
                    if (argc < 1) {
                        fprintf(stderr, "TypeError: abs() requires 1 argument\n");
                        if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("TypeError"); }
                        result = NULL;
                    } else {
                        if (args[0]->type == VAL_INT) {
                            long long v = args[0]->as.integer;
                            result = val_int(v < 0 ? -v : v);
                        } else if (args[0]->type == VAL_FLOAT) {
                            double v = args[0]->as.floating;
                            result = val_float(v < 0 ? -v : v);
                        } else {
                            fprintf(stderr, "TypeError: abs() requires number\n");
                            if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("TypeError"); }
                            result = NULL;
                        }
                    }
                } else if (strcmp(fname,"round")==0) {
                    if (argc < 1) {
                        fprintf(stderr, "TypeError: round() requires 1 argument\n");
                        if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("TypeError"); }
                        result = NULL;
                    } else {
                        if (args[0]->type == VAL_INT) {
                            result = val_retain(args[0]);
                        } else if (args[0]->type == VAL_FLOAT) {
                            double v = args[0]->as.floating;
                            long long r = (long long)(v + 0.5);
                            if (v < 0) r = (long long)(v - 0.5);
                            result = val_int(r);
                        } else {
                            fprintf(stderr, "TypeError: round() requires number\n");
                            if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("TypeError"); }
                            result = NULL;
                        }
                    }
                } else if (strcmp(fname,"herobrine")==0) {
                    printf("herobrine i love u ur brother nothing no understand\n");
                    result = val_null();
                } else if (strcmp(fname,"isinstance")==0) {
                    if (argc < 2) {
                        fprintf(stderr, "TypeError: isinstance() requires 2 arguments\n");
                        if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("TypeError"); }
                        result = NULL;
                    } else if (args[0] && args[0]->type == VAL_INSTANCE && args[1] && args[1]->type == VAL_CLASS) {
                        int is_inst = class_is_instance_of(args[0]->as.inst->cls, args[1]->as.cls);
                        result = val_bool(is_inst);
                    } else {
                        result = val_bool(0);
                    }
                } else {
                    Value *fv = env_get(env, fname);
                    if (fv && fv->type==VAL_FUNC) {
                        result = call_function(fv->as.func, args, argc, env);
                    } else {
                        fprintf(stderr, "NameError: %s is not defined\n", fname);
                        if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("NameError"); }
                        result = NULL;
                    }
                }
                }
            }
            if (!result) result = val_null();
            for (int i=0; i<argc; i++) if (args[i]) val_release(args[i]);
            free(args);
            if (callee) val_release(callee);
            return result;
        }
        case N_INDEX: {
            Value *t = eval_expr(node->target, env);
            Value *idx = eval_expr(node->value, env);
            Value *res = val_null();
            if (t && t->type==VAL_LIST) {
                long long i = (idx->type==VAL_INT)?idx->as.integer:(long long)idx->as.floating;
                if (i < 0) i += t->as.list.count;
                if (i >= 0 && i < t->as.list.count) res = val_retain(t->as.list.items[i]);
                else {
                    fprintf(stderr,"IndexError\n");
                    if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("IndexError"); }
                }
            } else if (t && t->type==VAL_STR) {
                long long i = (idx->type==VAL_INT)?idx->as.integer:(long long)idx->as.floating;
                if (i < 0) i += strlen(t->as.string);
                if (i >= 0 && i < (long long)strlen(t->as.string)) {
                    char buf[2] = { t->as.string[i], 0 };
                    res = val_str(buf);
                } else {
                    fprintf(stderr,"IndexError\n");
                    if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("IndexError"); }
                }
            } else if (t && t->type==VAL_MAP) {
                if (idx->type==VAL_STR) {
                    Value *v = map_get(t, idx->as.string);
                    if (v) res = val_retain(v); else {
                        if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("KeyError"); }
                    }
                }
            }
            val_release(t); val_release(idx);
            return res;
        }
        case N_SLICE: {
            Value *t = eval_expr(node->target, env);
            Value *s = node->start ? eval_expr(node->start, env) : NULL;
            Value *st = node->stop ? eval_expr(node->stop, env) : NULL;
            Value *step = node->step ? eval_expr(node->step, env) : NULL;
            Value *res = val_null();
            long long start=0, stop=0, stepv=1;
            int hasStart = node->start != NULL;
            int hasStop = node->stop != NULL;
            int hasStep = node->step != NULL;
            if (hasStep && step) stepv = step->type==VAL_INT ? step->as.integer : (long long)step->as.floating;
            if (stepv==0) stepv=1;
            if (t && t->type==VAL_LIST) {
                long long n = t->as.list.count;
                if (!hasStart) start = (stepv>0)?0:n;
                else start = s->type==VAL_INT ? s->as.integer : (long long)s->as.floating;
                if (start < 0) start += n;
                if (start < 0) start = (stepv>0)?0:n;
                if (start > n) start = n;
                if (!hasStop) stop = (stepv>0)?n:0;
                else if (st) { stop = st->type==VAL_INT ? st->as.integer : (long long)st->as.floating; if (stop<0) stop+=n; if (stop<0) stop=0; if (stop>n) stop=n; }
                else stop = (stepv>0)?n:0;
                res = val_list();
                if (stepv > 0) {
                    for (long long i=start; i<stop; i+=stepv) list_append(res, t->as.list.items[i]);
                } else {
                    for (long long i=start; i>stop; i+=stepv) list_append(res, t->as.list.items[i]);
                }
            } else if (t && t->type==VAL_STR) {
                long long n = strlen(t->as.string);
                if (!hasStart) start = (stepv>0)?0:n;
                else start = s->type==VAL_INT ? s->as.integer : (long long)s->as.floating;
                if (start < 0) start += n;
                if (start < 0) start = (stepv>0)?0:n;
                if (start > n) start = n;
                if (!hasStop) stop = (stepv>0)?n:0;
                else if (st) { stop = st->type==VAL_INT ? st->as.integer : (long long)st->as.floating; if (stop<0) stop+=n; if (stop<0) stop=0; if (stop>n) stop=n; }
                else stop = (stepv>0)?n:0;
                char buf[4096]; buf[0]=0; int pos=0;
                if (stepv > 0) {
                    for (long long i=start; i<stop; i+=stepv) { if (pos<4094) buf[pos++]=t->as.string[i]; }
                } else {
                    for (long long i=start; i>stop; i+=stepv) { if (pos<4094) buf[pos++]=t->as.string[i]; }
                }
                buf[pos]=0;
                res = val_str(buf);
            }
            if (t) val_release(t);
            if (s) val_release(s);
            if (st) val_release(st);
            if (step) val_release(step);
            return res;
        }
        case N_ATTR: {
            Value *t = eval_expr(node->target, env);
            Value *res = val_null();
            if (t && t->type==VAL_INSTANCE) {
                Instance *inst = t->as.inst;
                for (int i=0;i<inst->field_count;i++) {
                    if (strcmp(inst->fields[i], node->sval)==0) { res = val_retain(inst->field_vals[i]); break; }
                }
                if (!res) {
                    Function *m = find_method(inst->cls, node->sval);
                    if (m) {
                        Function *b = calloc(1,sizeof(Function));
                        b->name = strdup(m->name);
                        b->param_count = m->param_count - 1;
                        if (b->param_count > 0) {
                            b->params = malloc(b->param_count*sizeof(char*));
                            for (int i=0;i<b->param_count;i++) b->params[i] = strdup(m->params[i+1]);
                        }
                        b->body = m->body;
                        Env *ce = env_new(m->closure ? m->closure : env);
                        env_set(ce, m->params[0], t);
                        b->closure = ce;
                        Value *fv = val_new(VAL_FUNC); fv->as.func = b;
                        res = fv;
                    }
                }
            } else if (t && t->type==VAL_CLASS) {
                /* static field access: ClassName.staticField */
                Value *sf = find_static_field(t->as.cls, node->sval);
                if (sf) { res = val_retain(sf); }
                else {
                    Function *sm = find_static_method(t->as.cls, node->sval);
                    if (sm) {
                        Function *b = calloc(1,sizeof(Function));
                        b->name = strdup(sm->name);
                        b->param_count = sm->param_count;
                        if (b->param_count > 0) {
                            b->params = malloc(b->param_count*sizeof(char*));
                            for (int i=0;i<b->param_count;i++) b->params[i] = strdup(sm->params[i]);
                        }
                        b->body = sm->body;
                        b->closure = sm->closure;
                        Value *fv = val_new(VAL_FUNC); fv->as.func = b;
                        res = fv;
                    }
                }
            } else if (t && t->type==VAL_MAP) {
                Value *v = map_get(t, node->sval);
                if (v) res = val_retain(v);
            }
            if (t) val_release(t);
            if (!res) res = val_null();
            return res;
        }
        case N_LIST: {
            Value *l = val_list();
            for (int i=0;i<node->child_count;i++) {
                Value *v = eval_expr(node->children[i], env);
                list_append(l, v);
                if (v) val_release(v);
            }
            return l;
        }
        case N_TUPLE: {
            Value *l = val_list();
            for (int i=0;i<node->child_count;i++) {
                Value *v = eval_expr(node->children[i], env);
                list_append(l, v);
                if (v) val_release(v);
            }
            return l;
        }
        case N_SET: {
            Value *s = val_list();
            for (int i=0;i<node->child_count;i++) {
                Value *v = eval_expr(node->children[i], env);
                int dup=0;
                for (int j=0;j<s->as.list.count;j++) if (val_equals(s->as.list.items[j], v)) { dup=1; break; }
                if (!dup) list_append(s, v);
                if (v) val_release(v);
            }
            return s;
        }
        case N_MAP: {
            Value *m = val_map();
            for (int i=0;i<node->entry_count;i++) {
                Value *k = eval_expr(node->keys[i], env);
                Value *v = eval_expr(node->values[i], env);
                char *ks = val_to_str(k);
                char *kcopy = strdup(ks);
                map_set(m, kcopy, v);
                free(kcopy);
                if (k) val_release(k);
                if (v) val_release(v);
            }
            return m;
        }
        case N_COMPREHENSION: {
            int isMap = node->op && strcmp(node->op,"map")==0;
            int isSet = node->op && strcmp(node->op,"set")==0;
            Value *iter = eval_expr(node->left ? node->left : node->right, env);
            if (!iter && node->right) iter = eval_expr(node->right, env);
            Value *result = val_list();
            ASTNode *iterNode = isMap ? node->right : node->left;
            if (!iterNode) iterNode = node->left;
            Value *iterv = eval_expr(iterNode, env);
            if (iterv && iterv->type==VAL_LIST) {
                for (int i=0;i<iterv->as.list.count;i++) {
                    Env *le = env_new(env);
                    env_set(le, node->target->sval, iterv->as.list.items[i]);
                    if (node->test) {
                        Value *c = eval_expr(node->test, le);
                        if (!val_truthy(c)) { if(c)val_release(c); continue; }
                        if(c)val_release(c);
                    }
                    if (isMap) {
                        Value *kk = eval_expr(node->value?node->value:node->left, le);
                        Value *vv = eval_expr(node->value, le);
                        char *ks = strdup(val_to_str(kk));
                        map_set(result, ks, vv);
                        free(ks);
                        if (kk) val_release(kk);
                        if (vv) val_release(vv);
                    } else {
                        Value *v = eval_expr(node->value, le);
                        if (isSet) {
                            int dup=0;
                            for (int j=0;j<result->as.list.count;j++) if (val_equals(result->as.list.items[j], v)) { dup=1; break; }
                            if (!dup) list_append(result, v);
                        } else {
                            list_append(result, v);
                        }
                        if (v) val_release(v);
                    }
                }
            } else if (iterv && iterv->type==VAL_RANGE) {
                long long cur = iterv->as.range.cur;
                long long end = iterv->as.range.end;
                long long step = iterv->as.range.step;
                int cond = (step>0) ? (cur < end) : (cur > end);
                while (cond) {
                    Env *le = env_new(env);
                    env_set(le, node->target->sval, val_int(cur));
                    if (node->test) {
                        Value *c = eval_expr(node->test, le);
                        if (!val_truthy(c)) { if(c)val_release(c); cur+=step; cond = (step>0) ? (cur < end) : (cur > end); continue; }
                        if(c)val_release(c);
                    }
                    Value *v = eval_expr(node->value, le);
                    if (isSet) {
                        int dup=0;
                        for (int j=0;j<result->as.list.count;j++) if (val_equals(result->as.list.items[j], v)) { dup=1; break; }
                        if (!dup) list_append(result, v);
                    } else {
                        list_append(result, v);
                    }
                    if (v) val_release(v);
                    cur += step;
                    cond = (step>0) ? (cur < end) : (cur > end);
                }
            }
            if (iterv) val_release(iterv);
            if (iter) val_release(iter);
            if (isMap) {
                Value *m = val_map();
                Value *iterv2 = eval_expr(iterNode, env);
                if (iterv2 && iterv2->type==VAL_LIST) {
                    for (int i=0;i<iterv2->as.list.count;i++) {
                        Env *le = env_new(env);
                        env_set(le, node->target->sval, iterv2->as.list.items[i]);
                        if (node->test) {
                            Value *c = eval_expr(node->test, le);
                            if (!val_truthy(c)) { if(c)val_release(c); continue; }
                            if(c)val_release(c);
                        }
                        ASTNode *keyNode = node->left;
                        ASTNode *valNode = node->value;
                        Value *kk = eval_expr(keyNode, le);
                        Value *vv = eval_expr(valNode, le);
                        char *ks = strdup(val_to_str(kk));
                        map_set(m, ks, vv);
                        free(ks);
                        if (kk) val_release(kk);
                        if (vv) val_release(vv);
                    }
                }
                if (iterv2) val_release(iterv2);
                val_release(result);
                return m;
            }
            return result;
        }
        case N_LAMBDA: {
            Function *fn = calloc(1,sizeof(Function));
            fn->name = strdup("<lambda>");
            fn->param_count = node->param_count;
            if (fn->param_count > 0) {
                fn->params = malloc(fn->param_count*sizeof(char*));
                for (int i=0;i<fn->param_count;i++) fn->params[i] = strdup(node->params[i]);
            }
            fn->body = ast_new(N_BLOCK);
            fn->body->body_cap=1; fn->body->body=calloc(1,sizeof(ASTNode*));
            fn->body->body[0] = node->value;
            fn->closure = env;
            Value *fv = val_new(VAL_FUNC); fv->as.func = fn;
            return fv;
        }
        default:
            return val_null();
    }
}

Value *call_function(Function *fn, Value **args, int argc, Env *callEnv) {
    Env *fenv = env_new(fn->closure ? fn->closure : callEnv);
    for (int i = 0; i < fn->param_count && i < argc; i++) {
        env_set(fenv, fn->params[i], val_retain(args[i]));
    }
    Frame fr; fr.signal = SIG_NONE; fr.retval = NULL; fr.exc = NULL;
    int s = exec_block(fn->body, fenv, &fr);
    if (s == SIG_EXCEPTION) {
        if (FR) { FR->signal = SIG_EXCEPTION; FR->exc = fr.exc ? val_retain(fr.exc) : val_str("Exception"); }
        return val_null();
    }
    return fr.retval ? fr.retval : val_null();
}

Function *find_method(Class *cls, const char *name) {
    if (!cls) return NULL;
    /* search own methods */
    for (int i = 0; i < cls->method_count; i++) {
        if (strcmp(cls->method_names[i], name) == 0) return cls->methods[i];
    }
    /* search parent classes (inheritance) */
    for (int i = 0; i < cls->parent_count; i++) {
        Function *m = find_method(cls->parent_classes[i], name);
        if (m) return m;
    }
    return NULL;
}

static Function *find_static_method(Class *cls, const char *name) {
    if (!cls) return NULL;
    for (int i = 0; i < cls->static_method_count; i++) {
        if (strcmp(cls->static_method_names[i], name) == 0) return cls->static_methods[i];
    }
    for (int i = 0; i < cls->parent_count; i++) {
        Function *m = find_static_method(cls->parent_classes[i], name);
        if (m) return m;
    }
    return NULL;
}

static Value *find_static_field(Class *cls, const char *name) {
    if (!cls) return NULL;
    for (int i = 0; i < cls->static_field_count; i++) {
        if (strcmp(cls->static_field_names[i], name) == 0) return cls->static_field_vals[i];
    }
    for (int i = 0; i < cls->parent_count; i++) {
        Value *v = find_static_field(cls->parent_classes[i], name);
        if (v) return v;
    }
    return NULL;
}

static int class_is_instance_of(Class *cls, Class *target) {
    if (!cls || !target) return 0;
    if (cls == target) return 1;
    for (int i = 0; i < cls->parent_count; i++) {
        if (class_is_instance_of(cls->parent_classes[i], target)) return 1;
    }
    return 0;
}

static Value *instantiate(Class *cls, Value **args, int argc) {
    Instance *inst = calloc(1, sizeof(Instance));
    inst->cls = cls;
    Value *iv = val_new(VAL_INSTANCE);
    iv->as.inst = inst;

    /* copy static fields to instance */
    for (int i = 0; i < cls->static_field_count; i++) {
        /* check if instance already has this field */
        int found = 0;
        for (int j = 0; j < inst->field_count; j++) {
            if (strcmp(inst->fields[j], cls->static_field_names[i]) == 0) {
                found = 1; break;
            }
        }
        if (!found) {
            if (inst->field_count == inst->field_cap) {
                inst->field_cap = inst->field_cap?inst->field_cap*2:4;
                inst->fields = realloc(inst->fields, inst->field_cap*sizeof(char*));
                inst->field_vals = realloc(inst->field_vals, inst->field_cap*sizeof(Value*));
            }
            inst->fields[inst->field_count] = strdup(cls->static_field_names[i]);
            inst->field_vals[inst->field_count] = val_retain(cls->static_field_vals[i]);
            inst->field_count++;
        }
    }
    /* copy from parents */
    for (int p = 0; p < cls->parent_count; p++) {
        Class *pc = cls->parent_classes[p];
        for (int i = 0; i < pc->static_field_count; i++) {
            int found = 0;
            for (int j = 0; j < inst->field_count; j++) {
                if (strcmp(inst->fields[j], pc->static_field_names[i]) == 0) {
                    found = 1; break;
                }
            }
            if (!found) {
                if (inst->field_count == inst->field_cap) {
                    inst->field_cap = inst->field_cap?inst->field_cap*2:4;
                    inst->fields = realloc(inst->fields, inst->field_cap*sizeof(char*));
                    inst->field_vals = realloc(inst->field_vals, inst->field_cap*sizeof(Value*));
                }
                inst->fields[inst->field_count] = strdup(pc->static_field_names[i]);
                inst->field_vals[inst->field_count] = val_retain(pc->static_field_vals[i]);
                inst->field_count++;
            }
        }
    }

    Function *init = find_method(cls, "__init__");
    if (init) {
        Value **init_args = malloc((argc + 1) * sizeof(Value*));
        init_args[0] = val_retain(iv);
        for (int i = 0; i < argc; i++) init_args[i + 1] = val_retain(args[i]);
        call_function(init, init_args, argc + 1, NULL);
        free(init_args);
    }

    return iv;
}

static int exec_stmt(ASTNode *node, Env *env, Frame *fr) {
    if (!node) return SIG_NONE;
    switch (node->type) {
        case N_EXPRSTMT: {
            Value *v = eval_expr(node->test ? node->test : node->value, env);
            if (v) val_release(v);
            if (fr->signal) return fr->signal;
            return SIG_NONE;
        }
        case N_VARDECL: {
            Value *v = node->value ? eval_expr(node->value, env) : val_null();
            env_set(env, node->sval, v);
            if (v) val_release(v);
            if (fr->signal) return fr->signal;
            return SIG_NONE;
        }
        case N_ASSIGN: {
            Value *v = eval_expr(node->value, env);
            if (node->target->type == N_IDENT) {
                env_set(env, node->target->sval, v);
            } else if (node->target->type == N_ATTR) {
                Value *t = eval_expr(node->target->target, env);
                if (t && t->type==VAL_INSTANCE) {
                    Instance *inst = t->as.inst;
                    int found=0;
                    for (int i=0;i<inst->field_count;i++) {
                        if (strcmp(inst->fields[i], node->target->sval)==0) {
                            val_release(inst->field_vals[i]);
                            inst->field_vals[i] = val_retain(v);
                            found=1; break;
                        }
                    }
                    if (!found) {
                        if (inst->field_count == inst->field_cap) {
                            inst->field_cap = inst->field_cap?inst->field_cap*2:4;
                            inst->fields = realloc(inst->fields, inst->field_cap*sizeof(char*));
                            inst->field_vals = realloc(inst->field_vals, inst->field_cap*sizeof(Value*));
                        }
                        inst->fields[inst->field_count] = strdup(node->target->sval);
                        inst->field_vals[inst->field_count] = val_retain(v);
                        inst->field_count++;
                    }
                }
                if (t) val_release(t);
            } else if (node->target->type == N_INDEX) {
                Value *t = eval_expr(node->target->target, env);
                Value *idx = eval_expr(node->target->value, env);
                if (t && t->type==VAL_LIST) {
                    long long i = idx->type==VAL_INT?idx->as.integer:(long long)idx->as.floating;
                    if (i<0) i += t->as.list.count;
                    if (i>=0 && i<t->as.list.count) {
                        val_release(t->as.list.items[i]);
                        t->as.list.items[i] = val_retain(v);
                    }
                } else if (t && t->type==VAL_MAP && idx->type==VAL_STR) {
                    map_set(t, idx->as.string, v);
                }
                if (t) val_release(t);
                if (idx) val_release(idx);
            }
            if (v) val_release(v);
            if (fr->signal) return fr->signal;
            return SIG_NONE;
        }
        case N_AUGASSIGN: {
            Value *curv = NULL;
            if (node->target->type==N_IDENT) curv = env_get(env, node->target->sval);
            Value *rv = eval_expr(node->value, env);
            Value *nv = NULL;
            if (curv && curv->type==VAL_INT && rv->type==VAL_INT) {
                long long a=curv->as.integer, b=rv->as.integer;
                if (strcmp(node->op,"+")==0) nv=val_int(a+b);
                else if (strcmp(node->op,"-")==0) nv=val_int(a-b);
                else if (strcmp(node->op,"*")==0) nv=val_int(a*b);
                else if (strcmp(node->op,"/")==0) nv=val_int(a/b);
                else if (strcmp(node->op,"%")==0) nv=val_int(a%b);
            } else {
                double a = curv?(curv->type==VAL_INT?curv->as.integer:curv->as.floating):0;
                double b = rv->type==VAL_INT?rv->as.integer:rv->as.floating;
                if (strcmp(node->op,"+")==0) nv=val_float(a+b);
                else if (strcmp(node->op,"-")==0) nv=val_float(a-b);
                else if (strcmp(node->op,"*")==0) nv=val_float(a*b);
                else if (strcmp(node->op,"/")==0) nv=val_float(a/b);
            }
            if (node->target->type==N_IDENT) env_set(env, node->target->sval, nv);
            if (rv) val_release(rv);
            if (nv) val_release(nv);
            if (fr->signal) return fr->signal;
            return SIG_NONE;
        }
        case N_IF: {
            Value *c = eval_expr(node->test, env);
            if (val_truthy(c)) {
                if (c) val_release(c);
                if (node->block) { int s = exec_block(node->block, env, fr); if (s) return s; }
                return SIG_NONE;
            }
            if (c) val_release(c);
            for (int i=0;i<node->elif_count;i++) {
                ASTNode *eif = node->elifs[i];
                Value *cc = eval_expr(eif->test, env);
                if (val_truthy(cc)) {
                    if (cc) val_release(cc);
                    if (eif->block) { int s = exec_block(eif->block, env, fr); if (s) return s; }
                    return SIG_NONE;
                }
                if (cc) val_release(cc);
            }
            if (node->elseBody) {
                int s = exec_block(node->elseBody, env, fr);
                if (s) return s;
            }
            return SIG_NONE;
        }
        case N_WHILE: {
            for (;;) {
                Value *c = eval_expr(node->test, env);
                int truth = val_truthy(c);
                if (c) val_release(c);
                if (!truth) break;
                if (node->block) {
                    int s = exec_block(node->block, env, fr);
                    if (s == SIG_BREAK) { fr->signal=SIG_NONE; break; }
                    if (s == SIG_CONTINUE) { fr->signal=SIG_NONE; continue; }
                    if (s == SIG_RETURN || s == SIG_EXCEPTION) return s;
                }
            }
            return SIG_NONE;
        }
        case N_FOR: {
            Value *iter = eval_expr(node->value, env);
            if (iter && iter->type==VAL_LIST) {
                for (int i=0;i<iter->as.list.count;i++) {
                    Env *le = env_new(env);
                    env_set(le, node->target->sval, iter->as.list.items[i]);
                    if (node->block) {
                        int s = exec_block(node->block, le, fr);
                        if (s == SIG_BREAK) { fr->signal=SIG_NONE; break; }
                        if (s == SIG_CONTINUE) { fr->signal=SIG_NONE; continue; }
                        if (s == SIG_RETURN || s == SIG_EXCEPTION) { val_release(iter); return s; }
                    }
                }
            } else if (iter && iter->type==VAL_RANGE) {
                long long cur = iter->as.range.cur;
                long long end = iter->as.range.end;
                long long step = iter->as.range.step;
                int cond = (step>0)?(cur<end):(cur>end);
                while (cond) {
                    Env *le = env_new(env);
                    env_set(le, node->target->sval, val_int(cur));
                    if (node->block) {
                        int s = exec_block(node->block, le, fr);
                        if (s == SIG_BREAK) { fr->signal=SIG_NONE; break; }
                        if (s == SIG_CONTINUE) { fr->signal=SIG_NONE; cur+=step; cond=(step>0)?(cur<end):(cur>end); continue; }
                        if (s == SIG_RETURN || s == SIG_EXCEPTION) { val_release(iter); return s; }
                    }
                    cur += step;
                    cond = (step>0)?(cur<end):(cur>end);
                }
            } else if (iter && iter->type==VAL_STR) {
                int len = strlen(iter->as.string);
                for (int i=0;i<len;i++) {
                    char buf[2]={iter->as.string[i],0};
                    Env *le = env_new(env);
                    env_set(le, node->target->sval, val_str(buf));
                    if (node->block) {
                        int s = exec_block(node->block, le, fr);
                        if (s == SIG_BREAK) { fr->signal=SIG_NONE; break; }
                        if (s == SIG_CONTINUE) { fr->signal=SIG_NONE; continue; }
                        if (s == SIG_RETURN || s == SIG_EXCEPTION) { val_release(iter); return s; }
                    }
                }
            }
            if (iter) val_release(iter);
            return SIG_NONE;
        }
        case N_RETURN: {
            Value *v = node->value ? eval_expr(node->value, env) : val_null();
            fr->signal = SIG_RETURN;
            fr->retval = v;
            return SIG_RETURN;
        }
        case N_FN: {
            Function *fn = calloc(1,sizeof(Function));
            fn->name = strdup(node->sval);
            fn->param_count = node->param_count;
            if (fn->param_count > 0) {
                fn->params = malloc(fn->param_count*sizeof(char*));
                for (int i=0;i<fn->param_count;i++) fn->params[i] = strdup(node->params[i]);
            }
            fn->body = node->block ? node->block : ast_new(N_BLOCK);
            fn->closure = env;
            Value *fv = val_new(VAL_FUNC);
            fv->as.func = fn;
            env_set(env, node->sval, fv);
            val_release(fv);
            return SIG_NONE;
        }
        case N_CLASS: {
            Class *cls = calloc(1,sizeof(Class));
            cls->name = strdup(node->sval);
            /* handle base classes (inheritance) */
            if (node->bases && node->base_count > 0) {
                cls->parent_cap = node->base_count;
                cls->parent_classes = calloc(node->base_count, sizeof(Class*));
                for (int i = 0; i < node->base_count; i++) {
                    /* base name is stored as string in bases array */
                    Value *bv = env_get(env, node->bases[i]);
                    if (bv && bv->type == VAL_CLASS) {
                        cls->parent_classes[cls->parent_count++] = bv->as.cls;
                    }
                }
            }
            if (node->block) {
                ASTNode *blk = node->block;
                for (int i=0;i<blk->body_count;i++) {
                    ASTNode *s = blk->body[i];
                    if (s->type == N_FN) {
                        int is_static = (strncmp(s->sval, "static:", 7) == 0);
                        const char *method_name = is_static ? s->sval + 7 : s->sval;
                        Function *fn = calloc(1,sizeof(Function));
                        fn->name = strdup(method_name);
                        fn->param_count = s->param_count;
                        if (fn->param_count > 0) {
                            fn->params = malloc(fn->param_count*sizeof(char*));
                            for (int j=0;j<fn->param_count;j++) fn->params[j] = strdup(s->params[j]);
                        }
                        fn->body = s->block ? s->block : ast_new(N_BLOCK);
                        fn->closure = env;
                        if (is_static) {
                            if (cls->static_method_count == cls->static_method_cap) {
                                cls->static_method_cap = cls->static_method_cap?cls->static_method_cap*2:4;
                                cls->static_method_names = realloc(cls->static_method_names, cls->static_method_cap*sizeof(char*));
                                cls->static_methods = realloc(cls->static_methods, cls->static_method_cap*sizeof(Function*));
                            }
                            cls->static_method_names[cls->static_method_count] = strdup(method_name);
                            cls->static_methods[cls->static_method_count] = fn;
                            cls->static_method_count++;
                        } else {
                            if (cls->method_count == cls->method_cap) {
                                cls->method_cap = cls->method_cap?cls->method_cap*2:4;
                                cls->method_names = realloc(cls->method_names, cls->method_cap*sizeof(char*));
                                cls->methods = realloc(cls->methods, cls->method_cap*sizeof(Function*));
                            }
                            cls->method_names[cls->method_count] = strdup(method_name);
                            cls->methods[cls->method_count] = fn;
                            cls->method_count++;
                        }
                    }
                }
            }
            Value *cv = val_new(VAL_CLASS);
            cv->as.cls = cls;
            env_set(env, node->sval, cv);
            val_release(cv);
            return SIG_NONE;
        }
        case N_TRY: {
            Frame inner; inner.signal=SIG_NONE; inner.retval=NULL; inner.exc=NULL;
            int s = exec_block(node->block, env, &inner);
            if (s == SIG_EXCEPTION) {
                if (node->child_count > 0) {
                    ASTNode *h = node->children[0];
                    int hs = exec_block(h, env, fr);
                    if (hs) return hs;
                } else {
                    fr->signal = SIG_EXCEPTION; fr->exc = inner.exc;
                    return SIG_EXCEPTION;
                }
            } else if (s == SIG_RETURN) {
                fr->signal = SIG_RETURN; fr->retval = inner.retval; inner.retval=NULL; return SIG_RETURN;
            }
            if (node->elseBody) {
                int fs = exec_block(node->elseBody, env, fr);
                if (fs) return fs;
            }
            return SIG_NONE;
        }
        case N_RAISE: {
            Value *v = node->value ? eval_expr(node->value, env) : val_str("Exception");
            fr->signal = SIG_EXCEPTION;
            fr->exc = v;
            return SIG_EXCEPTION;
        }
        case N_ASSERT: {
            Value *c = eval_expr(node->test, env);
            if (!val_truthy(c)) {
                if (c) val_release(c);
                Value *msg = node->value ? eval_expr(node->value, env) : val_str("AssertionError");
                fr->signal = SIG_EXCEPTION; fr->exc = msg;
                return SIG_EXCEPTION;
            }
            if (c) val_release(c);
            return SIG_NONE;
        }
        case N_IMPORT: {
            char filepath[512];
            snprintf(filepath,512,"%s.rupt", node->module);
            FILE *f = fopen(filepath,"r");
            if (!f) {
                snprintf(filepath,512,"std/%s.rupt", node->module);
                f = fopen(filepath,"r");
            }
            if (!f) {
                fprintf(stderr,"ImportError: cannot find module %s\n", node->module);
                if (FR) { FR->signal=SIG_EXCEPTION; FR->exc=val_str("ImportError"); }
                return SIG_EXCEPTION;
            }
            fseek(f,0,SEEK_END); long sz=ftell(f); fseek(f,0,SEEK_SET);
            char *buf = malloc(sz+1); fread(buf,1,sz,f); buf[sz]=0; fclose(f);
            ASTNode *modast = parse_source(buf);
            free(buf);
            Env *modenv = env_new(NULL);
            Frame mfr; mfr.signal=SIG_NONE; mfr.retval=NULL; mfr.exc=NULL;
            exec_block(modast, modenv, &mfr);
            Value *modval = val_map();
            for (int i=0;i<modenv->count;i++) {
                map_set(modval, modenv->keys[i], modenv->vals[i]);
            }
            map_set(modval, "__name__", val_str(node->module));
            env_set(env, node->names[0], modval);
            val_release(modval);
            return SIG_NONE;
        }
        case N_FROMIMPORT: {
            char filepath[512];
            snprintf(filepath,512,"%s.rupt", node->module);
            FILE *f = fopen(filepath,"r");
            if (!f) { snprintf(filepath,512,"std/%s.rupt", node->module); f=fopen(filepath,"r"); }
            if (!f) {
                for (int i=0;i<node->name_count;i++) {
                    char *nm = node->names[i];
                    Value *v = env_get(env, nm);
                    if (v) env_set(env, node->aliases[i]?node->aliases[i]:nm, v);
                }
                return SIG_NONE;
            }
            fseek(f,0,SEEK_END); long sz=ftell(f); fseek(f,0,SEEK_SET);
            char *buf = malloc(sz+1); fread(buf,1,sz,f); buf[sz]=0; fclose(f);
            ASTNode *modast = parse_source(buf);
            free(buf);
            Env *modenv = env_new(NULL);
            Frame mfr; mfr.signal=SIG_NONE; mfr.retval=NULL; mfr.exc=NULL;
            exec_block(modast, modenv, &mfr);
            for (int i=0;i<node->name_count;i++) {
                char *nm = node->names[i];
                if (strcmp(nm,"*")==0) {
                } else {
                    Value *v = env_get(modenv, nm);
                    if (v) env_set(env, node->aliases[i]?node->aliases[i]:nm, v);
                }
            }
            return SIG_NONE;
        }
        case N_BREAK: fr->signal=SIG_BREAK; return SIG_BREAK;
        case N_CONTINUE: fr->signal=SIG_CONTINUE; return SIG_CONTINUE;
        case N_PASS: return SIG_NONE;
        case N_BLOCK: return exec_block(node, env, fr);
        default:
            for (int i=0;i<node->body_count;i++) {
                int s = exec_stmt(node->body[i], env, fr);
                if (s) return s;
            }
            return SIG_NONE;
    }
}

int exec_block(ASTNode *block, Env *env, Frame *fr) {
    if (!block) return SIG_NONE;
    if (block->type == N_BLOCK || block->type == N_PROGRAM) {
        for (int i=0;i<block->body_count;i++) {
            int s = exec_stmt(block->body[i], env, fr);
            if (s) return s;
        }
        return SIG_NONE;
    }
    return exec_stmt(block, env, fr);
}
