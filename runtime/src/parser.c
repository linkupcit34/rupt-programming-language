#include "rupt.h"
#include <ctype.h>

static Token *PT;
static int PP;
static int PTN;

static Token *cur(){ return &PT[PP]; }
static void adv(){ if (PP < PTN) PP++; }
static int match_type(TType t, const char *val) {
    if (cur()->type == t && (val==NULL || (cur()->text && strcmp(cur()->text,val)==0))) { adv(); return 1; }
    return 0;
}
static void expect_type(TType t, const char *val) {
    if (!match_type(t,val)) { fprintf(stderr,"Parse error at %d:%d expected %d %s got %d %s\n", cur()->line, cur()->col, t, val?val:"", cur()->type, cur()->text?cur()->text:""); exit(1); }
}

ASTNode *ast_new(NodeType t) {
    ASTNode *n = calloc(1,sizeof(ASTNode));
    n->type=t;
    return n;
}
static void addstmt(ASTNode *blk, ASTNode *s) {
    if (blk->body_count == blk->body_cap) { blk->body_cap = blk->body_cap?blk->body_cap*2:8; blk->body = realloc(blk->body, blk->body_cap*sizeof(ASTNode*)); }
    blk->body[blk->body_count++]=s;
}

static ASTNode *parse_stmt();
static ASTNode *parse_expr();
static ASTNode *parse_block();
void ast_add_child(ASTNode *p, ASTNode *c);

static ASTNode *parse_program() {
    ASTNode *p = ast_new(N_PROGRAM);
    p->body_cap=16; p->body=calloc(16,sizeof(ASTNode*));
    while (cur()->type == T_NEWLINE) adv();
    if (cur()->type == T_KEYWORD && cur()->text && strcmp(cur()->text,"rupt")==0) adv();
    while (cur()->type == T_NEWLINE) adv();
    while (cur()->type != T_EOF) {
        if (cur()->type == T_NEWLINE) { adv(); continue; }
        if (cur()->type == T_DEDENT) { adv(); continue; }
        ASTNode *s = parse_stmt();
        if (s) addstmt(p,s);
    }
    return p;
}

static ASTNode *parse_block() {
    ASTNode *b = ast_new(N_BLOCK);
    b->body_cap=16; b->body=calloc(16,sizeof(ASTNode*));
    if (cur()->type == T_INDENT) adv();
    while (cur()->type != T_DEDENT && cur()->type != T_EOF) {
        if (cur()->type == T_NEWLINE) { adv(); continue; }
        ASTNode *s = parse_stmt();
        if (s) addstmt(b,s);
    }
    if (cur()->type == T_DEDENT) adv();
    return b;
}

static ASTNode *parse_simple_stmt() {
    if (cur()->type == T_IDENT && PP+1 < PTN && PT[PP+1].type == T_PUNCT && PT[PP+1].text && strcmp(PT[PP+1].text,":")==0) {
        ASTNode *n = ast_new(N_VARDECL);
        n->sval = strdup(cur()->text); adv();
        adv(); // :
        if (cur()->type == T_IDENT) adv();
        if (match_type(T_OP, "=")) n->value = parse_expr();
        return n;
    }
    ASTNode *e = parse_expr();
    if (cur()->type == T_OP && cur()->text && (strcmp(cur()->text,"=")==0 || strcmp(cur()->text,"+=")==0 || strcmp(cur()->text,"-=")==0 || strcmp(cur()->text,"*=")==0 || strcmp(cur()->text,"/=")==0)) {
        char *op = strdup(cur()->text); adv();
        ASTNode *v = parse_expr();
        if (strcmp(op,"=")==0) {
            ASTNode *a = ast_new(N_ASSIGN);
            a->target = e; a->value = v; a->op = op;
            return a;
        } else {
            ASTNode *a = ast_new(N_AUGASSIGN);
            char *tmp = malloc(strlen(op)); memcpy(tmp, op, strlen(op)-1); tmp[strlen(op)-1]=0; a->op = tmp;
            a->target = e; a->value = v;
            return a;
        }
    }
    ASTNode *es = ast_new(N_EXPRSTMT);
    es->test = e;
    return es;
}

static ASTNode *parse_stmt() {
    if (cur()->type == T_KEYWORD) {
        if (strcmp(cur()->text,"if")==0) {
            adv();
            ASTNode *n = ast_new(N_IF);
            n->test = parse_expr();
            expect_type(T_PUNCT, ":");
            while (cur()->type == T_NEWLINE) adv();
            if (cur()->type == T_INDENT) n->block = parse_block(); else { n->block=ast_new(N_BLOCK); n->block->body_cap=4; n->block->body=calloc(4,sizeof(ASTNode*)); ASTNode*s=parse_stmt(); if(s)addstmt(n->block,s); }
            n->elifs = NULL; n->elif_count=0; n->elif_cap=0;
            while (cur()->type == T_KEYWORD && (strcmp(cur()->text,"elif")==0 || strcmp(cur()->text,"else")==0)) {
                if (strcmp(cur()->text,"elif")==0) {
                    adv();
                    ASTNode *eif = ast_new(N_IF);
                    eif->test = parse_expr();
                    expect_type(T_PUNCT, ":");
                    while (cur()->type == T_NEWLINE) adv();
                    if (cur()->type == T_INDENT) eif->block = parse_block(); else { eif->block=ast_new(N_BLOCK); eif->block->body_cap=4; eif->block->body=calloc(4,sizeof(ASTNode*)); ASTNode*s=parse_stmt(); if(s)addstmt(eif->block,s); }
                    if (n->elif_count == n->elif_cap) { n->elif_cap = n->elif_cap?n->elif_cap*2:4; n->elifs = realloc(n->elifs, n->elif_cap*sizeof(ASTNode*)); }
                    n->elifs[n->elif_count++]=eif;
                } else {
                    adv();
                    expect_type(T_PUNCT, ":");
                    while (cur()->type == T_NEWLINE) adv();
                    if (cur()->type == T_INDENT) n->elseBody = parse_block(); else { n->elseBody=ast_new(N_BLOCK); n->elseBody->body_cap=4; n->elseBody->body=calloc(4,sizeof(ASTNode*)); ASTNode*s=parse_stmt(); if(s)addstmt(n->elseBody,s); }
                    break;
                }
            }
            return n;
        }
        if (strcmp(cur()->text,"while")==0) {
            adv();
            ASTNode *n = ast_new(N_WHILE);
            n->test = parse_expr();
            expect_type(T_PUNCT, ":");
            while (cur()->type == T_NEWLINE) adv();
            if (cur()->type == T_INDENT) n->block = parse_block(); else { n->block=ast_new(N_BLOCK); n->block->body_cap=4; n->block->body=calloc(4,sizeof(ASTNode*)); ASTNode*s=parse_stmt(); if(s)addstmt(n->block,s); }
            return n;
        }
        if (strcmp(cur()->text,"for")==0) {
            adv();
            ASTNode *n = ast_new(N_FOR);
            ASTNode *t = ast_new(N_IDENT); t->sval=strdup(cur()->text); adv();
            n->target = t;
            expect_type(T_KEYWORD, "in");
            n->value = parse_expr();
            expect_type(T_PUNCT, ":");
            while (cur()->type == T_NEWLINE) adv();
            if (cur()->type == T_INDENT) n->block = parse_block(); else { n->block=ast_new(N_BLOCK); n->block->body_cap=4; n->block->body=calloc(4,sizeof(ASTNode*)); ASTNode*s=parse_stmt(); if(s)addstmt(n->block,s); }
            return n;
        }
        if (strcmp(cur()->text,"fn")==0 || strcmp(cur()->text,"def")==0) {
            adv();
            ASTNode *n = ast_new(N_FN);
            n->sval = strdup(cur()->text); adv();
            expect_type(T_PUNCT, "(");
            n->params=NULL; n->param_count=0; n->param_cap=0;
            n->defaults=NULL; n->default_count=0;
            if (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,")")==0)) {
                do {
                    if (cur()->type==T_OP && cur()->text && strcmp(cur()->text,"*")==0) { adv(); }
                    char *pname = strdup(cur()->text); adv();
                    if (n->param_count==n->param_cap){n->param_cap=n->param_cap?n->param_cap*2:4; n->params=realloc(n->params,n->param_cap*sizeof(char*));}
                    n->params[n->param_count++]=pname;
                    if (match_type(T_PUNCT, ":")) { if (cur()->type==T_IDENT) adv(); }
                    if (match_type(T_OP, "=")) {
                        ASTNode *d = parse_expr();
                        if (n->default_count==0) { n->defaults=calloc(n->param_count,sizeof(ASTNode*)); }
                        n->defaults = realloc(n->defaults, n->param_count*sizeof(ASTNode*));
                        n->defaults[n->param_count-1]=d;
                    }
                    if (!match_type(T_PUNCT, ",")) break;
                } while (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,")")==0));
            }
            expect_type(T_PUNCT, ")");
            if (match_type(T_OP, "->")) { if (cur()->type==T_IDENT) adv(); }
            expect_type(T_PUNCT, ":");
            while (cur()->type == T_NEWLINE) adv();
            if (cur()->type == T_INDENT) n->block = parse_block(); else { n->block=ast_new(N_BLOCK); n->block->body_cap=4; n->block->body=calloc(4,sizeof(ASTNode*)); ASTNode*s=parse_stmt(); if(s)addstmt(n->block,s); }
            return n;
        }
        if (strcmp(cur()->text,"class")==0) {
            adv();
            ASTNode *n = ast_new(N_CLASS);
            n->sval = strdup(cur()->text); adv();
            if (match_type(T_PUNCT, "(")) {
                while (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,")")==0)) {
                    ASTNode *b = parse_expr();
                    ast_add_child(n,b);
                    if (!match_type(T_PUNCT, ",")) break;
                }
                expect_type(T_PUNCT, ")");
            }
            expect_type(T_PUNCT, ":");
            while (cur()->type == T_NEWLINE) adv();
            if (cur()->type == T_INDENT) n->block = parse_block(); else { n->block=ast_new(N_BLOCK); n->block->body_cap=4; n->block->body=calloc(4,sizeof(ASTNode*)); ASTNode*s=parse_stmt(); if(s)addstmt(n->block,s); }
            return n;
        }
        if (strcmp(cur()->text,"return")==0) {
            adv();
            ASTNode *n = ast_new(N_RETURN);
            if (!(cur()->type==T_NEWLINE || cur()->type==T_EOF || cur()->type==T_DEDENT)) n->value = parse_expr();
            return n;
        }
        if (strcmp(cur()->text,"import")==0) {
            adv();
            ASTNode *n = ast_new(N_IMPORT);
            n->module = strdup(cur()->text); adv();
            while (match_type(T_PUNCT, ".")) {
                char buf[512]; snprintf(buf,512,"%s.%s",n->module,cur()->text); free(n->module); n->module=strdup(buf); adv();
            }
            if (cur()->type==T_KEYWORD && strcmp(cur()->text,"as")==0) { adv(); char *a=strdup(cur()->text); adv(); n->names=calloc(1,sizeof(char*)); n->names[0]=a; n->name_count=1; }
            else { n->names=calloc(1,sizeof(char*)); n->names[0]=strdup(n->module); n->name_count=1; char *last=strrchr(n->module,'.'); if (last) n->names[0]=strdup(last+1); else n->names[0]=strdup(n->module); }
            return n;
        }
        if (strcmp(cur()->text,"from")==0) {
            adv();
            ASTNode *n = ast_new(N_FROMIMPORT);
            n->module = strdup(cur()->text); adv();
            while (match_type(T_PUNCT, ".")) { char buf[512]; snprintf(buf,512,"%s.%s",n->module,cur()->text); free(n->module); n->module=strdup(buf); adv(); }
            expect_type(T_KEYWORD, "import");
            n->names=NULL; n->name_count=0; n->aliases=NULL;
            do {
                char *iname = strdup(cur()->text); adv();
                n->name_count++;
                n->names = realloc(n->names, n->name_count*sizeof(char*));
                n->names[n->name_count-1]=iname;
                n->aliases = realloc(n->aliases, n->name_count*sizeof(char*));
                n->aliases[n->name_count-1]=NULL;
                if (match_type(T_KEYWORD, "as")) { n->aliases[n->name_count-1]=strdup(cur()->text); adv(); }
                if (!match_type(T_PUNCT, ",")) break;
            } while (cur()->type==T_IDENT || cur()->type==T_OP);
            return n;
        }
        if (strcmp(cur()->text,"try")==0) {
            adv();
            ASTNode *n = ast_new(N_TRY);
            expect_type(T_PUNCT, ":");
            while (cur()->type == T_NEWLINE) adv();
            if (cur()->type == T_INDENT) n->block = parse_block(); else { n->block=ast_new(N_BLOCK); n->block->body_cap=4; n->block->body=calloc(4,sizeof(ASTNode*)); ASTNode*s=parse_stmt(); if(s)addstmt(n->block,s); }
            while (cur()->type==T_KEYWORD && strcmp(cur()->text,"except")==0) {
                adv();
                ASTNode *h = ast_new(N_BLOCK);
                if (cur()->type==T_IDENT) adv();
                if (cur()->type==T_KEYWORD && strcmp(cur()->text,"as")==0) { adv(); if (cur()->type==T_IDENT) adv(); }
                expect_type(T_PUNCT, ":");
                while (cur()->type == T_NEWLINE) adv();
                if (cur()->type == T_INDENT) h = parse_block(); else { h=ast_new(N_BLOCK); h->body_cap=4; h->body=calloc(4,sizeof(ASTNode*)); ASTNode*s=parse_stmt(); if(s)addstmt(h,s); }
                ast_add_child(n,h);
            }
            if (cur()->type==T_KEYWORD && strcmp(cur()->text,"finally")==0) {
                adv(); expect_type(T_PUNCT,":");
                while (cur()->type == T_NEWLINE) adv();
                ASTNode *f;
                if (cur()->type == T_INDENT) f = parse_block(); else { f=ast_new(N_BLOCK); f->body_cap=4; f->body=calloc(4,sizeof(ASTNode*)); ASTNode*s=parse_stmt(); if(s)addstmt(f,s); }
                n->elseBody = f;
            }
            return n;
        }
        if (strcmp(cur()->text,"raise")==0) {
            adv();
            ASTNode *n = ast_new(N_RAISE);
            if (!(cur()->type==T_NEWLINE||cur()->type==T_EOF||cur()->type==T_DEDENT)) n->value = parse_expr();
            return n;
        }
        if (strcmp(cur()->text,"assert")==0) {
            adv();
            ASTNode *n = ast_new(N_ASSERT);
            n->test = parse_expr();
            if (match_type(T_PUNCT, ",")) n->value = parse_expr();
            return n;
        }
        if (strcmp(cur()->text,"break")==0) { adv(); return ast_new(N_BREAK); }
        if (strcmp(cur()->text,"continue")==0) { adv(); return ast_new(N_CONTINUE); }
        if (strcmp(cur()->text,"pass")==0) { adv(); return ast_new(N_PASS); }
    }
    return parse_simple_stmt();
}

static ASTNode *parse_or();
static ASTNode *parse_and();
static ASTNode *parse_not();
static ASTNode *parse_cmp();
static ASTNode *parse_add();
static ASTNode *parse_mul();
static ASTNode *parse_pow();
static ASTNode *parse_unary();
static ASTNode *parse_postfix();
static ASTNode *parse_primary();

static ASTNode *fold_binary(ASTNode *node);
static ASTNode *fold_unary(ASTNode *node);
static ASTNode *fold_tree(ASTNode *node);

ASTNode *parse_expr(){ 
    ASTNode *result = parse_or(); 
    return fold_tree(result); 
}

static ASTNode *parse_or() {
    ASTNode *l = parse_and();
    while (cur()->type==T_KEYWORD && strcmp(cur()->text,"or")==0) { adv(); ASTNode *r=parse_and(); ASTNode *b=ast_new(N_BINARY); b->op=strdup("or"); b->opcode=OP_OR; b->left=l; b->right=r; l=b; }
    return l;
}
static ASTNode *parse_and() {
    ASTNode *l = parse_not();
    while (cur()->type==T_KEYWORD && strcmp(cur()->text,"and")==0) { adv(); ASTNode *r=parse_not(); ASTNode *b=ast_new(N_BINARY); b->op=strdup("and"); b->opcode=OP_AND; b->left=l; b->right=r; l=b; }
    return l;
}
static ASTNode *parse_not() {
    if (cur()->type==T_KEYWORD && strcmp(cur()->text,"not")==0) { adv(); ASTNode *n=ast_new(N_UNARY); n->op=strdup("not"); n->opcode=OP_NOT; n->operand=parse_not(); return n; }
    return parse_cmp();
}
static ASTNode *parse_cmp() {
    ASTNode *l = parse_add();
    while ((cur()->type==T_OP && (strcmp(cur()->text,"==")==0||strcmp(cur()->text,"!=")==0||strcmp(cur()->text,"<")==0||strcmp(cur()->text,">")==0||strcmp(cur()->text,"<=")==0||strcmp(cur()->text,">=")==0)) ||
           (cur()->type==T_KEYWORD && (strcmp(cur()->text,"in")==0||strcmp(cur()->text,"is")==0))) {
        char *op = strdup(cur()->text); adv();
        OpCode opc = OP_NONE;
        if (strcmp(op,"==")==0) opc = OP_EQ;
        else if (strcmp(op,"!=")==0) opc = OP_NE;
        else if (strcmp(op,"<")==0) opc = OP_LT;
        else if (strcmp(op,">")==0) opc = OP_GT;
        else if (strcmp(op,"<=")==0) opc = OP_LE;
        else if (strcmp(op,">=")==0) opc = OP_GE;
        else if (strcmp(op,"is")==0) opc = OP_IS;
        else if (strcmp(op,"in")==0) opc = OP_IN;
        if (strcmp(op,"is")==0 && cur()->type==T_KEYWORD && strcmp(cur()->text,"not")==0) { free(op); op=strdup("is not"); opc = OP_ISNOT; adv(); }
        ASTNode *r = parse_add();
        ASTNode *b=ast_new(N_BINARY); b->op=op; b->opcode=opc; b->left=l; b->right=r; l=b;
    }
    return l;
}
static ASTNode *parse_add() {
    ASTNode *l = parse_mul();
    while (cur()->type==T_OP && (strcmp(cur()->text,"+")==0||strcmp(cur()->text,"-")==0)) {
        char *op=strdup(cur()->text); adv();
        OpCode opc = (strcmp(op,"+")==0) ? OP_ADD : OP_SUB;
        ASTNode *r=parse_mul();
        ASTNode *b=ast_new(N_BINARY); b->op=op; b->opcode=opc; b->left=l; b->right=r; l=b;
    }
    return l;
}
static ASTNode *parse_mul() {
    ASTNode *l = parse_pow();
    while (cur()->type==T_OP && (strcmp(cur()->text,"*")==0||strcmp(cur()->text,"/")==0||strcmp(cur()->text,"%")==0||strcmp(cur()->text,"//")==0)) {
        char *op=strdup(cur()->text); adv();
        OpCode opc = OP_NONE;
        if (strcmp(op,"*")==0) opc = OP_MUL;
        else if (strcmp(op,"/")==0) opc = OP_DIV;
        else if (strcmp(op,"%")==0) opc = OP_MOD;
        else if (strcmp(op,"//")==0) opc = OP_DIV;
        ASTNode *r=parse_pow();
        ASTNode *b=ast_new(N_BINARY); b->op=op; b->opcode=opc; b->left=l; b->right=r; l=b;
    }
    return l;
}
static ASTNode *parse_pow() {
    ASTNode *base = parse_unary();
    if (cur()->type==T_OP && cur()->text && strcmp(cur()->text,"**")==0) {
        adv();
        ASTNode *exp = parse_pow();
        ASTNode *b=ast_new(N_BINARY); b->op=strdup("**"); b->opcode=OP_POW; b->left=base; b->right=exp; return b;
    }
    return base;
}
static ASTNode *parse_unary() {
    if (cur()->type==T_OP && (strcmp(cur()->text,"-")==0||strcmp(cur()->text,"+")==0)) {
        char *op=strdup(cur()->text); adv();
        ASTNode *n=ast_new(N_UNARY); n->op=op; n->opcode = (strcmp(op,"-")==0) ? OP_NEG : OP_NONE; n->operand=parse_unary(); return n;
    }
    if (cur()->type==T_KEYWORD && strcmp(cur()->text,"lambda")==0) {
        adv();
        ASTNode *n=ast_new(N_LAMBDA);
        n->params=NULL; n->param_count=0; n->param_cap=0;
        if (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,":")==0)) {
            do {
                char *pname=strdup(cur()->text); adv();
                if (n->param_count==n->param_cap){n->param_cap=n->param_cap?n->param_cap*2:4; n->params=realloc(n->params,n->param_cap*sizeof(char*));}
                n->params[n->param_count++]=pname;
                if (!match_type(T_PUNCT,",")) break;
            } while (cur()->type==T_IDENT);
        }
        expect_type(T_PUNCT,":");
        n->block = ast_new(N_BLOCK); n->block->body_cap=1; n->block->body=calloc(1,sizeof(ASTNode*));
        ASTNode *e = parse_expr();
        n->block->body[n->block->body_count++]=e;
        n->value = e;
        return n;
    }
    return parse_postfix();
}
static ASTNode *parse_postfix() {
    ASTNode *e = parse_primary();
    while (1) {
        if (cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,"(")==0) {
            adv();
            ASTNode *c = ast_new(N_CALL);
            c->target = e;
            c->args=NULL; c->arg_count=0; c->arg_cap=0; c->arg_kind=NULL; c->arg_names=NULL;
            if (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,")")==0)) {
                do {
                    if (cur()->type==T_IDENT && PP+1<PTN && PT[PP+1].type==T_OP && PT[PP+1].text && strcmp(PT[PP+1].text,"=")==0) {
                        char *name=strdup(cur()->text); adv(); adv();
                        ASTNode *v=parse_expr();
                        c->arg_count++;
                        c->args=realloc(c->args,c->arg_count*sizeof(ASTNode*));
                        c->args[c->arg_count-1]=v;
                        if (!c->arg_kind){ c->arg_kind=calloc(c->arg_count,sizeof(int)); } else { c->arg_kind=realloc(c->arg_kind,c->arg_count*sizeof(int)); }
                        c->arg_kind[c->arg_count-1]=1;
                        if (!c->arg_names){ c->arg_names=calloc(c->arg_count,sizeof(char*)); } else { c->arg_names=realloc(c->arg_names,c->arg_count*sizeof(char*)); }
                        c->arg_names[c->arg_count-1]=name;
                    } else if (cur()->type==T_OP && cur()->text && strcmp(cur()->text,"*")==0) {
                        adv();
                        if (match_type(T_OP,"*")) {
                            ASTNode *v=parse_expr();
                            c->arg_count++;
                            c->args=realloc(c->args,c->arg_count*sizeof(ASTNode*));
                            c->args[c->arg_count-1]=v;
                            if (!c->arg_kind){ c->arg_kind=calloc(c->arg_count,sizeof(int)); } else { c->arg_kind=realloc(c->arg_kind,c->arg_count*sizeof(int)); }
                            c->arg_kind[c->arg_count-1]=3;
                        } else {
                            ASTNode *v=parse_expr();
                            c->arg_count++;
                            c->args=realloc(c->args,c->arg_count*sizeof(ASTNode*));
                            c->args[c->arg_count-1]=v;
                            if (!c->arg_kind){ c->arg_kind=calloc(c->arg_count,sizeof(int)); } else { c->arg_kind=realloc(c->arg_kind,c->arg_count*sizeof(int)); }
                            c->arg_kind[c->arg_count-1]=2;
                        }
                    } else {
                        ASTNode *v=parse_expr();
                        c->arg_count++;
                        c->args=realloc(c->args,c->arg_count*sizeof(ASTNode*));
                        c->args[c->arg_count-1]=v;
                        if (!c->arg_kind){ c->arg_kind=calloc(c->arg_count,sizeof(int)); } else { c->arg_kind=realloc(c->arg_kind,c->arg_count*sizeof(int)); }
                        c->arg_kind[c->arg_count-1]=0;
                        if (!c->arg_names){ c->arg_names=calloc(c->arg_count,sizeof(char*)); } else { c->arg_names=realloc(c->arg_names,c->arg_count*sizeof(char*)); }
                        c->arg_names[c->arg_count-1]=NULL;
                    }
                    if (!match_type(T_PUNCT,",")) break;
                } while (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,")")==0));
            }
            expect_type(T_PUNCT,")");
            e = c;
        } else if (cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,"[")==0) {
            adv();
            if (cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,":")==0) {
                adv();
                ASTNode *sl = ast_new(N_SLICE);
                sl->target = e;
                sl->start = NULL;
                sl->stop = NULL; sl->step = NULL;
                if (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,"]")==0)) sl->stop = parse_expr();
                if (match_type(T_PUNCT,":")) { if (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,"]")==0)) sl->step = parse_expr(); }
                expect_type(T_PUNCT,"]");
                e = sl;
            } else {
                ASTNode *idx = parse_expr();
                if (match_type(T_PUNCT,":")) {
                    ASTNode *sl = ast_new(N_SLICE);
                    sl->target = e;
                    sl->start = idx;
                    sl->stop = NULL; sl->step = NULL;
                    if (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,"]")==0)) sl->stop = parse_expr();
                    if (match_type(T_PUNCT,":")) { if (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,"]")==0)) sl->step = parse_expr(); }
                    expect_type(T_PUNCT,"]");
                    e = sl;
                } else {
                    expect_type(T_PUNCT,"]");
                    ASTNode *ix = ast_new(N_INDEX);
                    ix->target = e; ix->value = idx;
                    e = ix;
                }
            }
        } else if (cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,".")==0) {
            adv();
            ASTNode *a = ast_new(N_ATTR);
            a->target = e;
            a->sval = strdup(cur()->text); adv();
            e = a;
        } else break;
    }
    return e;
}

static ASTNode *parse_primary() {
    Token *t = cur();
    if (t->type == T_NUMBER) {
        ASTNode *n = ast_new(N_LITERAL);
        if (strchr(t->text,'.') || strchr(t->text,'e') || strchr(t->text,'E')) { n->fval = t->num; n->ival = 0; n->bval = 1; }
        else { n->ival = (long long)t->num; n->fval = (double)n->ival; n->bval = 0; }
        adv();
        return n;
    }
    if (t->type == T_STRING) {
        if (strchr(t->text,'{') && strchr(t->text,'}')) {
            ASTNode *n = ast_new(N_INTERPSTR);
            n->sval = strdup(t->text);
            adv();
            return n;
        }
        ASTNode *n = ast_new(N_LITERAL);
        n->sval = strdup(t->text);
        n->op = strdup("str");
        adv();
        return n;
    }
    if (t->type == T_KEYWORD && (strcmp(t->text,"true")==0||strcmp(t->text,"false")==0)) {
        ASTNode *n = ast_new(N_BOOL);
        n->bval = strcmp(t->text,"true")==0;
        adv();
        return n;
    }
    if (t->type == T_KEYWORD && strcmp(t->text,"none")==0) {
        adv(); return ast_new(N_NONE);
    }
    if (t->type == T_IDENT) {
        ASTNode *n = ast_new(N_IDENT);
        n->sval = strdup(t->text);
        adv();
        return n;
    }
    if (t->type == T_PUNCT && t->text && strcmp(t->text,"(")==0) {
        adv();
        if (match_type(T_PUNCT,")")) {
            ASTNode *n = ast_new(N_TUPLE); n->children=NULL; n->child_count=0; return n;
        }
        ASTNode *first = parse_expr();
        if (match_type(T_PUNCT,",")) {
            ASTNode *tu = ast_new(N_TUPLE);
            ast_add_child(tu, first);
            if (!(cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,")")==0)) {
                ASTNode *e = parse_expr(); ast_add_child(tu,e);
                while (match_type(T_PUNCT,",")) {
                    if (cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,")")==0) break;
                    ASTNode *e2 = parse_expr(); ast_add_child(tu,e2);
                }
            }
            expect_type(T_PUNCT,")");
            return tu;
        }
        expect_type(T_PUNCT,")");
        return first;
    }
    if (t->type == T_PUNCT && t->text && strcmp(t->text,"[")==0) {
        adv();
        if (match_type(T_PUNCT,"]")) {
            ASTNode *l = ast_new(N_LIST); return l;
        }
        ASTNode *first = parse_expr();
        if (cur()->type==T_KEYWORD && strcmp(cur()->text,"for")==0) {
            adv();
            ASTNode *comp = ast_new(N_COMPREHENSION);
            comp->value = first;
            ASTNode *tgt = ast_new(N_IDENT); tgt->sval=strdup(cur()->text); adv();
            comp->target = tgt;
            expect_type(T_KEYWORD,"in");
            comp->left = parse_expr();
            if (cur()->type==T_KEYWORD && strcmp(cur()->text,"if")==0) { adv(); comp->test = parse_expr(); }
            expect_type(T_PUNCT,"]");
            return comp;
        }
        ASTNode *l = ast_new(N_LIST);
        ast_add_child(l, first);
        while (match_type(T_PUNCT,",")) {
            if (cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,"]")==0) break;
            ASTNode *e = parse_expr();
            ast_add_child(l,e);
        }
        expect_type(T_PUNCT,"]");
        return l;
    }
    if (t->type == T_PUNCT && t->text && strcmp(t->text,"{")==0) {
        adv();
        if (match_type(T_PUNCT,"}")) {
            ASTNode *m = ast_new(N_MAP); return m;
        }
        ASTNode *first = parse_expr();
        if (match_type(T_PUNCT,":")) {
            ASTNode *val = parse_expr();
            if (cur()->type==T_KEYWORD && strcmp(cur()->text,"for")==0) {
                adv();
                ASTNode *comp = ast_new(N_COMPREHENSION);
                comp->left = first; comp->value = val;
                comp->op = strdup("map");
                ASTNode *tgt = ast_new(N_IDENT); tgt->sval=strdup(cur()->text); adv();
                comp->target = tgt;
                expect_type(T_KEYWORD,"in");
                comp->right = parse_expr();
                if (cur()->type==T_KEYWORD && strcmp(cur()->text,"if")==0) { adv(); comp->test = parse_expr(); }
                expect_type(T_PUNCT,"}");
                return comp;
            }
            ASTNode *m = ast_new(N_MAP);
            if (m->entry_cap==0){m->entry_cap=4; m->keys=calloc(4,sizeof(ASTNode*)); m->values=calloc(4,sizeof(ASTNode*));}
            m->keys[m->entry_count]=first; m->values[m->entry_count]=val; m->entry_count++;
            while (match_type(T_PUNCT,",")) {
                if (cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,"}")==0) break;
                ASTNode *k = parse_expr(); expect_type(T_PUNCT,":"); ASTNode *v = parse_expr();
                if (m->entry_count==m->entry_cap){m->entry_cap*=2; m->keys=realloc(m->keys,m->entry_cap*sizeof(ASTNode*)); m->values=realloc(m->values,m->entry_cap*sizeof(ASTNode*));}
                m->keys[m->entry_count]=k; m->values[m->entry_count]=v; m->entry_count++;
            }
            expect_type(T_PUNCT,"}");
            return m;
        }
        if (cur()->type==T_KEYWORD && strcmp(cur()->text,"for")==0) {
            adv();
            ASTNode *comp = ast_new(N_COMPREHENSION);
            comp->value = first;
            comp->op = strdup("set");
            ASTNode *tgt = ast_new(N_IDENT); tgt->sval=strdup(cur()->text); adv();
            comp->target = tgt;
            expect_type(T_KEYWORD,"in");
            comp->left = parse_expr();
            if (cur()->type==T_KEYWORD && strcmp(cur()->text,"if")==0) { adv(); comp->test = parse_expr(); }
            expect_type(T_PUNCT,"}");
            return comp;
        }
        ASTNode *s = ast_new(N_SET);
        ast_add_child(s, first);
        while (match_type(T_PUNCT,",")) {
            if (cur()->type==T_PUNCT && cur()->text && strcmp(cur()->text,"}")==0) break;
            ASTNode *e = parse_expr(); ast_add_child(s,e);
        }
        expect_type(T_PUNCT,"}");
        return s;
    }
    fprintf(stderr,"Unexpected token %d %s at %d:%d\n", t->type, t->text?t->text:"", t->line, t->col);
    exit(1);
}

void ast_add_child(ASTNode *p, ASTNode *c) {
    if (p->child_count == p->child_cap) { p->child_cap = p->child_cap?p->child_cap*2:8; p->children = realloc(p->children, p->child_cap*sizeof(ASTNode*)); }
    p->children[p->child_count++]=c;
}
void ast_add_stmt(ASTNode *p, ASTNode *c) { addstmt(p,c); }

/* ===== Constant Folding ===== */
static Value *eval_literal(ASTNode *n) {
    if (n->type == N_LITERAL) {
        if (n->op && strcmp(n->op, "str") == 0) return val_str(n->sval ? n->sval : "");
        if (n->bval) return val_float(n->fval);
        if (n->sval && (strchr(n->sval, '.') || strchr(n->sval, 'e') || strchr(n->sval, 'E'))) return val_float(n->fval);
        return val_int(n->ival);
    }
    if (n->type == N_BOOL) return val_bool(n->bval);
    if (n->type == N_NONE) return val_null();
    return NULL;
}

static ASTNode *fold_binary(ASTNode *node) {
    Value *lv = eval_literal(node->left);
    Value *rv = eval_literal(node->right);
    if (!lv || !rv) return node;
    
    Value *result = NULL;
    OpCode op = node->opcode;
    
    if (op == OP_ADD) {
        if (lv->type == VAL_STR || rv->type == VAL_STR) {
            char buf[4096];
            char *ls = strdup(val_to_str(lv));
            char *rs = strdup(val_to_str(rv));
            snprintf(buf, 4096, "%s%s", ls, rs);
            free(ls); free(rs);
            result = val_str(buf);
        } else if (lv->type == VAL_INT && rv->type == VAL_INT) {
            result = val_int(lv->as.integer + rv->as.integer);
        } else {
            double dl = lv->type == VAL_INT ? lv->as.integer : lv->as.floating;
            double dr = rv->type == VAL_INT ? rv->as.integer : rv->as.floating;
            result = val_float(dl + dr);
        }
    } else if (op == OP_SUB) {
        if (lv->type == VAL_INT && rv->type == VAL_INT) {
            result = val_int(lv->as.integer - rv->as.integer);
        } else {
            double dl = lv->type == VAL_INT ? lv->as.integer : lv->as.floating;
            double dr = rv->type == VAL_INT ? rv->as.integer : rv->as.floating;
            result = val_float(dl - dr);
        }
    } else if (op == OP_MUL) {
        if (lv->type == VAL_INT && rv->type == VAL_INT) {
            result = val_int(lv->as.integer * rv->as.integer);
        } else {
            double dl = lv->type == VAL_INT ? lv->as.integer : lv->as.floating;
            double dr = rv->type == VAL_INT ? rv->as.integer : rv->as.floating;
            result = val_float(dl * dr);
        }
    } else if (op == OP_DIV) {
        double dl = lv->type == VAL_INT ? lv->as.integer : lv->as.floating;
        double dr = rv->type == VAL_INT ? rv->as.integer : rv->as.floating;
        result = val_float(dl / dr);
    } else if (op == OP_MOD) {
        if (lv->type == VAL_INT && rv->type == VAL_INT) {
            result = val_int(lv->as.integer % rv->as.integer);
        } else {
            double dl = lv->type == VAL_INT ? lv->as.integer : lv->as.floating;
            double dr = rv->type == VAL_INT ? rv->as.integer : rv->as.floating;
            result = val_float(fmod(dl, dr));
        }
    } else if (op == OP_POW) {
        double dl = lv->type == VAL_INT ? lv->as.integer : lv->as.floating;
        double dr = rv->type == VAL_INT ? rv->as.integer : rv->as.floating;
        result = val_float(pow(dl, dr));
    } else if (op == OP_EQ) {
        result = val_bool(val_equals(lv, rv));
    } else if (op == OP_NE) {
        result = val_bool(!val_equals(lv, rv));
    } else if (op == OP_LT) {
        if (lv->type == VAL_STR && rv->type == VAL_STR) result = val_bool(strcmp(lv->as.string, rv->as.string) < 0);
        else result = val_bool(((lv->type == VAL_INT ? lv->as.integer : lv->as.floating) < (rv->type == VAL_INT ? rv->as.integer : rv->as.floating)));
    } else if (op == OP_GT) {
        if (lv->type == VAL_STR && rv->type == VAL_STR) result = val_bool(strcmp(lv->as.string, rv->as.string) > 0);
        else result = val_bool(((lv->type == VAL_INT ? lv->as.integer : lv->as.floating) > (rv->type == VAL_INT ? rv->as.integer : rv->as.floating)));
    } else if (op == OP_LE) {
        if (lv->type == VAL_STR && rv->type == VAL_STR) result = val_bool(strcmp(lv->as.string, rv->as.string) <= 0);
        else result = val_bool(((lv->type == VAL_INT ? lv->as.integer : lv->as.floating) <= (rv->type == VAL_INT ? rv->as.integer : rv->as.floating)));
    } else if (op == OP_GE) {
        if (lv->type == VAL_STR && rv->type == VAL_STR) result = val_bool(strcmp(lv->as.string, rv->as.string) >= 0);
        else result = val_bool(((lv->type == VAL_INT ? lv->as.integer : lv->as.floating) >= (rv->type == VAL_INT ? rv->as.integer : rv->as.floating)));
    } else if (op == OP_IS) {
        result = val_bool(lv == rv);
    } else if (op == OP_ISNOT) {
        result = val_bool(lv != rv);
    } else if (op == OP_AND) {
        result = val_bool(val_truthy(lv) && val_truthy(rv));
    } else if (op == OP_OR) {
        result = val_bool(val_truthy(lv) || val_truthy(rv));
    }
    
    val_release(lv);
    val_release(rv);
    
    if (result) {
        ASTNode *folded = ast_new(N_LITERAL);
        if (result->type == VAL_INT) { folded->ival = result->as.integer; folded->fval = (double)result->as.integer; folded->bval = 0; }
        else if (result->type == VAL_FLOAT) { folded->fval = result->as.floating; folded->ival = 0; folded->bval = 1; }
        else if (result->type == VAL_BOOL) { folded->bval = result->as.boolean; folded->ival = 0; folded->fval = 0.0; }
        else if (result->type == VAL_STR) { folded->sval = strdup(result->as.string); folded->op = strdup("str"); folded->ival = 0; folded->fval = 0.0; folded->bval = 0; }
        else if (result->type == VAL_NULL) { folded->type = N_NONE; }
        val_release(result);
        return folded;
    }
    return node;
}

static ASTNode *fold_unary(ASTNode *node) {
    Value *ov = eval_literal(node->operand);
    if (!ov) return node;
    
    Value *result = NULL;
    if (node->opcode == OP_NEG) {
        if (ov->type == VAL_INT) result = val_int(-ov->as.integer);
        else if (ov->type == VAL_FLOAT) result = val_float(-ov->as.floating);
    } else if (node->opcode == OP_NOT) {
        result = val_bool(!val_truthy(ov));
    }
    
    val_release(ov);
    
    if (result) {
        ASTNode *folded = ast_new(N_LITERAL);
        if (result->type == VAL_INT) { folded->ival = result->as.integer; folded->fval = (double)result->as.integer; folded->bval = 0; }
        else if (result->type == VAL_FLOAT) { folded->fval = result->as.floating; folded->ival = 0; folded->bval = 1; }
        else if (result->type == VAL_BOOL) { folded->bval = result->as.boolean; folded->ival = 0; folded->fval = 0.0; }
        val_release(result);
        return folded;
    }
    return node;
}

static ASTNode *fold_tree(ASTNode *node) {
    if (!node) return node;
    if (node->type == N_BINARY) {
        node->left = fold_tree(node->left);
        node->right = fold_tree(node->right);
        return fold_binary(node);
    }
    if (node->type == N_UNARY) {
        node->operand = fold_tree(node->operand);
        return fold_unary(node);
    }
    for (int i = 0; i < node->child_count; i++) {
        node->children[i] = fold_tree(node->children[i]);
    }
    if (node->test) node->test = fold_tree(node->test);
    if (node->block) node->block = fold_tree(node->block);
    if (node->elseBody) node->elseBody = fold_tree(node->elseBody);
    if (node->value) node->value = fold_tree(node->value);
    if (node->target) node->target = fold_tree(node->target);
    if (node->start) node->start = fold_tree(node->start);
    if (node->stop) node->stop = fold_tree(node->stop);
    if (node->step) node->step = fold_tree(node->step);
    return node;
}

ASTNode *parse_source(const char *src) {
    Lexer *L = lex_source(src);
    PT = L->toks;
    PTN = L->count;
    PP = 0;
    ASTNode *prog = parse_program();
    return prog;
}
