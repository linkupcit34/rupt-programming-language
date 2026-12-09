#include "rupt.h"
#include "bc.h"
#include <stdlib.h>
#include <string.h>

/* ===== Bytecode Compiler ===== */

static BCFunc *bc_func_new(const char *name) {
    BCFunc *f = calloc(1, sizeof(BCFunc));
    f->name = strdup(name ? name : "<main>");
    f->cap = 64;
    f->code = calloc(f->cap, sizeof(BCInst));
    f->const_cap = 16;
    f->consts = calloc(f->const_cap, sizeof(Value*));
    f->var_cap = 16;
    f->varnames = calloc(f->var_cap, sizeof(char*));
    return f;
}

static void bc_emit(BCFunc *f, BCOpcode op, int arg, int arg2) {
    if (f->count == f->cap) {
        f->cap *= 2;
        f->code = realloc(f->code, f->cap * sizeof(BCInst));
    }
    BCInst *ins = &f->code[f->count++];
    ins->op = op;
    ins->arg = arg;
    ins->arg2 = arg2;
    ins->ival = 0;
    ins->fval = 0.0;
    ins->sval = NULL;
}

static int bc_add_const(BCFunc *f, Value *v) {
    if (f->const_count == f->const_cap) {
        f->const_cap *= 2;
        f->consts = realloc(f->consts, f->const_cap * sizeof(Value*));
    }
    f->consts[f->const_count] = v;
    val_retain(v);
    return f->const_count++;
}

static int bc_add_var(BCFunc *f, const char *name) {
    for (int i = 0; i < f->var_count; i++) {
        if (strcmp(f->varnames[i], name) == 0) return i;
    }
    if (f->var_count == f->var_cap) {
        f->var_cap *= 2;
        f->varnames = realloc(f->varnames, f->var_cap * sizeof(char*));
    }
    f->varnames[f->var_count] = strdup(name);
    return f->var_count++;
}

static void bc_compile_node(BCFunc *f, ASTNode *node);

static void bc_compile_expr(BCFunc *f, ASTNode *node) {
    if (!node) {
        bc_emit(f, BC_LOAD_NULL, 0, 0);
        return;
    }
    switch (node->type) {
        case N_LITERAL: {
            Value *v;
            if (node->op && strcmp(node->op, "str") == 0) {
                v = val_str(node->sval ? node->sval : "");
            } else if (node->bval) {
                v = val_float(node->fval);
            } else if (node->sval && (strchr(node->sval, '.') || strchr(node->sval, 'e') || strchr(node->sval, 'E'))) {
                v = val_float(node->fval);
            } else {
                v = val_int(node->ival);
            }
            int idx = bc_add_const(f, v);
            bc_emit(f, BC_LOAD_CONST, idx, 0);
            break;
        }
        case N_BOOL:
            bc_emit(f, BC_LOAD_BOOL, node->bval ? 1 : 0, 0);
            break;
        case N_NONE:
            bc_emit(f, BC_LOAD_NULL, 0, 0);
            break;
        case N_IDENT:
            bc_emit(f, BC_LOAD_VAR, bc_add_var(f, node->sval), 0);
            break;
        case N_BINARY:
            bc_compile_expr(f, node->left);
            bc_compile_expr(f, node->right);
            switch (node->opcode) {
                case OP_ADD: bc_emit(f, BC_ADD, 0, 0); break;
                case OP_SUB: bc_emit(f, BC_SUB, 0, 0); break;
                case OP_MUL: bc_emit(f, BC_MUL, 0, 0); break;
                case OP_DIV: bc_emit(f, BC_DIV, 0, 0); break;
                case OP_MOD: bc_emit(f, BC_MOD, 0, 0); break;
                case OP_POW: bc_emit(f, BC_POW, 0, 0); break;
                case OP_EQ: bc_emit(f, BC_EQ, 0, 0); break;
                case OP_NE: bc_emit(f, BC_NE, 0, 0); break;
                case OP_LT: bc_emit(f, BC_LT, 0, 0); break;
                case OP_GT: bc_emit(f, BC_GT, 0, 0); break;
                case OP_LE: bc_emit(f, BC_LE, 0, 0); break;
                case OP_GE: bc_emit(f, BC_GE, 0, 0); break;
                case OP_AND: bc_emit(f, BC_AND, 0, 0); break;
                case OP_OR: bc_emit(f, BC_OR, 0, 0); break;
                case OP_IS: bc_emit(f, BC_IS, 0, 0); break;
                case OP_ISNOT: bc_emit(f, BC_ISNOT, 0, 0); break;
                default: bc_emit(f, BC_LOAD_NULL, 0, 0); break;
            }
            break;
        case N_UNARY:
            bc_compile_expr(f, node->operand);
            switch (node->opcode) {
                case OP_NEG: bc_emit(f, BC_NEG, 0, 0); break;
                case OP_NOT: bc_emit(f, BC_NOT, 0, 0); break;
                default: bc_emit(f, BC_LOAD_NULL, 0, 0); break;
            }
            break;
        case N_CALL: {
            if (node->target && node->target->type == N_IDENT) {
                /* Builtin or variable function call - push name as string */
                bc_emit(f, BC_LOAD_CONST, bc_add_const(f, val_str(node->target->sval)), 0);
            } else if (node->target) {
                bc_compile_expr(f, node->target);
            } else if (node->left) {
                bc_compile_expr(f, node->left);
            } else {
                bc_emit(f, BC_LOAD_NULL, 0, 0);
            }
            int argc = node->arg_count;
            for (int i = 0; i < argc; i++) {
                bc_compile_expr(f, node->args[i]);
            }
            bc_emit(f, BC_CALL, argc, 0);
            break;
        }
        case N_LIST: {
            bc_emit(f, BC_BUILD_LIST, node->child_count, 0);
            for (int i = 0; i < node->child_count; i++) {
                bc_compile_expr(f, node->children[i]);
            }
            break;
        }
        case N_MAP: {
            bc_emit(f, BC_BUILD_MAP, node->entry_count, 0);
            for (int i = 0; i < node->entry_count; i++) {
                bc_compile_expr(f, node->keys[i]);
                bc_compile_expr(f, node->values[i]);
            }
            break;
        }
        case N_INDEX: {
            bc_compile_expr(f, node->target);
            bc_compile_expr(f, node->value);
            bc_emit(f, BC_LOAD_INDEX, 0, 0);
            break;
        }
        case N_ATTR: {
            bc_compile_expr(f, node->target);
            bc_emit(f, BC_LOAD_ATTR, bc_add_var(f, node->sval), 0);
            break;
        }
        case N_RANGE: {
            if (node->start) bc_compile_expr(f, node->start);
            else bc_emit(f, BC_LOAD_NULL, 0, 0);
            if (node->stop) bc_compile_expr(f, node->stop);
            else bc_emit(f, BC_LOAD_NULL, 0, 0);
            if (node->step) bc_compile_expr(f, node->step);
            else { bc_emit(f, BC_LOAD_CONST, bc_add_const(f, val_int(1)), 0); }
            bc_emit(f, BC_BUILD_RANGE, 0, 0);
            break;
        }
        case N_LAMBDA: {
            /* Compile lambda as nested function */
            BCFunc *lf = bc_func_new(node->sval ? node->sval : "<lambda>");
            lf->var_count = node->param_count;
            lf->varnames = calloc(node->param_count > 0 ? node->param_count : 1, sizeof(char*));
            for (int i = 0; i < node->param_count; i++) {
                lf->varnames[i] = strdup(node->params[i]);
            }
            /* Compile body */
            if (node->value) {
                bc_compile_expr(lf, node->value);
                bc_emit(lf, BC_RETURN, 0, 0);
            } else {
                bc_emit(lf, BC_LOAD_NULL, 0, 0);
                bc_emit(lf, BC_RETURN, 0, 0);
            }
            /* Add as nested */
            if (f->nested_count == f->nested_cap) {
                f->nested_cap = f->nested_cap ? f->nested_cap * 2 : 4;
                f->nested = realloc(f->nested, f->nested_cap * sizeof(BCFunc*));
            }
            f->nested[f->nested_count++] = lf;
            bc_emit(f, BC_LOAD_CONST, bc_add_const(f, val_null()), 0); /* placeholder */
            break;
        }
        case N_COMPREHENSION: {
            /* Simplified: just push null for now */
            bc_emit(f, BC_LOAD_NULL, 0, 0);
            break;
        }
        default:
            bc_emit(f, BC_LOAD_NULL, 0, 0);
            break;
    }
}

static void bc_compile_stmt(BCFunc *f, ASTNode *node) {
    if (!node) return;
    switch (node->type) {
        case N_EXPRSTMT: {
            bc_compile_expr(f, node->test ? node->test : node->value);
            bc_emit(f, BC_POP, 0, 0);
            break;
        }
        case N_VARDECL: {
            if (node->value) bc_compile_expr(f, node->value);
            else bc_emit(f, BC_LOAD_NULL, 0, 0);
            bc_emit(f, BC_STORE_VAR, bc_add_var(f, node->sval), 0);
            break;
        }
        case N_ASSIGN: {
            bc_compile_expr(f, node->value);
            if (node->target->type == N_IDENT) {
                bc_emit(f, BC_STORE_VAR, bc_add_var(f, node->target->sval), 0);
            } else if (node->target->type == N_ATTR) {
                bc_compile_expr(f, node->target->target);
                bc_emit(f, BC_STORE_ATTR, bc_add_var(f, node->target->sval), 0);
            } else if (node->target->type == N_INDEX) {
                bc_compile_expr(f, node->target->target);
                bc_compile_expr(f, node->target->value);
                bc_emit(f, BC_STORE_INDEX, 0, 0);
            }
            break;
        }
        case N_AUGASSIGN: {
            /* Load current value */
            if (node->target->type == N_IDENT) {
                bc_emit(f, BC_LOAD_VAR, bc_add_var(f, node->target->sval), 0);
            } else if (node->target->type == N_ATTR) {
                bc_compile_expr(f, node->target->target);
                bc_emit(f, BC_LOAD_ATTR, bc_add_var(f, node->target->sval), 0);
            }
            bc_compile_expr(f, node->value);
            switch (node->opcode) {
                case OP_ADD: bc_emit(f, BC_ADD, 0, 0); break;
                case OP_SUB: bc_emit(f, BC_SUB, 0, 0); break;
                case OP_MUL: bc_emit(f, BC_MUL, 0, 0); break;
                case OP_DIV: bc_emit(f, BC_DIV, 0, 0); break;
                default: bc_emit(f, BC_ADD, 0, 0); break;
            }
            if (node->target->type == N_IDENT) {
                bc_emit(f, BC_STORE_VAR, bc_add_var(f, node->target->sval), 0);
            } else if (node->target->type == N_ATTR) {
                bc_compile_expr(f, node->target->target);
                bc_emit(f, BC_STORE_ATTR, bc_add_var(f, node->target->sval), 0);
            }
            break;
        }
        case N_IF: {
            bc_compile_expr(f, node->test);
            int jump_false_idx = f->count;
            bc_emit(f, BC_JUMP_IF_FALSE, 0, 0); /* placeholder */
            if (node->block) bc_compile_stmt(f, node->block);
            int jump_end_idx = f->count;
            bc_emit(f, BC_JUMP, 0, 0); /* placeholder */
            /* Patch jump_false */
            f->code[jump_false_idx].arg = f->count;
            /* Elifs */
            for (int i = 0; i < node->elif_count; i++) {
                ASTNode *eif = node->elifs[i];
                bc_compile_expr(f, eif->test);
                int ej_false = f->count;
                bc_emit(f, BC_JUMP_IF_FALSE, 0, 0);
                if (eif->block) bc_compile_stmt(f, eif->block);
                int ej_end = f->count;
                bc_emit(f, BC_JUMP, 0, 0);
                f->code[ej_false].arg = f->count;
                /* chain: patch previous jump to here */
                /* We'll patch jump_end later */
                /* For simplicity, store jump_end in a temp */
                /* Actually we need to chain. Let's just patch jump_end_idx */
                f->code[jump_end_idx].arg = f->count;
                jump_end_idx = ej_end;
            }
            if (node->elseBody) bc_compile_stmt(f, node->elseBody);
            f->code[jump_end_idx].arg = f->count;
            break;
        }
        case N_WHILE: {
            int loop_start = f->count;
            bc_compile_expr(f, node->test);
            int jump_false_idx = f->count;
            bc_emit(f, BC_JUMP_IF_FALSE, 0, 0);
            if (node->block) bc_compile_stmt(f, node->block);
            bc_emit(f, BC_JUMP, loop_start, 0);
            f->code[jump_false_idx].arg = f->count;
            break;
        }
        case N_FOR: {
            /* value is the iterable (range) */
            bc_compile_expr(f, node->value);
            int loop_start = f->count;
            bc_emit(f, BC_DUP, 0, 0);           /* dup range */
            bc_emit(f, BC_ITER_NEXT, 0, 0);     /* pops range, pushes (value, has_next) or (0) */
            int jump_false_idx = f->count;
            bc_emit(f, BC_JUMP_IF_FALSE, 0, 0); /* pop has_next, jump if false */
            bc_emit(f, BC_POP, 0, 0);           /* pop duplicate has_next */
            bc_emit(f, BC_STORE_VAR, bc_add_var(f, node->target->sval), 0); /* store value */
            if (node->block) bc_compile_stmt(f, node->block);
            bc_emit(f, BC_JUMP, loop_start, 0);
            f->code[jump_false_idx].arg = f->count;
            /* At exit: stack has [range, 0], need to pop both */
            bc_emit(f, BC_POP, 0, 0);
            bc_emit(f, BC_POP, 0, 0);
            break;
        }
        case N_RETURN: {
            if (node->value) bc_compile_expr(f, node->value);
            else bc_emit(f, BC_LOAD_NULL, 0, 0);
            bc_emit(f, BC_RETURN, 0, 0);
            break;
        }
        case N_FN: {
            BCFunc *lf = bc_func_new(node->sval);
            lf->var_count = node->param_count;
            lf->varnames = calloc(node->param_count > 0 ? node->param_count : 1, sizeof(char*));
            for (int i = 0; i < node->param_count; i++) {
                lf->varnames[i] = strdup(node->params[i]);
            }
            if (node->block) {
                for (int i = 0; i < node->block->body_count; i++) {
                    bc_compile_stmt(lf, node->block->body[i]);
                }
            }
            bc_emit(lf, BC_LOAD_NULL, 0, 0);
            bc_emit(lf, BC_RETURN, 0, 0);
            if (f->nested_count == f->nested_cap) {
                f->nested_cap = f->nested_cap ? f->nested_cap * 2 : 4;
                f->nested = realloc(f->nested, f->nested_cap * sizeof(BCFunc*));
            }
            f->nested[f->nested_count++] = lf;
            bc_emit(f, BC_LOAD_CONST, f->nested_count - 1, 0); /* index into consts? */
            /* Actually we need to store function objects. For now push null */
            bc_emit(f, BC_LOAD_NULL, 0, 0);
            bc_emit(f, BC_STORE_VAR, bc_add_var(f, node->sval), 0);
            break;
        }
        case N_CLASS: {
            /* Simplified: push null */
            bc_emit(f, BC_LOAD_NULL, 0, 0);
            bc_emit(f, BC_STORE_VAR, bc_add_var(f, node->sval), 0);
            break;
        }
        case N_BLOCK: {
            for (int i = 0; i < node->body_count; i++) {
                bc_compile_stmt(f, node->body[i]);
            }
            break;
        }
        case N_PROGRAM: {
            for (int i = 0; i < node->body_count; i++) {
                bc_compile_stmt(f, node->body[i]);
            }
            break;
        }
        default:
            break;
    }
}

static void bc_compile_node(BCFunc *f, ASTNode *node) {
    bc_compile_stmt(f, node);
}

BCFunc *bc_compile(ASTNode *program) {
    BCFunc *f = bc_func_new("<main>");
    bc_compile_stmt(f, program);
    bc_emit(f, BC_HALT, 0, 0);
    return f;
}

void bc_func_free(BCFunc *f) {
    if (!f) return;
    free(f->name);
    free(f->code);
    for (int i = 0; i < f->const_count; i++) val_release(f->consts[i]);
    free(f->consts);
    for (int i = 0; i < f->var_count; i++) free(f->varnames[i]);
    free(f->varnames);
    for (int i = 0; i < f->nested_count; i++) bc_func_free(f->nested[i]);
    free(f->nested);
    free(f);
}
