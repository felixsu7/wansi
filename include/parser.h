#ifndef WANSI_CORE_PARSER_H
#define WANSI_CORE_PARSER_H

#include "lexer.h"
#include <stdint.h>
#define NODES(X)                                                                                   \
    X(ERROR)                                                                                       \
    X(NUM)                                                                                         \
    X(VARIABLE)                                                                                    \
    X(BINARY_OP)                                                                                   \
    X(FUNCTION_CALL)                                                                               \
    X(EXPRESSION)

enum NodeKind {
#define X(x) NODE_##x,
    NODES(X)
#undef X
        NODE_COUNT,
};

#define BINOPS(X)                                                                                  \
    X(ADD)                                                                                         \
    X(SUB)                                                                                         \
    X(MUL)                                                                                         \
    X(DIV)                                                                                         \
    X(EXP)

enum BinOp {
#define X(x) BINOP_##x,
    BINOPS(X)
#undef X
        BINOP_COUUT,
};

typedef struct Node Node;

struct Node {
    enum NodeKind kind;
    union {
        int64_t num;
        // This makes it so that identifiers are stored here than being a
        // char*. Might fire back though.
        uint64_t ident_id;
        enum BinOp op;
        uint64_t func_id;
        char *error_msg;
    } as;
    Node *children;
};

Node *node_make(void);

typedef struct Parser Parser;

Parser *parser_make(void);
void *parser_free(void);
Node *parser_build(Lexer *l);

#endif // WANSI_CORE_PARSER_H
