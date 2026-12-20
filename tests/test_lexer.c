#include "lexer.h"
#include "stdio.h"
#include "utest.h"

typedef struct {
    const char *expr;
    const Token *expected;
} LexerCase;

const Token case0[] = {{TOK_NUM, 0, 1}, {TOK_EOF, 1, 0}};
const Token case1[] = {{TOK_NUM, 0, 3}, {TOK_EOF, 3, 0}};
const Token case2[] = {{TOK_IDENT, 0, 1}, {TOK_EOF, 1, 0}};
const Token case3[] = {{TOK_IDENT, 0, 3}, {TOK_EOF, 3, 0}};
const Token case4[] = {{TOK_NUM, 0, 1}, {TOK_PLUS, 1, 1}, {TOK_NUM, 2, 1}, {TOK_EOF, 3, 0}};
const Token case5[] = {{TOK_NUM, 0, 1}, {TOK_SLASH, 1, 1}, {TOK_IDENT, 2, 1}, {TOK_EOF, 3, 0}};
const Token case6[] = {{TOK_NUM, 0, 1}, {TOK_IDENT, 1, 1}, {TOK_EOF, 2, 0}};
const Token case7[] = {{TOK_IDENT, 0, 1},      {TOK_WHITESPACE, 1, 1}, {TOK_IDENT, 2, 1},
                       {TOK_WHITESPACE, 3, 4}, {TOK_IDENT, 7, 2},      {TOK_WHITESPACE, 9, 2},
                       {TOK_EOF, 11, 0}};
const Token case8[] = {{TOK_IDENT, 0, 1}, {TOK_STAR, 1, 1},  {TOK_IDENT, 2, 3}, {TOK_LPAREN, 5, 1},
                       {TOK_IDENT, 6, 1}, {TOK_SLASH, 7, 1}, {TOK_NUM, 8, 1},   {TOK_RPAREN, 9, 1},
                       {TOK_PLUS, 10, 1}, {TOK_NUM, 11, 1},  {TOK_EOF, 12, 0}};
const Token case9[] = {{TOK_IDENT, 0, 3}, {TOK_NUM, 3, 1},  {TOK_ERROR, 4, 1},
                       {TOK_ERROR, 5, 1}, {TOK_PLUS, 6, 1}, {TOK_EOF, 7, 0}};

const LexerCase cases[] = {
    {"1", case0},       {"123", case1},         {"x", case2},
    {"aBc", case3},     {"2+3", case4},         {"5/X", case5},
    {"5x", case6},      {"a b    cd  ", case7}, {"a*sin(Y/2)+9", case8},
    {"qwr6@$+", case9}, {NULL, NULL},
};

UTEST(lexer, basic) {
    for (size_t caseN = 0; cases[caseN].expr != NULL; caseN++) {
        Lexer *l = lexer_make(cases[caseN].expr);
        EXPECT_TRUE(l != NULL);

        for (size_t tokenN = 0;; tokenN++) {
            char msg[256];
            snprintf(msg, sizeof(msg), "case #%lu: '%s'; token #%lu", caseN, cases[caseN].expr,
                     tokenN);

            Token want = cases[caseN].expected[tokenN];
            Token got = lexer_next(l);

            // We want both sides to end at the same time.
            EXPECT_FALSE_MSG((want.kind == TOK_EOF ^ got.kind == TOK_EOF), msg);
            EXPECT_STREQ_MSG(token_kind_str(want.kind), token_kind_str(got.kind), msg);
            EXPECT_EQ_MSG(want.pos, got.pos, msg);
            EXPECT_EQ_MSG(want.len, got.len, msg);

            // Lexer always returns EOF when there is no more input, but our cases does not.
            if (want.kind == TOK_EOF) {
                break;
            };
        }

        lexer_free(l);
    }
}
