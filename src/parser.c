#include "obsidian.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct {
    const Token *toks;
    int pos;
} Parser;

static Node *node_new(NodeKind k, int line) {
    Node *n = (Node *)calloc(1, sizeof(Node));
    n->kind = k;
    n->line = line;
    return n;
}

static void node_add(Node *n, Node *kid) {
    if (n->nkids == n->cap) {
        n->cap = n->cap ? n->cap * 2 : 4;
        n->kids = (Node **)realloc(n->kids, sizeof(Node *) * (size_t)n->cap);
    }
    n->kids[n->nkids++] = kid;
}

static const Token *peek(Parser *p)  { return &p->toks[p->pos]; }
static int check(Parser *p, TokKind k) { return peek(p)->kind == k; }
static int match(Parser *p, TokKind k) { if (check(p, k)) { p->pos++; return 1; } return 0; }

static const Token *advance(Parser *p) {
    const Token *t = peek(p);
    if (t->kind != TOK_EOF) p->pos++;
    return t;
}

static int prev_line(Parser *p) { return p->toks[p->pos > 0 ? p->pos - 1 : 0].line; }

static Node *expression(Parser *p);
static Node *declaration(Parser *p);

static Node *expect_ident(Parser *p) {
    const Token *t = peek(p);
    if (t->kind != TOK_IDENT) {
        fprintf(stderr, "obsidian: linha %d: esperado identificador, encontrado '%s'\n",
                t->line, t->text ? t->text : "fim do arquivo");
        exit(1);
    }
    p->pos++;
    Node *n = node_new(ND_IDENT, t->line);
    n->str = t->text;
    return n;
}

static void expect(Parser *p, TokKind k, const char *what) {
    if (!check(p, k)) {
        const Token *t = peek(p);
        fprintf(stderr, "obsidian: linha %d: esperado %s, encontrado '%s'\n",
                t->line, what, t->text ? t->text : "fim do arquivo");
        exit(1);
    }
    p->pos++;
}

static Node *parse_block(Parser *p) {
    Node *blk = node_new(ND_BLOCK, peek(p)->line);
    expect(p, TOK_LBRACE, "'{'");
    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF))
        node_add(blk, declaration(p));
    expect(p, TOK_RBRACE, "'}'");
    return blk;
}

static Node *parse_map_literal(Parser *p) {
    Node *m = node_new(ND_MAP, peek(p)->line);
    expect(p, TOK_LBRACE, "'{'");
    while (!check(p, TOK_RBRACE)) {
        const Token *t = peek(p);
        if (t->kind != TOK_IDENT && t->kind != TOK_STR) {
            fprintf(stderr, "obsidian: linha %d: chave de mapa invalida\n", t->line);
            exit(1);
        }
        p->pos++;
        Node *key = node_new(ND_STR, t->line);
        key->str = t->text;
        expect(p, TOK_COLON, "':'");
        node_add(m, key);
        node_add(m, expression(p));
        if (!match(p, TOK_COMMA)) break;
    }
    expect(p, TOK_RBRACE, "'}'");
    return m;
}

static Node *parse_fn_body(Parser *p, Node *fn) {
    expect(p, TOK_LPAREN, "'('");
    while (!check(p, TOK_RPAREN)) {
        node_add(fn, expect_ident(p));
        if (!match(p, TOK_COMMA)) break;
    }
    expect(p, TOK_RPAREN, "')'");
    node_add(fn, parse_block(p));
    return fn;
}

static Node *parse_primary(Parser *p) {
    const Token *t = peek(p);
    switch (t->kind) {
        case TOK_INT: {
            p->pos++;
            Node *n = node_new(ND_INT, t->line);
            n->inum = t->inum;
            return n;
        }
        case TOK_FLOAT: {
            p->pos++;
            Node *n = node_new(ND_FLOAT, t->line);
            n->fnum = t->fnum;
            return n;
        }
        case TOK_STR: {
            p->pos++;
            Node *n = node_new(ND_STR, t->line);
            n->str = t->text;
            return n;
        }
        case TOK_FN: {
            p->pos++;
            Node *fn = node_new(ND_FN, t->line);
            return parse_fn_body(p, fn);
        }
        case TOK_TRUE:  { p->pos++; return node_new(ND_TRUE, t->line); }
        case TOK_FALSE: { p->pos++; return node_new(ND_FALSE, t->line); }
        case TOK_NIL:   { p->pos++; return node_new(ND_NIL, t->line); }
        case TOK_IDENT: return expect_ident(p);
        case TOK_LPAREN: {
            p->pos++;
            Node *e = expression(p);
            expect(p, TOK_RPAREN, "')'");
            return e;
        }
        case TOK_LBRACKET: {
            p->pos++;
            Node *arr = node_new(ND_ARRAY, t->line);
            while (!check(p, TOK_RBRACKET)) {
                node_add(arr, expression(p));
                if (!match(p, TOK_COMMA)) break;
            }
            expect(p, TOK_RBRACKET, "']'");
            return arr;
        }
        case TOK_LBRACE:
            return parse_map_literal(p);
        default:
            fprintf(stderr, "obsidian: linha %d: expressao inesperada perto de '%s'\n",
                    t->line, t->text ? t->text : "fim do arquivo");
            exit(1);
    }
}

static Node *parse_call_args(Parser *p, Node *callee) {
    Node *call = node_new(ND_CALL, callee->line);
    node_add(call, callee);
    expect(p, TOK_LPAREN, "'('");
    while (!check(p, TOK_RPAREN)) {
        node_add(call, expression(p));
        if (!match(p, TOK_COMMA)) break;
    }
    expect(p, TOK_RPAREN, "')'");
    return call;
}

static Node *parse_postfix(Parser *p) {
    Node *e = parse_primary(p);
    for (;;) {
        const Token *t = peek(p);
        if (t->kind == TOK_LPAREN) { e = parse_call_args(p, e); continue; }
        if (t->kind == TOK_LBRACKET) {
            p->pos++;
            Node *idx = node_new(ND_INDEX, t->line);
            node_add(idx, e);
            node_add(idx, expression(p));
            expect(p, TOK_RBRACKET, "']'");
            e = idx;
            continue;
        }
        if (t->kind == TOK_DOT) {
            p->pos++;
            Node *m = node_new(ND_MEMBER, t->line);
            node_add(m, e);
            node_add(m, expect_ident(p));
            e = m;
            continue;
        }
        break;
    }
    return e;
}

static Node *parse_unary(Parser *p) {
    const Token *t = peek(p);
    if (t->kind == TOK_BANG || t->kind == TOK_MINUS) {
        p->pos++;
        Node *n = node_new(ND_UNARY, t->line);
        n->str = t->kind == TOK_BANG ? "!" : "-";
        node_add(n, parse_unary(p));
        return n;
    }
    return parse_postfix(p);
}

static int bin_prec(TokKind k) {
    switch (k) {
        case TOK_OROR:   return 1;
        case TOK_ANDAND: return 2;
        case TOK_EQ: case TOK_NEQ: return 3;
        case TOK_LT: case TOK_LE: case TOK_GT: case TOK_GE: return 4;
        case TOK_PLUS: case TOK_MINUS: return 5;
        case TOK_STAR: case TOK_SLASH: case TOK_PERCENT: return 6;
        default: return 0;
    }
}

static const char *op_text(TokKind k) {
    switch (k) {
        case TOK_EQ:      return "==";
        case TOK_NEQ:     return "!=";
        case TOK_LT:      return "<";
        case TOK_LE:      return "<=";
        case TOK_GT:      return ">";
        case TOK_GE:      return ">=";
        case TOK_PLUS:    return "+";
        case TOK_MINUS:   return "-";
        case TOK_STAR:    return "*";
        case TOK_SLASH:   return "/";
        case TOK_PERCENT: return "%";
        case TOK_ANDAND:  return "&&";
        case TOK_OROR:    return "||";
        default:          return "?";
    }
}

static Node *expression(Parser *p) {
    Node *lhs = parse_unary(p);
    for (;;) {
        int prec = bin_prec(peek(p)->kind);
        if (prec == 0) break;
        const Token *op = advance(p);
        Node *rhs = parse_unary(p);
        Node *n = node_new(op->kind == TOK_ANDAND ? ND_AND :
                           op->kind == TOK_OROR ? ND_OR : ND_BINARY, op->line);
        n->str = (char *)op_text(op->kind);
        node_add(n, lhs);
        node_add(n, rhs);
        lhs = n;
    }
    return lhs;
}

Node *declaration(Parser *p) {
    if (match(p, TOK_LET)) {
        Node *n = node_new(ND_LET, prev_line(p));
        Node *name = expect_ident(p);
        n->str = name->str;
        expect(p, TOK_ASSIGN, "'='");
        node_add(n, expression(p));
        match(p, TOK_SEMI);
        return n;
    }

    if (match(p, TOK_FN)) {
        Node *fn = node_new(ND_FN, prev_line(p));
        Node *name = expect_ident(p);
        fn->str = name->str;
        return parse_fn_body(p, fn);
    }

    if (match(p, TOK_IF)) {
        Node *n = node_new(ND_IF, prev_line(p));
        expect(p, TOK_LPAREN, "'('");
        node_add(n, expression(p));
        expect(p, TOK_RPAREN, "')'");
        node_add(n, parse_block(p));
        if (match(p, TOK_ELSE)) {
            if (check(p, TOK_IF)) node_add(n, declaration(p));
            else node_add(n, parse_block(p));
        }
        return n;
    }

    if (match(p, TOK_WHILE)) {
        Node *n = node_new(ND_WHILE, prev_line(p));
        expect(p, TOK_LPAREN, "'('");
        node_add(n, expression(p));
        expect(p, TOK_RPAREN, "')'");
        node_add(n, parse_block(p));
        return n;
    }

    if (match(p, TOK_FOR)) {
        Node *n = node_new(ND_FOR, prev_line(p));
        expect(p, TOK_LPAREN, "'('");
        node_add(n, declaration(p));
        node_add(n, expression(p));
        expect(p, TOK_SEMI, "';'");
        node_add(n, expression(p));
        expect(p, TOK_RPAREN, "')'");
        node_add(n, parse_block(p));
        return n;
    }

    if (match(p, TOK_RETURN)) {
        Node *n = node_new(ND_RETURN, prev_line(p));
        if (!check(p, TOK_SEMI) && !check(p, TOK_RBRACE))
            node_add(n, expression(p));
        match(p, TOK_SEMI);
        return n;
    }

    if (check(p, TOK_LBRACE)) return parse_block(p);

    Node *target = expression(p);
    if (check(p, TOK_ASSIGN)) {
        p->pos++;
        Node *n = node_new(ND_ASSIGN, target->line);
        node_add(n, target);
        node_add(n, expression(p));
        match(p, TOK_SEMI);
        return n;
    }
    Node *stmt = node_new(ND_BLOCK, target->line);
    node_add(stmt, target);
    match(p, TOK_SEMI);
    return stmt;
}

static Node *parse_program(Parser *p) {
    Node *prog = node_new(ND_BLOCK, 1);
    while (!check(p, TOK_EOF))
        node_add(prog, declaration(p));
    return prog;
}

Node *parse_tokens(const TokenList *tl) {
    Parser p = { tl->toks, 0 };
    return parse_program(&p);
}
