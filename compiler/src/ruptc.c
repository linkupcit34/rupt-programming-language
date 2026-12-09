// Rupt -> C transpiler (pure C, compiles with TCC)
// Usage:
//   tcc -o ruptc.exe compilator/ruptc.c
//   ruptc.exe program.rupt program.c
//   tcc -o program.exe program.c src\value.c src\env.c src\eval.c src\parser.c src\lexer.c -I src

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef enum { TK_EOF, TK_NEWLINE, TK_INDENT, TK_DEDENT, TK_NUMBER, TK_STRING, TK_IDENT, TK_KEYWORD, TK_OP, TK_PUNCT, TK_UNKNOWN } TkType;

typedef struct {
    TkType type;
    char *text;
    double num;
    int line, col;
} Token;

static Token *toks = NULL;
static int toks_count = 0, toks_cap = 0;
static int pos = 0;

static void add_tok(TkType type, const char *text, double num, int line, int col) {
    if (toks_count == toks_cap) { toks_cap = toks_cap ? toks_cap * 2 : 1024; toks = realloc(toks, toks_cap * sizeof(Token)); }
    toks[toks_count].type = type;
    toks[toks_count].text = text ? strdup(text) : NULL;
    toks[toks_count].num = num;
    toks[toks_count].line = line;
    toks[toks_count].col = col;
    toks_count++;
}

static int is_keyword(const char *s) {
    static const char *kws[] = {"fn","def","class","if","elif","else","for","while","return","import","from","as","try","except","finally","raise","true","false","none","and","or","not","in","is","break","continue","pass","rupt",NULL};
    for (int i = 0; kws[i]; i++) if (strcmp(kws[i], s) == 0) return 1;
    return 0;
}

static void lex(const char *src) {
    int n = (int)strlen(src);
    int p = 0, line = 1, col = 1;
    int atLineStart = 1;
    int indentStack[256]; int indentTop = 0; indentStack[0] = 0;
    while (p < n) {
        char ch = src[p];
        if (ch == '\n') { add_tok(TK_NEWLINE, NULL, 0, line, col); p++; line++; col = 1; atLineStart = 1; continue; }
        if (ch == '\r') { p++; continue; }
        if (atLineStart && (ch == ' ' || ch == '\t')) {
            int spaces = 0, pp = p;
            while (pp < n && (src[pp] == ' ' || src[pp] == '\t')) { if (src[pp] == '\t') spaces += 4; else spaces++; pp++; }
            if (pp >= n || src[pp] == '\n' || src[pp] == '\r' || src[pp] == '#') { p = pp; continue; }
            int cur = indentStack[indentTop];
            if (spaces > cur) { indentStack[++indentTop] = spaces; add_tok(TK_INDENT, NULL, (double)spaces, line, 1); }
            else if (spaces < cur) { while (indentTop > 0 && indentStack[indentTop] > spaces) { indentTop--; add_tok(TK_DEDENT, NULL, 0, line, 1); } }
            p = pp; col = spaces + 1; atLineStart = 0; continue;
        }
        if (atLineStart && indentStack[indentTop] != 0) { while (indentTop > 0) { indentTop--; add_tok(TK_DEDENT, NULL, 0, line, 1); } }
        atLineStart = 0;
        if (ch == '#') { while (p < n && src[p] != '\n') p++; continue; }
        if (ch == ' ' || ch == '\t') { p++; col++; continue; }
        int sl = line, sc = col;
        if (isdigit((unsigned char)ch)) {
            char buf[256]; int bi = 0; int hasDot = 0, hasExp = 0;
            while (p < n && (isdigit((unsigned char)src[p]) || src[p] == '.' || src[p] == '_' || src[p] == 'e' || src[p] == 'E' || src[p] == '+' || src[p] == '-')) {
                if (src[p] == '_') { p++; col++; continue; }
                if (bi < 255) buf[bi++] = src[p];
                if (src[p] == '.') hasDot = 1;
                if (src[p] == 'e' || src[p] == 'E') hasExp = 1;
                p++; col++;
            }
            buf[bi] = 0;
            double val = hasDot || hasExp ? atof(buf) : (double)atoll(buf);
            add_tok(TK_NUMBER, buf, val, sl, sc); continue;
        }
        if (ch == '"' || ch == '\'') {
            char quote = ch; p++; col++;
            char buf[4096]; int bi = 0;
            while (p < n && src[p] != quote) {
                if (src[p] == '\\') { p++; col++; char esc = src[p]; char m = esc; if (esc == 'n') m = '\n'; else if (esc == 't') m = '\t'; else if (esc == 'r') m = '\r'; if (bi < 4095) buf[bi++] = m; p++; col++; continue; }
                if (src[p] == '\n') { line++; col = 1; } else col++;
                if (bi < 4095) buf[bi++] = src[p];
                p++;
            }
            buf[bi] = 0; p++; col++;
            add_tok(TK_STRING, buf, 0, sl, sc); continue;
        }
        if (p + 2 < n && strncmp(src + p, "**=", 3) == 0) { add_tok(TK_OP, "**=", 0, sl, sc); p += 3; col += 3; continue; }
        if (p + 2 < n && strncmp(src + p, "//=", 3) == 0) { add_tok(TK_OP, "//=", 0, sl, sc); p += 3; col += 3; continue; }
        static const char *ops2[] = {"==","!=","<=",">=","**","//","+=","-=","*=","/=","%=","->","=>",NULL};
        char two[3] = {src[p], src[p+1], 0};
        int is2 = 0;
        for (int i = 0; ops2[i]; i++) if (strncmp(ops2[i], two, 2) == 0) { is2 = 1; break; }
        if (is2) { add_tok(TK_OP, two, 0, sl, sc); p += 2; col += 2; continue; }
        if (strchr("+-*/%<>=!&|", ch)) { char b[2] = {ch, 0}; add_tok(TK_OP, b, 0, sl, sc); p++; col++; continue; }
        if (strchr("()[]{}:,.@", ch)) { char b[2] = {ch, 0}; add_tok(TK_PUNCT, b, 0, sl, sc); p++; col++; continue; }
        if (isalpha((unsigned char)ch) || ch == '_') {
            char buf[256]; int bi = 0;
            while (p < n && (isalnum((unsigned char)src[p]) || src[p] == '_')) { if (bi < 255) buf[bi++] = src[p]; p++; col++; }
            buf[bi] = 0;
            if (is_keyword(buf)) add_tok(TK_KEYWORD, buf, 0, sl, sc);
            else add_tok(TK_IDENT, buf, 0, sl, sc);
            continue;
        }
        char b[2] = {ch, 0}; add_tok(TK_UNKNOWN, b, 0, sl, sc); p++; col++;
    }
    while (indentTop > 0) { indentTop--; add_tok(TK_DEDENT, NULL, 0, line, 1); }
    add_tok(TK_EOF, NULL, 0, line, col);
}

static Token cur_tok() { return toks[pos]; }
static void adv() { if (pos < toks_count) pos++; }
static int match_type(TkType t, const char *val) {
    if (toks[pos].type == t && (val == NULL || (toks[pos].text && strcmp(toks[pos].text, val) == 0))) { adv(); return 1; }
    return 0;
}
static void expect_type(TkType t, const char *val) {
    if (!match_type(t, val)) { fprintf(stderr, "Parse error at %d:%d\n", toks[pos].line, toks[pos].col); exit(1); }
}

typedef enum { N_PROGRAM, N_BLOCK, N_EXPRSTMT, N_VARDECL, N_ASSIGN, N_PRINT, N_IF, N_WHILE, N_FOR, N_FN, N_RETURN, N_CALL, N_BINARY, N_UNARY, N_LITERAL, N_IDENT, N_BOOL, N_NONE, N_LIST } NodeType;

typedef struct AstNode {
    NodeType type;
    struct AstNode **children; int child_count, child_cap;
    char *sval;
    long long ival;
    double fval;
    int bval;
    char *op;
    struct AstNode *left, *right, *operand, *test, *value, *target, *block, *elseBody;
    char **params; int param_count;
    struct AstNode **body; int body_count, body_cap;
    struct AstNode **elifs; int elif_count, elif_cap;
} AstNode;

static AstNode *ast_new(NodeType t) {
    AstNode *n = calloc(1, sizeof(AstNode));
    n->type = t;
    return n;
}
static void ast_add_child(AstNode *p, AstNode *c) {
    if (p->child_count == p->child_cap) { p->child_cap = p->child_cap ? p->child_cap * 2 : 8; p->children = realloc(p->children, p->child_cap * sizeof(AstNode*)); }
    p->children[p->child_count++] = c;
}
static void ast_add_body(AstNode *p, AstNode *c) {
    if (p->body_count == p->body_cap) { p->body_cap = p->body_cap ? p->body_cap * 2 : 8; p->body = realloc(p->body, p->body_cap * sizeof(AstNode*)); }
    p->body[p->body_count++] = c;
}

static AstNode *parse_stmt();
static AstNode *parse_expr();
static AstNode *parse_block();

static AstNode *parse_program() {
    AstNode *p = ast_new(N_PROGRAM);
    while (cur_tok().type == TK_NEWLINE) adv();
    if (cur_tok().type == TK_KEYWORD && strcmp(cur_tok().text, "rupt") == 0) adv();
    while (cur_tok().type == TK_NEWLINE) adv();
    while (cur_tok().type != TK_EOF) {
        if (cur_tok().type == TK_NEWLINE || cur_tok().type == TK_DEDENT) { adv(); continue; }
        AstNode *s = parse_stmt();
        if (s) ast_add_body(p, s);
    }
    return p;
}

static AstNode *parse_block() {
    AstNode *b = ast_new(N_BLOCK);
    if (cur_tok().type == TK_INDENT) adv();
    while (cur_tok().type != TK_DEDENT && cur_tok().type != TK_EOF) {
        if (cur_tok().type == TK_NEWLINE) { adv(); continue; }
        AstNode *s = parse_stmt();
        if (s) ast_add_body(b, s);
    }
    if (cur_tok().type == TK_DEDENT) adv();
    return b;
}

static AstNode *parse_simple_stmt() {
    if (cur_tok().type == TK_IDENT && pos + 1 < toks_count && toks[pos + 1].type == TK_PUNCT && strcmp(toks[pos + 1].text, ":") == 0) {
        AstNode *n = ast_new(N_VARDECL);
        n->sval = strdup(cur_tok().text); adv(); adv();
        if (cur_tok().type == TK_IDENT) adv();
        if (match_type(TK_OP, "=")) n->value = parse_expr();
        return n;
    }
    AstNode *e = parse_expr();
    if (cur_tok().type == TK_OP && (strcmp(cur_tok().text, "=") == 0 || strcmp(cur_tok().text, "+=") == 0 || strcmp(cur_tok().text, "-=") == 0 || strcmp(cur_tok().text, "*=") == 0 || strcmp(cur_tok().text, "/=") == 0)) {
        char *op = strdup(cur_tok().text); adv();
        AstNode *v = parse_expr();
        AstNode *a = ast_new(N_ASSIGN);
        a->target = e; a->value = v; a->op = op;
        return a;
    }
    if (cur_tok().type == TK_IDENT && strcmp(cur_tok().text, "print") == 0 && pos + 1 < toks_count && toks[pos + 1].type == TK_PUNCT && strcmp(toks[pos + 1].text, "(") == 0) {
        adv(); adv();
        AstNode *n = ast_new(N_PRINT);
        n->children = calloc(8, sizeof(AstNode*));
        if (!(cur_tok().type == TK_PUNCT && strcmp(cur_tok().text, ")") == 0)) {
            do {
                n->children[n->child_count++] = parse_expr();
                if (!match_type(TK_PUNCT, ",")) break;
            } while (!(cur_tok().type == TK_PUNCT && strcmp(cur_tok().text, ")") == 0));
        }
        expect_type(TK_PUNCT, ")");
        return n;
    }
    AstNode *es = ast_new(N_EXPRSTMT);
    es->value = e;
    return es;
}

static AstNode *parse_stmt() {
    if (cur_tok().type == TK_KEYWORD) {
        if (strcmp(cur_tok().text, "if") == 0) {
            adv();
            AstNode *n = ast_new(N_IF);
            n->test = parse_expr();
            expect_type(TK_PUNCT, ":");
            while (cur_tok().type == TK_NEWLINE) adv();
            if (cur_tok().type == TK_INDENT) n->block = parse_block();
            else { n->block = ast_new(N_BLOCK); AstNode *s = parse_stmt(); if (s) ast_add_body(n->block, s); }
            while (cur_tok().type == TK_KEYWORD && (strcmp(cur_tok().text, "elif") == 0 || strcmp(cur_tok().text, "else") == 0)) {
                if (strcmp(cur_tok().text, "elif") == 0) {
                    adv();
                    AstNode *eif = ast_new(N_IF);
                    eif->test = parse_expr();
                    expect_type(TK_PUNCT, ":");
                    while (cur_tok().type == TK_NEWLINE) adv();
                    if (cur_tok().type == TK_INDENT) eif->block = parse_block();
                    else { eif->block = ast_new(N_BLOCK); AstNode *s = parse_stmt(); if (s) ast_add_body(eif->block, s); }
                    ast_add_child(n, eif);
                } else {
                    adv(); expect_type(TK_PUNCT, ":");
                    while (cur_tok().type == TK_NEWLINE) adv();
                    if (cur_tok().type == TK_INDENT) n->elseBody = parse_block();
                    else { n->elseBody = ast_new(N_BLOCK); AstNode *s = parse_stmt(); if (s) ast_add_body(n->elseBody, s); }
                    break;
                }
            }
            return n;
        }
        if (strcmp(cur_tok().text, "while") == 0) {
            adv();
            AstNode *n = ast_new(N_WHILE);
            n->test = parse_expr();
            expect_type(TK_PUNCT, ":");
            while (cur_tok().type == TK_NEWLINE) adv();
            if (cur_tok().type == TK_INDENT) n->block = parse_block();
            else { n->block = ast_new(N_BLOCK); AstNode *s = parse_stmt(); if (s) ast_add_body(n->block, s); }
            return n;
        }
        if (strcmp(cur_tok().text, "for") == 0) {
            adv();
            AstNode *n = ast_new(N_FOR);
            AstNode *t = ast_new(N_IDENT); t->sval = strdup(cur_tok().text); adv();
            n->target = t;
            expect_type(TK_KEYWORD, "in");
            n->value = parse_expr();
            expect_type(TK_PUNCT, ":");
            while (cur_tok().type == TK_NEWLINE) adv();
            if (cur_tok().type == TK_INDENT) n->block = parse_block();
            else { n->block = ast_new(N_BLOCK); AstNode *s = parse_stmt(); if (s) ast_add_body(n->block, s); }
            return n;
        }
        if (strcmp(cur_tok().text, "fn") == 0 || strcmp(cur_tok().text, "def") == 0) {
            adv();
            AstNode *n = ast_new(N_FN);
            n->sval = strdup(cur_tok().text); adv();
            expect_type(TK_PUNCT, "(");
            n->params = NULL; n->param_count = 0;
            if (!(cur_tok().type == TK_PUNCT && strcmp(cur_tok().text, ")") == 0)) {
                do {
                    n->params = realloc(n->params, (n->param_count + 1) * sizeof(char*));
                    n->params[n->param_count++] = strdup(cur_tok().text); adv();
                    if (match_type(TK_PUNCT, ":")) { if (cur_tok().type == TK_IDENT) adv(); }
                    if (match_type(TK_OP, "=")) { parse_expr(); }
                    if (!match_type(TK_PUNCT, ",")) break;
                } while (!(cur_tok().type == TK_PUNCT && strcmp(cur_tok().text, ")") == 0));
            }
            expect_type(TK_PUNCT, ")");
            if (match_type(TK_OP, "->")) { if (cur_tok().type == TK_IDENT) adv(); }
            expect_type(TK_PUNCT, ":");
            while (cur_tok().type == TK_NEWLINE) adv();
            if (cur_tok().type == TK_INDENT) n->block = parse_block();
            else { n->block = ast_new(N_BLOCK); AstNode *s = parse_stmt(); if (s) ast_add_body(n->block, s); }
            return n;
        }
        if (strcmp(cur_tok().text, "return") == 0) {
            adv();
            AstNode *n = ast_new(N_RETURN);
            if (!(cur_tok().type == TK_NEWLINE || cur_tok().type == TK_EOF || cur_tok().type == TK_DEDENT)) n->value = parse_expr();
            return n;
        }
        if (strcmp(cur_tok().text, "break") == 0) { adv(); return ast_new(N_BLOCK); }
        if (strcmp(cur_tok().text, "continue") == 0) { adv(); return ast_new(N_BLOCK); }
        if (strcmp(cur_tok().text, "pass") == 0) { adv(); return ast_new(N_BLOCK); }
    }
    return parse_simple_stmt();
}

static AstNode *parse_or();
static AstNode *parse_and();
static AstNode *parse_not();
static AstNode *parse_cmp();
static AstNode *parse_add();
static AstNode *parse_mul();
static AstNode *parse_pow();
static AstNode *parse_unary();
static AstNode *parse_postfix();
static AstNode *parse_primary();

AstNode *parse_expr() { return parse_or(); }

static AstNode *parse_or() {
    AstNode *l = parse_and();
    while (cur_tok().type == TK_KEYWORD && strcmp(cur_tok().text, "or") == 0) { adv(); AstNode *r = parse_and(); AstNode *b = ast_new(N_BINARY); b->op = strdup("or"); b->left = l; b->right = r; l = b; }
    return l;
}
static AstNode *parse_and() {
    AstNode *l = parse_not();
    while (cur_tok().type == TK_KEYWORD && strcmp(cur_tok().text, "and") == 0) { adv(); AstNode *r = parse_not(); AstNode *b = ast_new(N_BINARY); b->op = strdup("and"); b->left = l; b->right = r; l = b; }
    return l;
}
static AstNode *parse_not() {
    if (cur_tok().type == TK_KEYWORD && strcmp(cur_tok().text, "not") == 0) { adv(); AstNode *n = ast_new(N_UNARY); n->op = strdup("not"); n->operand = parse_not(); return n; }
    return parse_cmp();
}
static AstNode *parse_cmp() {
    AstNode *l = parse_add();
    while ((cur_tok().type == TK_OP && (strcmp(cur_tok().text, "==") == 0 || strcmp(cur_tok().text, "!=") == 0 || strcmp(cur_tok().text, "<") == 0 || strcmp(cur_tok().text, ">") == 0 || strcmp(cur_tok().text, "<=") == 0 || strcmp(cur_tok().text, ">=") == 0)) ||
           (cur_tok().type == TK_KEYWORD && (strcmp(cur_tok().text, "in") == 0 || strcmp(cur_tok().text, "is") == 0))) {
        char *op = strdup(cur_tok().text); adv();
        AstNode *r = parse_add();
        AstNode *b = ast_new(N_BINARY); b->op = op; b->left = l; b->right = r; l = b;
    }
    return l;
}
static AstNode *parse_add() {
    AstNode *l = parse_mul();
    while (cur_tok().type == TK_OP && (strcmp(cur_tok().text, "+") == 0 || strcmp(cur_tok().text, "-") == 0)) {
        char *op = strdup(cur_tok().text); adv();
        AstNode *r = parse_mul();
        AstNode *b = ast_new(N_BINARY); b->op = op; b->left = l; b->right = r; l = b;
    }
    return l;
}
static AstNode *parse_mul() {
    AstNode *l = parse_pow();
    while (cur_tok().type == TK_OP && (strcmp(cur_tok().text, "*") == 0 || strcmp(cur_tok().text, "/") == 0 || strcmp(cur_tok().text, "%") == 0)) {
        char *op = strdup(cur_tok().text); adv();
        AstNode *r = parse_pow();
        AstNode *b = ast_new(N_BINARY); b->op = op; b->left = l; b->right = r; l = b;
    }
    return l;
}
static AstNode *parse_pow() {
    AstNode *base = parse_unary();
    if (cur_tok().type == TK_OP && strcmp(cur_tok().text, "**") == 0) { adv(); AstNode *e = parse_pow(); AstNode *b = ast_new(N_BINARY); b->op = strdup("**"); b->left = base; b->right = e; return b; }
    return base;
}
static AstNode *parse_unary() {
    if (cur_tok().type == TK_OP && (strcmp(cur_tok().text, "-") == 0 || strcmp(cur_tok().text, "+") == 0)) {
        char *op = strdup(cur_tok().text); adv(); AstNode *n = ast_new(N_UNARY); n->op = op; n->operand = parse_unary(); return n;
    }
    return parse_postfix();
}
static AstNode *parse_postfix() {
    AstNode *e = parse_primary();
    while (1) {
        if (cur_tok().type == TK_PUNCT && strcmp(cur_tok().text, "(") == 0) {
            adv();
            AstNode *c = ast_new(N_CALL);
            c->target = e;
            c->children = NULL; c->child_count = 0;
            if (!(cur_tok().type == TK_PUNCT && strcmp(cur_tok().text, ")") == 0)) {
                do {
                    AstNode *v = parse_expr();
                    c->children = realloc(c->children, (c->child_count + 1) * sizeof(AstNode*));
                    c->children[c->child_count++] = v;
                    if (!match_type(TK_PUNCT, ",")) break;
                } while (!(cur_tok().type == TK_PUNCT && strcmp(cur_tok().text, ")") == 0));
            }
            expect_type(TK_PUNCT, ")");
            e = c;
        } else break;
    }
    return e;
}
static AstNode *parse_primary() {
    Token *t = &toks[pos];
    if (t->type == TK_NUMBER) {
        AstNode *n = ast_new(N_LITERAL);
        if (strchr(t->text, '.') || strchr(t->text, 'e') || strchr(t->text, 'E')) { n->fval = t->num; n->ival = 0; n->bval = 1; }
        else { n->ival = (long long)t->num; n->fval = (double)n->ival; n->bval = 0; }
        adv(); return n;
    }
    if (t->type == TK_STRING) {
        AstNode *n = ast_new(N_LITERAL);
        n->sval = strdup(t->text); n->op = strdup("str");
        adv(); return n;
    }
    if (t->type == TK_KEYWORD && (strcmp(t->text, "true") == 0 || strcmp(t->text, "false") == 0)) {
        AstNode *n = ast_new(N_BOOL); n->bval = strcmp(t->text, "true") == 0;
        adv(); return n;
    }
    if (t->type == TK_KEYWORD && strcmp(t->text, "none") == 0) { adv(); return ast_new(N_NONE); }
    if (t->type == TK_IDENT) {
        AstNode *n = ast_new(N_IDENT); n->sval = strdup(t->text);
        adv(); return n;
    }
    if (t->type == TK_PUNCT && strcmp(t->text, "(") == 0) {
        adv();
        if (match_type(TK_PUNCT, ")")) return ast_new(N_LIST);
        AstNode *first = parse_expr();
        if (match_type(TK_PUNCT, ",")) {
            AstNode *tu = ast_new(N_LIST);
            ast_add_child(tu, first);
            if (!(cur_tok().type == TK_PUNCT && strcmp(cur_tok().text, ")") == 0)) {
                AstNode *e = parse_expr(); ast_add_child(tu, e);
                while (match_type(TK_PUNCT, ",")) {
                    if (cur_tok().type == TK_PUNCT && strcmp(cur_tok().text, ")") == 0) break;
                    AstNode *e2 = parse_expr(); ast_add_child(tu, e2);
                }
            }
            expect_type(TK_PUNCT, ")");
            return tu;
        }
        expect_type(TK_PUNCT, ")");
        return first;
    }
    if (t->type == TK_PUNCT && strcmp(t->text, "[") == 0) {
        adv();
        if (match_type(TK_PUNCT, "]")) return ast_new(N_LIST);
        AstNode *first = parse_expr();
        AstNode *l = ast_new(N_LIST);
        ast_add_child(l, first);
        while (match_type(TK_PUNCT, ",")) {
            if (cur_tok().type == TK_PUNCT && strcmp(cur_tok().text, "]") == 0) break;
            AstNode *e = parse_expr(); ast_add_child(l, e);
        }
        expect_type(TK_PUNCT, "]");
        return l;
    }
    fprintf(stderr, "Unexpected token %d %s at %d:%d\n", (int)t->type, t->text ? t->text : "", t->line, t->col);
    exit(1);
}

AstNode *parse_source(const char *src) {
    lex(src);
    pos = 0;
    AstNode *prog = parse_program();
    return prog;
}

static FILE *out;
static int lbl = 0;
static int new_lbl() { return lbl++; }

static void emit_indent(int n) { for (int i = 0; i < n; i++) fprintf(out, "  "); }

static void emit_expr(AstNode *node, int indent) {
    if (!node) { fprintf(out, "val_null()"); return; }
    switch (node->type) {
        case N_LITERAL:
            if (node->op && strcmp(node->op, "str") == 0) fprintf(out, "val_str(\"%s\")", node->sval);
            else if (node->bval) fprintf(out, "val_float(%g)", node->fval);
            else fprintf(out, "val_int(%lld)", node->ival);
            break;
        case N_BOOL: fprintf(out, "val_bool(%d)", node->bval); break;
        case N_NONE: fprintf(out, "val_null()"); break;
        case N_IDENT: fprintf(out, "env_get(env, \"%s\")", node->sval); break;
        case N_UNARY:
            fprintf(out, "rupt_unary(\"%s\", ", node->op);
            emit_expr(node->operand, indent);
            fprintf(out, ")");
            break;
        case N_BINARY:
            fprintf(out, "rupt_binary(\"%s\", ", node->op);
            emit_expr(node->left, indent);
            fprintf(out, ", ");
            emit_expr(node->right, indent);
            fprintf(out, ")");
            break;
        case N_CALL: {
            fprintf(out, "rupt_call_func(env, \"%s\", %d, (Value*[]){", node->target ? node->target->sval : "?", node->child_count);
            for (int i = 0; i < node->child_count; i++) { if (i) fprintf(out, ", "); emit_expr(node->children[i], indent); }
            fprintf(out, "})");
            break;
        }
        default: fprintf(out, "val_null()"); break;
    }
}

static void emit_stmt(AstNode *node, int indent);

static void emit_block(AstNode *block, int indent) {
    if (!block) return;
    if (block->type == N_BLOCK || block->type == N_PROGRAM) {
        for (int i = 0; i < block->body_count; i++) emit_stmt(block->body[i], indent);
    } else emit_stmt(block, indent);
}

static void emit_stmt(AstNode *node, int indent) {
    if (!node) return;
    emit_indent(indent);
    switch (node->type) {
        case N_EXPRSTMT: {
            fprintf(out, "{ Value *__v = ");
            emit_expr(node->value, indent);
            fprintf(out, "; if (__v) val_release(__v); }\n");
            break;
        }
        case N_PRINT: {
            fprintf(out, "{ ");
            for (int i = 0; i < node->child_count; i++) {
                if (i) fprintf(out, " printf(\" \"); ");
                fprintf(out, "printf(\"%s\", val_to_str(");
                emit_expr(node->children[i], indent);
                fprintf(out, "));");
            }
            fprintf(out, " printf(\"\\n\"); }\n");
            break;
        }
        case N_VARDECL: {
            fprintf(out, "{ Value *__v = ");
            if (node->value) emit_expr(node->value, indent);
            else fprintf(out, "val_null()");
            fprintf(out, "; env_set(env, \"%s\", __v); if (__v) val_release(__v); }\n", node->sval);
            break;
        }
        case N_ASSIGN: {
            fprintf(out, "{ Value *__v = ");
            emit_expr(node->value, indent);
            fprintf(out, "; env_set(env, \"%s\", __v); if (__v) val_release(__v); }\n", node->target->sval);
            break;
        }
        case N_IF: {
            int end = new_lbl();
            fprintf(out, "if (!val_truthy(");
            emit_expr(node->test, indent);
            fprintf(out, ")) goto L%d;\n", end);
            emit_block(node->block, indent);
            fprintf(out, "goto L%d;\nL%d:\n", end, end);
            break;
        }
        case N_WHILE: {
            int start = new_lbl(), end = new_lbl();
            fprintf(out, "L%d:\n", start);
            fprintf(out, "if (!val_truthy(");
            emit_expr(node->test, indent);
            fprintf(out, ")) goto L%d;\n", end);
            emit_block(node->block, indent);
            fprintf(out, "goto L%d;\nL%d:\n", start, end);
            break;
        }
        case N_FOR: {
            fprintf(out, "{ Value *__iter = ");
            emit_expr(node->value, indent);
            fprintf(out, "; if (__iter && __iter->type == VAL_LIST) { for (int __i = 0; __i < (int)__iter->as.list.count; __i++) { Env *__le = env_new(env); env_set(__le, \"%s\", __iter->as.list.items[__i]);", node->target->sval);
            emit_block(node->block, indent + 2);
            fprintf(out, " } } if (__iter) val_release(__iter); }\n");
            break;
        }
        case N_FN: {
            fprintf(out, "/* fn %s: runtime function definition needed */\n", node->sval);
            break;
        }
        case N_RETURN: {
            fprintf(out, "return ");
            if (node->value) emit_expr(node->value, indent);
            else fprintf(out, "val_null()");
            fprintf(out, ";\n");
            break;
        }
        default:
            fprintf(out, "/* unhandled stmt %d */\n", (int)node->type);
            break;
    }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "Usage: ruptc <input.rupt> <output.c>\n"); return 1; }
    FILE *f = fopen(argv[1], "rb");
    if (!f) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    char *src = (char*)malloc(sz + 1); fread(src, 1, sz, f); src[sz] = 0; fclose(f);

    AstNode *prog = parse_source(src);
    free(src);

    out = fopen(argv[2], "w");
    if (!out) { fprintf(stderr, "Cannot write %s\n", argv[2]); return 1; }

    fprintf(out, "#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <math.h>\n#include \"rupt.h\"\n\n");
    fprintf(out, "static Value *rupt_call_func(Env *env, const char *name, int argc, Value **args) {\n");
    fprintf(out, "    Value *fv = env_get(env, name);\n");
    fprintf(out, "    if (fv && fv->type == VAL_FUNC) return call_function(fv->as.func, args, argc, env);\n");
    fprintf(out, "    if (strcmp(name, \"print\") == 0) {\n");
    fprintf(out, "        for (int i = 0; i < argc; i++) { if (i) printf(\" \"); printf(\"%%s\", val_to_str(args[i])); }\n");
    fprintf(out, "        printf(\"\\n\"); return val_null(); }\n");
    fprintf(out, "    return val_null();\n");
    fprintf(out, "}\n\n");
    fprintf(out, "static Value *rupt_unary(const char *op, Value *v) {\n");
    fprintf(out, "    if (strcmp(op, \"-\") == 0) { if (v->type == VAL_INT) return val_int(-v->as.integer); if (v->type == VAL_FLOAT) return val_float(-v->as.floating); return v; }\n");
    fprintf(out, "    if (strcmp(op, \"not\") == 0) return val_bool(!val_truthy(v)); return v;\n");
    fprintf(out, "}\n\n");
    fprintf(out, "static Value *rupt_binary(const char *op, Value *l, Value *r) {\n");
    fprintf(out, "    if (strcmp(op, \"+\") == 0) { if (l->type == VAL_INT && r->type == VAL_INT) return val_int(l->as.integer + r->as.integer); return val_float((l->type==VAL_INT?(double)l->as.integer:l->as.floating) + (r->type==VAL_INT?(double)r->as.integer:r->as.floating)); }\n");
    fprintf(out, "    if (strcmp(op, \"-\") == 0) { if (l->type == VAL_INT && r->type == VAL_INT) return val_int(l->as.integer - r->as.integer); return val_float((l->type==VAL_INT?(double)l->as.integer:l->as.floating) - (r->type==VAL_INT?(double)r->as.integer:r->as.floating)); }\n");
    fprintf(out, "    if (strcmp(op, \"*\") == 0) { if (l->type == VAL_INT && r->type == VAL_INT) return val_int(l->as.integer * r->as.integer); return val_float((l->type==VAL_INT?(double)l->as.integer:l->as.floating) * (r->type==VAL_INT?(double)r->as.integer:r->as.floating)); }\n");
    fprintf(out, "    if (strcmp(op, \"/\") == 0) return val_float((l->type==VAL_INT?(double)l->as.integer:l->as.floating) / (r->type==VAL_INT?(double)r->as.integer:r->as.floating));\n");
    fprintf(out, "    if (strcmp(op, \"==\") == 0) return val_bool(val_equals(l, r));\n");
    fprintf(out, "    if (strcmp(op, \"!=\") == 0) return val_bool(!val_equals(l, r));\n");
    fprintf(out, "    if (strcmp(op, \"<\") == 0 || strcmp(op, \">\") == 0 || strcmp(op, \"<=\") == 0 || strcmp(op, \">=\") == 0) {\n");
    fprintf(out, "        double dl = l->type == VAL_INT ? (double)l->as.integer : l->as.floating;\n");
    fprintf(out, "        double dr = r->type == VAL_INT ? (double)r->as.integer : r->as.floating;\n");
    fprintf(out, "        if (strcmp(op, \"<\") == 0) return val_bool(dl < dr);\n");
    fprintf(out, "        if (strcmp(op, \">\") == 0) return val_bool(dl > dr);\n");
    fprintf(out, "        if (strcmp(op, \"<=\") == 0) return val_bool(dl <= dr);\n");
    fprintf(out, "        return val_bool(dl >= dr); }\n");
    fprintf(out, "}\n\n");

    fprintf(out, "int main(int argc, char **argv) {\n");
    fprintf(out, "    Env *env = env_new(NULL);\n");
    fprintf(out, "    Frame fr; fr.signal = SIG_NONE; fr.retval = NULL; fr.exc = NULL;\n");
    emit_block(prog, 4);
    fprintf(out, "    printf(\"by duzzter by nixx\\n\");\n");
    fprintf(out, "    return 0;\n");
    fprintf(out, "}\n");

    fclose(out);
    printf("Transpiled %s -> %s\n", argv[1], argv[2]);
    return 0;
}
