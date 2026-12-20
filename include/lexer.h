#ifndef WANSI_CORE_LEXER_H
#define WANSI_CORE_LEXER_H

#include "stdint.h"

#define TOKENS(X)                                                                                  \
    X(ERROR)                                                                                       \
    X(NUM)                                                                                         \
    X(IDENT)                                                                                       \
    X(PLUS)                                                                                        \
    X(MINUS)                                                                                       \
    X(STAR)                                                                                        \
    X(SLASH)                                                                                       \
    X(CARET)                                                                                       \
    X(LPAREN)                                                                                      \
    X(RPAREN)                                                                                      \
    X(WHITESPACE)                                                                                  \
    X(EOF)

enum TokenKind {
#define X(x) TOK_##x,
    TOKENS(X)
#undef X
        TOK_COUNT
};

typedef struct Token {
    enum TokenKind kind;
    size_t pos;
    size_t len;
} Token;

const char *token_kind_str(enum TokenKind k);
const char *token_repr_str(Token t);

typedef struct Lexer Lexer;

// TODO: Pass in an allocator struct of funcs.
Lexer *lexer_make(const char *src);
void lexer_free(Lexer *l);
Token lexer_next(Lexer *l);

#endif // WANSI_CORE_LEXER_H
