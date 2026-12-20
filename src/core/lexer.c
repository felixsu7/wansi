#include "lexer.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int is_alpha(char c);
int is_num(char c);
int is_whitespace(char c);

const char *token_kind_str(enum TokenKind k) {
    static const char *TOK_STR_REPR[TOK_COUNT] = {
#define X(x) [TOK_##x] = #x,
        TOKENS(X)
#undef X
    };

    if ((k < 0) || (k >= TOK_COUNT)) {
        return "UNKNOWN!";
    }
    return TOK_STR_REPR[k];
}

typedef struct Lexer {
    char *src;
    size_t len;
    size_t pos;
} Lexer;

Lexer *lexer_make(const char *src) {
    // TODO arenas
    Lexer *l = malloc(sizeof(Lexer));
    if (l == NULL) {
        return NULL;
    }

    l->src = strdup(src);
    l->len = strlen(src);
    l->pos = 0;

    return l;
}

void lexer_free(Lexer *l) {
    // TODO proper error handling and arenas
    free(l->src);
    free(l);
}

Token lexer_next(Lexer *l) {
    if (l->pos >= l->len) {
        return (Token){TOK_EOF, l->len, 0};
    }

    Token t = (Token){TOK_ERROR, l->pos, 0};
    size_t p = l->pos;

    // Written this way so all paths eventually lead to one end.
    if (is_alpha(l->src[p])) {
        t.kind = TOK_IDENT;
        while (is_alpha(l->src[p + t.len])) {
            t.len++;
        }
    } else if (is_num(l->src[p])) {
        t.kind = TOK_NUM;
        while (is_num(l->src[p + t.len])) {
            t.len++;
        }
    } else if (is_whitespace(l->src[p])) {
        t.kind = TOK_WHITESPACE;
        while (is_whitespace(l->src[p + t.len])) {
            t.len++;
        }
    } else {
        t.len = 1;
        switch (l->src[p]) {
        case '+':
            t.kind = TOK_PLUS;
            break;
        case '-':
            t.kind = TOK_MINUS;
            break;
        case '*':
            t.kind = TOK_STAR;
            break;
        case '/':
            t.kind = TOK_SLASH;
            break;
        case '^':
            t.kind = TOK_CARET;
            break;
        case '(':
            t.kind = TOK_LPAREN;
            break;
        case ')':
            t.kind = TOK_RPAREN;
            break;
        }
    }

    l->pos += t.len;
    return t;
}

int is_alpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int is_num(char c) {
    return c >= '0' && c <= '9';
}

int is_whitespace(char c) {
    return c == ' ' || c == '\n' || c == '\t';
}
