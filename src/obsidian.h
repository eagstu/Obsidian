#ifndef OBSIDIAN_H
#define OBSIDIAN_H

#include <stddef.h>

typedef enum {
    TOK_EOF = 0, TOK_INT, TOK_FLOAT, TOK_STR, TOK_IDENT,
    TOK_LET, TOK_FN, TOK_IF, TOK_ELSE, TOK_WHILE, TOK_FOR,
    TOK_RETURN, TOK_TRUE, TOK_FALSE, TOK_NIL, TOK_AND, TOK_OR, TOK_NOT,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE, TOK_LBRACKET, TOK_RBRACKET,
    TOK_COMMA, TOK_SEMI, TOK_COLON, TOK_DOT, TOK_ARROW,
    TOK_ASSIGN, TOK_EQ, TOK_NEQ, TOK_LT, TOK_LE, TOK_GT, TOK_GE,
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_PERCENT, TOK_BANG,
    TOK_ANDAND, TOK_OROR
} TokKind;

typedef struct {
    TokKind kind;
    char   *text;
    long long inum;
    double    fnum;
    int line;
} Token;

typedef struct {
    Token *toks;
    int    n, cap;
} TokenList;

TokenList lex_source(const char *src);

typedef enum {
    ND_INT, ND_FLOAT, ND_STR, ND_TRUE, ND_FALSE, ND_NIL, ND_IDENT,
    ND_UNARY, ND_BINARY, ND_AND, ND_OR,
    ND_CALL, ND_INDEX, ND_MEMBER,
    ND_LET, ND_ASSIGN, ND_BLOCK,
    ND_IF, ND_WHILE, ND_FOR, ND_FN, ND_RETURN,
    ND_ARRAY, ND_MAP
} NodeKind;

typedef struct Node {
    NodeKind kind;
    struct Node **kids;
    int nkids, cap;
    char *str;
    long long inum;
    double fnum;
    int line;
} Node;

Node *parse_tokens(const TokenList *tl);

typedef enum { V_NIL, V_BOOL, V_INT, V_FLOAT, V_STR, V_ARR, V_MAP, V_FN, V_BUILTIN } ValType;

typedef struct Value Value;
typedef struct Env   Env;
typedef struct Node  Node;
typedef Value (*BuiltinFn)(Value *args, int nargs);

struct Value {
    ValType type;
    union {
        long long i;
        double f;
        int b;
        char *s;
        struct { Value *items; int n, cap; } arr;
        struct { char **keys; Value *vals; int n, cap; } map;
        struct { Node *decl; Env *env; } fn;
        BuiltinFn bfn;
    } as;
};

struct Env {
    Env   *parent;
    char **names;
    Value *vals;
    int n, cap;
};

Value env_get(Env *e, const char *name, int line);
void  env_set(Env *e, const char *name, Value v);
void  env_assign(Env *e, const char *name, Value v, int line);

Env *global_env(void);

int obsidian_run_string(const char *src);
int obsidian_run_file(const char *path);
int obsidian_repl(void);

#endif
