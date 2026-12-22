#include "arena.h"
#include "utest.h"
#include <assert.h>
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>

UTEST(arena, basic) {
    Arena *a = arena_make(63);
    EXPECT_EQ(arena_offset(a), 0);
    EXPECT_EQ(arena_cap(a), aligned(63));

    char *b0 = amalloc(a, sizeof(char) * 7);
    EXPECT_EQ(arena_offset(a), aligned(7));

    memset(b0, 'A', 7);
    b0[3] = 'B';
    EXPECT_EQ(b0[0], 'A');
    EXPECT_EQ(b0[1], 'A');
    EXPECT_EQ(b0[3], 'B');
    EXPECT_EQ(b0[6], 'A');

    double *b1 = amalloc(a, sizeof(double) * 3);
    EXPECT_EQ(arena_offset(a), aligned(16 + sizeof(double) * 3));
    b1[0] = 3.14;
    b1[1] = 1.72;
    b1[2] = 6.7;

    arena_reset(a);
    EXPECT_EQ(arena_offset(a), 0);
    int *b2 = amalloc(a, sizeof(int) * 20);
    EXPECT_EQ(b2, NULL);
    int *b3 = amalloc(a, sizeof(int) * 10);
    EXPECT_EQ(arena_offset(a), aligned(sizeof(int) * 10));
    EXPECT_NE(b3, NULL);

    arena_free(a);
}
