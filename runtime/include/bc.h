#ifndef RUPT_BC_H
#define RUPT_BC_H

#include "rupt.h"

/* ===== Builtin function declarations (implemented in eval.c) ===== */
Value *builtin_print(int argc, Value **args);
Value *builtin_len(int argc, Value **args);
Value *builtin_range(int argc, Value **args);
Value *builtin_type(int argc, Value **args);
Value *builtin_max(int argc, Value **args);
Value *builtin_min(int argc, Value **args);
Value *builtin_abs(int argc, Value **args);
Value *builtin_round(int argc, Value **args);
Value *builtin_herobrine(int argc, Value **args);
Value *builtin_isinstance(int argc, Value **args);
typedef Value *(*BuiltinFn)(int argc, Value **args);
BuiltinFn builtin_lookup(const char *name);

/* ===== Bytecode Opcodes ===== */
typedef enum {
    BC_HALT,
    BC_LOAD_CONST,      /* push constant value */
    BC_LOAD_NULL,       /* push null */
    BC_LOAD_BOOL,       /* push bool (0/1 in operand) */
    BC_LOAD_VAR,        /* load variable by name */
    BC_LOAD_VAR_NAME,   /* push variable name as string (for builtin calls) */
    BC_STORE_VAR,       /* store to variable by name */
    BC_LOAD_ATTR,       /* load object attribute */
    BC_STORE_ATTR,      /* store object attribute */
    BC_LOAD_INDEX,      /* load list/map[index] */
    BC_STORE_INDEX,     /* store list/map[index] = value */
    BC_CALL,            /* call function (operand = arg count) */
    BC_RETURN,          /* return from function */
    BC_BUILD_LIST,      /* build list (operand = item count) */
    BC_BUILD_MAP,       /* build map (operand = entry count) */
    BC_BUILD_RANGE,     /* build range (start, stop, step on stack) */
    BC_JUMP,            /* unconditional jump */
    BC_JUMP_IF_FALSE,   /* jump if top is falsy (pop) */
    BC_JUMP_IF_TRUE,    /* jump if top is truthy (pop) */
    BC_POP,             /* pop top of stack */
    BC_DUP,             /* duplicate top of stack */
    BC_ITER_NEXT,       /* iterator next: pops range, pushes (value, has_next) or (0) */
    /* Binary operators */
    BC_ADD, BC_SUB, BC_MUL, BC_DIV, BC_MOD, BC_POW,
    BC_EQ, BC_NE, BC_LT, BC_GT, BC_LE, BC_GE,
    BC_AND, BC_OR, BC_NOT,
    BC_IS, BC_ISNOT,
    /* Unary */
    BC_NEG,
} BCOpcode;

typedef struct {
    BCOpcode op;
    int arg;       /* operand for LOAD_CONST index, JUMP offset, etc */
    int arg2;      /* second operand */
    long long ival;
    double fval;
    char *sval;
} BCInst;

typedef struct {
    BCInst *code;
    int count;
    int cap;
    Value **consts;   /* constant pool */
    int const_count;
    int const_cap;
    char **varnames;  /* local variable names */
    int var_count;
    int var_cap;
    struct BCFunc **nested; /* nested functions */
    int nested_count;
    int nested_cap;
    char *name;
} BCFunc;

typedef struct {
    Value **stack;
    int sp;
    int cap;
    Env *env;           /* current environment */
    BCFunc *func;       /* current function */
    int pc;             /* program counter */
    Frame *frame;       /* control flow frame */
    Value *retval;
    int signal;
} VM;

VM *vm_new(void);
void vm_free(VM *vm);
Value *vm_run(VM *vm, BCFunc *main_func);

/* Compiler: AST -> BCFunc */
BCFunc *bc_compile(ASTNode *program);
void bc_func_free(BCFunc *f);

#endif
