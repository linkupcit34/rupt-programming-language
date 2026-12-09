#ifndef RUPT_H
#define RUPT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ===== Value Types ===== */
typedef enum {
    VAL_NULL, VAL_BOOL, VAL_INT, VAL_FLOAT, VAL_STR, VAL_LIST, VAL_SET, VAL_NONE,
    VAL_MAP, VAL_FUNC, VAL_CLASS, VAL_INSTANCE, VAL_MODULE, VAL_RANGE, VAL_TUPLE
} ValType;

/* ===== Token Types ===== */
typedef enum {
    T_EOF, T_NEWLINE, T_INDENT, T_DEDENT,
    T_NUMBER, T_STRING, T_IDENT, T_KEYWORD,
    T_OP, T_PUNCT, T_UNKNOWN
} TType;

/* Token */
typedef struct Token {
    TType type;
    char *text;
    double num;
    int line, col;
} Token;

/* Lexer */
typedef struct Lexer {
    Token *toks;
    int count, cap;
} Lexer;

Lexer *lex_source(const char *src);

/* ===== AST Node Types ===== */
typedef enum {
    N_PROGRAM, N_BLOCK, N_EXPRSTMT, N_VARDECL, N_ASSIGN, N_AUGASSIGN, N_RETURN,
    N_IF, N_FOR, N_WHILE, N_FN, N_CLASS, N_TRY, N_RAISE, N_IMPORT, N_FROMIMPORT,
    N_MATCH, N_CASE, N_BREAK, N_CONTINUE, N_PASS, N_ASSERT,
    N_BINARY, N_UNARY, N_CALL, N_INDEX, N_SLICE, N_ATTR, N_LIST, N_TUPLE, N_SET, N_MAP,
    N_COMPREHENSION, N_LAMBDA, N_INTERPSTR, N_IDENT, N_LITERAL, N_NONE, N_BOOL,
    N_RANGE
} NodeType;

/* Forward declarations */
struct Value;
struct Function;
struct Class;
struct Instance;
struct Env;
struct ASTNode;

typedef struct Value Value;
typedef struct Function Function;
typedef struct Class Class;
typedef struct Instance Instance;
typedef struct Env Env;

/* ===== OpCodes for fast dispatch ===== */
typedef enum {
    OP_NONE,
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD, OP_POW,
    OP_EQ, OP_NE, OP_LT, OP_GT, OP_LE, OP_GE,
    OP_AND, OP_OR, OP_NOT, OP_NEG, OP_IS, OP_ISNOT,
    OP_IN
} OpCode;

/* AST Node */
struct ASTNode {
    NodeType type;
    OpCode opcode;           // fast dispatch for binary/unary ops
    struct ASTNode **children; int child_count; int child_cap;
    char *sval;
    long long ival;
    double fval;
    int bval;
    struct ASTNode **body; int body_count; int body_cap;
    struct ASTNode *test;
    struct ASTNode *elseBody;
    struct ASTNode *block;
    struct ASTNode **elifs; int elif_count; int elif_cap;
    char **params; int param_count; int param_cap;
    char **param_types;
    struct ASTNode **defaults; int default_count;
    int is_async;
    struct ASTNode *return_type;
    struct ASTNode *target;
    struct ASTNode *value;
    char *op;                // kept for compatibility
    struct ASTNode **args; int arg_count; int arg_cap;
    int *arg_kind;
    char **arg_names;
    struct ASTNode *left; struct ASTNode *right;
    struct ASTNode *operand;
    char **bases; int base_count;
    struct ASTNode **handlers;
    char **names; int name_count;
    char **aliases;
    char *module;
    struct ASTNode **keys; struct Value **values; int entry_count; int entry_cap;
    struct ASTNode *start; struct ASTNode *stop; struct ASTNode *step;
};

typedef struct ASTNode ASTNode;

/* Value */
struct Value {
    ValType type;
    int refcount;
    union {
        int boolean;
        long long integer;
        double floating;
        char *string;
        struct { struct Value **items; int count; int cap; } list;
        struct { char **keys; struct Value **vals; int count; int cap; } map;
        Function *func;
        Class *cls;
        Instance *inst;
        struct { long long cur, end, step; int done; } range;
    } as;
};

/* Value functions */
Value *val_null(void);
Value *val_bool(int);
Value *val_int(long long);
Value *val_float(double);
Value *val_str(const char *);
Value *val_list(void);
Value *val_map(void);
Value *val_new(ValType t);
void list_append(Value *l, Value *v);
int map_has(Value *m, const char *key);
Value *map_get(Value *m, const char *key);
void map_set(Value *m, const char *key, Value *v);
void val_release(Value *);
Value *val_retain(Value *);
void val_print(Value *);
int val_truthy(Value *);
int val_equals(Value *, Value *);
char *val_to_str(Value *);

/* ===== Environment (hash map for O(1) lookup) ===== */
#define ENV_INIT_CAP 16

struct Env {
    char **keys;       // NULL if slot empty, otherwise key string
    Value **vals;      // corresponding value
    int count;
    int cap;           // power of 2
    struct Env *parent;
};

Env *env_new(Env *parent);
Value *env_get(Env *e, const char *name);
void env_set(Env *e, const char *name, Value *v);
int env_has(Env *e, const char *name);

/* ===== Integer Interning ===== */
#define INT_INTERN_MIN -256
#define INT_INTERN_MAX 256
Value *val_int_interned(long long x);

/* ===== Function System ===== */
struct Function {
    char *name;
    char **params;
    char **param_types;
    int param_count;
    ASTNode *body;
    Env *closure;
    char *return_type;
};

struct Class {
    char *name;
    char **method_names;
    Function **methods;
    int method_count;
    int method_cap;
    Class **parent_classes;
    int parent_count;
    int parent_cap;
    /* static fields and methods */
    char **static_field_names;
    Value **static_field_vals;
    int static_field_count;
    int static_field_cap;
    char **static_method_names;
    Function **static_methods;
    int static_method_count;
    int static_method_cap;
};

struct Instance {
    Class *cls;
    char **fields;
    Value **field_vals;
    int field_count;
    int field_cap;
};

Function *find_method(Class *cls, const char *name);

/* ===== Frame (VM control flow) ===== */
typedef struct Frame {
    int signal;
    Value *retval;
    Value *exc;
} Frame;

/* Control flow signals */
typedef enum {
    SIG_NONE,
    SIG_RETURN,
    SIG_BREAK,
    SIG_CONTINUE,
    SIG_EXCEPTION
} SignalType;

/* ===== Public Functions ===== */
Value *eval_expr(ASTNode *node, Env *env);
Value *call_function(Function *fn, Value **args, int argc, Env *callEnv);
ASTNode *parse_source(const char *src);
ASTNode *ast_new(NodeType t);
int exec_block(ASTNode *block, Env *env, Frame *fr);

#endif
