#include "arena.h"
#include "memory_common.h"
#include "testing_common.h"
#include "utest.h"
#include <assert.h>
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "sanitizer/asan_interface.h"

UTEST(arena, allocation) {
    register_asan_reporting();
    Arena *a = arena_make(62);
    EXPECT_NOT_NULL(a);
    EXPECT_EQ(arena_cap(a), align_up(63));
    EXPECT_EQ(arena_len(a), 0);
    EXPECT_NULL(aalloc(a, 65));

    char *ptr1 = aalloc(a, sizeof(char) * 7);
    EXPECT_EQ(arena_len(a), align_up(sizeof(char) * 7));

    memset(ptr1, 42, 7);
    ptr1[3] = 24;
    EXPECT_EQ(ptr1[0], 42);
    EXPECT_EQ(ptr1[1], 42);
    EXPECT_EQ(ptr1[3], 24);
    EXPECT_EQ(ptr1[6], 42);

    EXPECT_NOT_NULL(aalloc(a, sizeof(double) * 3));
    EXPECT_EQ(arena_len(a),
              align_up(sizeof(char) * 7) + poison_size + align_up(sizeof(double) * 3));

    arena_reset(a);
    EXPECT_EQ(arena_len(a), 0);

    EXPECT_NOT_NULL(aalloc(a, sizeof(int) * 10));
    EXPECT_EQ(arena_len(a), align_up(sizeof(int) * 10));

    arena_reset(a);

    EXPECT_NOT_NULL(aalloc(a, 1));
    EXPECT_EQ(arena_len(a), align_up(1));

    arena_reset(a);

    EXPECT_NOT_NULL(aalloc(a, 64));
    EXPECT_NULL(aalloc(a, 1));

    arena_free(a);
    EXPECT_NO_VIOLATION();
}

UTEST(arena, poisoning) {
    register_asan_reporting();

    Arena *a = arena_make(128);
    unsigned char *data_start = aalloc(a, 1);

    // Actual effective allocation was max_align, not 1, so we didn't violated anything, yet.
    memset(data_start, 1, 2);
    EXPECT_NO_VIOLATION();

    data_start[align_up(1)] = 42;
    EXPECT_VIOLATION();
    EXPECT_EQ(data_start[align_up(1)], 42);
    EXPECT_VIOLATION();
    arena_reset(a);

    EXPECT_NOT_NULL(aalloc(a, 128));
    memset(data_start, 1, 128);
    EXPECT_NO_VIOLATION();
    memset(data_start, 1, 129);
    EXPECT_VIOLATION();

    // Side note: turns out, ASan will not trigger on repeated violations from anything.
    memset(data_start, 1, 129);
    EXPECT_NO_VIOLATION();
    arena_free(a);

    data_start[0] = 1;
    EXPECT_VIOLATION();

    a = arena_make(128);
    data_start = aalloc(a, 1);
    EXPECT_NOT_NULL(data_start);
    arena_reset(a);

    EXPECT_NOT_NULL(aalloc(a, 64));
    EXPECT_FALSE(__asan_region_is_poisoned(data_start, 64));
    EXPECT_TRUE(__asan_region_is_poisoned(data_start, 65));

    EXPECT_NOT_NULL(aalloc(a, 32));
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + 64, poison_size));
    EXPECT_FALSE(__asan_region_is_poisoned(data_start + 64 + poison_size, 32));
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + 64 + poison_size, 33));
    EXPECT_NO_VIOLATION();

    // ??? what
    // TODO: uncomment and make them pass.
    // memset(data_start, 4, 65);
    // EXPECT_EQ(*(data_start + 63), 4);
    // EXPECT_FALSE(__asan_region_is_poisoned(data_start + 63, 1));
    // EXPECT_TRUE(__asan_region_is_poisoned(data_start + 64, 1));
    // // EXPECT_VIOLATION();
    // EXPECT_EQ(*(data_start + 64), 4);
    // EXPECT_VIOLATION();

    data_start[64] = 1;
    EXPECT_VIOLATION();
    data_start[63] = 1;
    EXPECT_NO_VIOLATION();
    data_start[128] = 1;
    EXPECT_VIOLATION();
}

UTEST(arena, arealloc) {
    register_asan_reporting();
    Arena *a = arena_make(512);
    char *ptr1 = aalloc(a, 32);
    memset(ptr1, 6, 32);

    char *ptr2 = arealloc(a, ptr1, 32, 64);
    EXPECT_EQ(ptr1, ptr2);

    memset(ptr2 + 32, 7, 64 - 32);

    EXPECT_FALSE(__asan_region_is_poisoned(ptr1 + 32, 1));
    EXPECT_FALSE(__asan_region_is_poisoned(ptr1 + 63, 1));
    EXPECT_TRUE(__asan_region_is_poisoned(ptr1 + 64, 1));

    EXPECT_EQ(arena_len(a), 64);

    EXPECT_EQ(ptr1, arealloc(a, ptr1, 64, 72));
    EXPECT_EQ(ptr1, arealloc(a, ptr1, 72, 80));
    EXPECT_EQ(ptr1, arealloc(a, ptr1, 80, 96));
    EXPECT_EQ(arena_len(a), 96);

    EXPECT_TRUE(__asan_region_is_poisoned(ptr1 + 96, 1));

    EXPECT_NOT_NULL(aalloc(a, 1));
    EXPECT_EQ(arena_len(a), 96 + poison_size + align_up(1));

    char *ptr3 = arealloc(a, ptr1, 96, 128);
    EXPECT_NE(ptr1, ptr3);
    EXPECT_TRUE(__asan_region_is_poisoned(ptr1, 96));
    EXPECT_EQ(arena_len(a), 96 + poison_size + align_up(1) + poison_size + 128);

    char *ptr4 = arealloc(a, ptr3, 128, 160);
    EXPECT_EQ(ptr3, ptr4);
    EXPECT_EQ(arena_len(a), 96 + poison_size + align_up(1) + poison_size + 160);
    EXPECT_NO_VIOLATION();

    EXPECT_MEMEQ(ptr1, ptr3, 64);
    EXPECT_VIOLATION();
}
