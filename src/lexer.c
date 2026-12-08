#include "obsidian.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

static TokenList TL;

static void tl_push(Token t) {
    if (TL.n == TL.cap) {
        TL.cap = TL.cap ? TL.cap * 2 : 64;
        TL.toks = (Token *)realloc(TL.toks, sizeof(Token) * (size_t)TL.cap);
    }
    TL.toks[TL.n++] = t;
}

static char *dupn(const char *s, size_t n) {
    char *d = (char *)malloc(n + 1);
    memcpy(d, s, n);
    d[n] = 0;
    return d;
}

static int is_kw(const char *s, const char *kw) { return strcmp(s, kw) == 0; }

#define EMIT2(k) do { Token t; memset(&t, 0, sizeof t); t.kind = (k); t.text = NULL; t.line = line; tl_push(t); } while (0)

TokenList lex_source(const char *src) {
    TL.n = TL.cap = 0;
    TL.toks = NULL;
    const char *p = src;
    int line = 1;

    while (*p) {
        if (*p == '\n') { line++; p++; continue; }
        if (*p == ' ' || *p == '\t' || *p == '\r') { p++; continue; }
        if (*p == '/' && p[1] == '/') { while (*p && *p != '\n') p++; continue; }
        if (*p == '/' && p[1] == '*') {
            p += 2;
            while (*p && !(p[0] == '*' && p[1] == '/')) { if (*p == '\n') line++; p++; }
            if (*p) p += 2;
            continue;
        }

        if (isdigit((unsigned char)*p) || (*p == '.' && isdigit((unsigned char)p[1]))) {
            const char *start = p;
            int isf = 0;
            while (isdigit((unsigned char)*p)) p++;
            if (*p == '.' && isdigit((unsigned char)p[1])) { isf = 1; p++; while (isdigit((unsigned char)*p)) p++; }
            Token t;
            memset(&t, 0, sizeof t);
            t.kind = isf ? TOK_FLOAT : TOK_INT;
            t.text = dupn(start, (size_t)(p - start));
            t.line = line;
            if (isf) t.fnum = strtod(t.text, NULL);
            else t.inum = strtoll(t.text, NULL, 10);
            tl_push(t);
            continue;
        }

        if (isalpha((unsigned char)*p) || *p == '_') {
            const char *start = p;
            while (isalnum((unsigned char)*p) || *p == '_') p++;
            char *word = dupn(start, (size_t)(p - start));
            Token t;
            memset(&t, 0, sizeof t);
            t.text = word;
            t.line = line;
            if      (is_kw(word, "let"))    t.kind = TOK_LET;
            else if (is_kw(word, "fn"))     t.kind = TOK_FN;
            else if (is_kw(word, "if"))     t.kind = TOK_IF;
            else if (is_kw(word, "else"))   t.kind = TOK_ELSE;
            else if (is_kw(word, "while"))  t.kind = TOK_WHILE;
            else if (is_kw(word, "for"))    t.kind = TOK_FOR;
            else if (is_kw(word, "return")) t.kind = TOK_RETURN;
            else if (is_kw(word, "true"))   t.kind = TOK_TRUE;
            else if (is_kw(word, "false"))  t.kind = TOK_FALSE;
            else if (is_kw(word, "nil"))    t.kind = TOK_NIL;
            else if (is_kw(word, "and"))    t.kind = TOK_ANDAND;
            else if (is_kw(word, "or"))     t.kind = TOK_OROR;
            else if (is_kw(word, "not"))    t.kind = TOK_BANG;
            else t.kind = TOK_IDENT;
            tl_push(t);
            continue;
        }

        if (*p == '"') {
            p++;
            const char *start = p;
            while (*p && *p != '"') {
                if (*p == '\\' && p[1]) p++;
                if (*p == '\n') line++;
                p++;
            }
            if (*p != '"') {
                fprintf(stderr, "obsidian: linha %d: string nao fechada\n", line);
                exit(1);
            }
            size_t len = (size_t)(p - start);
            char *buf = (char *)malloc(len + 1);
            size_t j = 0;
            for (size_t k = 0; k < len; k++) {
                char c = start[k];
                if (c == '\\' && k + 1 < len) {
                    k++;
                    switch (start[k]) {
                        case 'n': buf[j++] = '\n'; break;
                        case 't': buf[j++] = '\t'; break;
                        case 'r': buf[j++] = '\r'; break;
                        default:  buf[j++] = start[k];
                    }
                } else buf[j++] = c;
            }
            buf[j] = 0;
            Token t;
            memset(&t, 0, sizeof t);
            t.kind = TOK_STR;
            t.text = buf;
            t.line = line;
            tl_push(t);
            p++;
            continue;
        }

        if (*p == '-' && p[1] == '>') { EMIT2(TOK_ARROW); p += 2; continue; }
        if (*p == '=' && p[1] == '=') { EMIT2(TOK_EQ); p += 2; continue; }
        if (*p == '!' && p[1] == '=') { EMIT2(TOK_NEQ); p += 2; continue; }
        if (*p == '<' && p[1] == '=') { EMIT2(TOK_LE); p += 2; continue; }
        if (*p == '>' && p[1] == '=') { EMIT2(TOK_GE); p += 2; continue; }
        if (*p == '&' && p[1] == '&') { EMIT2(TOK_ANDAND); p += 2; continue; }
        if (*p == '|' && p[1] == '|') { EMIT2(TOK_OROR); p += 2; continue; }

        switch (*p) {
            case '(': EMIT2(TOK_LPAREN); break;
            case ')': EMIT2(TOK_RPAREN); break;
            case '{': EMIT2(TOK_LBRACE); break;
            case '}': EMIT2(TOK_RBRACE); break;
            case '[': EMIT2(TOK_LBRACKET); break;
            case ']': EMIT2(TOK_RBRACKET); break;
            case ',': EMIT2(TOK_COMMA); break;
            case ';': EMIT2(TOK_SEMI); break;
            case ':': EMIT2(TOK_COLON); break;
            case '.': EMIT2(TOK_DOT); break;
            case '+': EMIT2(TOK_PLUS); break;
            case '*': EMIT2(TOK_STAR); break;
            case '/': EMIT2(TOK_SLASH); break;
            case '%': EMIT2(TOK_PERCENT); break;
            case '=': EMIT2(TOK_ASSIGN); break;
            case '<': EMIT2(TOK_LT); break;
            case '>': EMIT2(TOK_GT); break;
            case '-': EMIT2(TOK_MINUS); break;
            case '!': EMIT2(TOK_BANG); break;
            default:
                fprintf(stderr, "obsidian: linha %d: caractere inesperado '%c'\n", line, *p);
                exit(1);
        }
        p++;
    }
    EMIT2(TOK_EOF);
    return TL;
}
