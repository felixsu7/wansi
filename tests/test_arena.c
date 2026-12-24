#include "arena.h"
#include "utest.h"
#include <assert.h>
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "sanitizer/asan_interface.h"

static volatile int asan_violated = 0;
static const size_t poison = alignof(max_align_t);

static void on_asan_report(const char *report) {
    (void)report;
    asan_violated = 1;
}

static int just_violated_asan(void) {
    if (asan_violated) {
        asan_violated = 0;
        return 1;
    }
    return 0;
}

#define CHECK_OFFSET() EXPECT_EQ(arena_offset(a), want_offset)

#define EXPECT_REGION_POISONED(addr, size) EXPECT_TRUE(__asan_region_is_poisoned(addr, size))
#define EXPECT_REGION_NOT_POISONED(addr, size) EXPECT_FALSE(__asan_region_is_poisoned(addr, size))
#define EXPECT_BYTE_POISONED(addr) EXPECT_TRUE(__asan_region_is_poisoned(addr, 1))
#define EXPECT_BYTE_NOT_POISONED(addr) EXPECT_FALSE(__asan_region_is_poisoned(addr, 1))
#define EXPECT_NULL(x) EXPECT_EQ(x, NULL)
#define EXPECT_NOT_NULL(x) EXPECT_NE(x, NULL)
#define EXPECT_VIOLATION() EXPECT_TRUE(just_violated_asan())
#define EXPECT_NO_VIOLATION() EXPECT_FALSE(just_violated_asan())

UTEST(arena, allocation) {
    size_t want_offset = 0;

    Arena *a = arena_make(62);
    EXPECT_EQ(arena_cap(a), align_up(63));
    CHECK_OFFSET();

    EXPECT_NULL(amalloc(a, 65));
    EXPECT_NULL(amalloc(NULL, 65));
    EXPECT_NULL(amalloc(a, 0));
    EXPECT_NULL(amalloc(NULL, 0));

    char *ptr1 = amalloc(a, sizeof(char) * 7);
    want_offset += align_up(sizeof(char) * 7) + poison;
    CHECK_OFFSET();

    memset(ptr1, 'A', 7);
    ptr1[3] = 'B';
    EXPECT_EQ(ptr1[0], 'A');
    EXPECT_EQ(ptr1[1], 'A');
    EXPECT_EQ(ptr1[3], 'B');
    EXPECT_EQ(ptr1[6], 'A');

    EXPECT_NOT_NULL(amalloc(a, sizeof(double) * 3));
    want_offset += align_up(sizeof(double) * 3) + poison;
    CHECK_OFFSET();

    arena_reset(a);
    want_offset = 0;
    CHECK_OFFSET();

    EXPECT_NOT_NULL(amalloc(a, sizeof(int) * 10));
    want_offset += align_up(sizeof(int) * 10) + poison;
    CHECK_OFFSET();

    arena_reset(a);
    want_offset = 0;
    CHECK_OFFSET();

    EXPECT_NOT_NULL(amalloc(a, 64));
    EXPECT_NULL(amalloc(a, 1));

    arena_free(a);
    EXPECT_NO_VIOLATION();
}

UTEST(arena, poisoning) {
    __asan_set_error_report_callback(on_asan_report);
    size_t want_offset = 0;

    Arena *a = arena_make(128);
    uint8_t *data_start = amalloc(a, 1);
    want_offset += alignof(max_align_t) + poison;
    CHECK_OFFSET();

    *data_start = 1;
    // Actual effective allocation was max_align, not 1, so we didn't violated anything, yet.
    EXPECT_NO_VIOLATION();

    data_start[align_up(1)] = 112;
    EXPECT_VIOLATION();
    EXPECT_NO_VIOLATION();
    EXPECT_EQ(data_start[align_up(1)], 112);
    EXPECT_VIOLATION();
    arena_reset(a);
    want_offset = 0;

    EXPECT_NOT_NULL(amalloc(a, 128));
    memset(data_start, 1, 128);
    EXPECT_NO_VIOLATION();
    memset(data_start, 1, 129);
    EXPECT_VIOLATION();
    // Turns out, ASan will not trigger on repeated violations from anything.
    memset(data_start, 1, 129);
    EXPECT_NO_VIOLATION();
    arena_free(a);
    data_start[0] = 1;
    EXPECT_VIOLATION();

    a = arena_make(128);
    data_start = amalloc(a, 1);
    EXPECT_NOT_NULL(data_start);
    arena_reset(a);
    want_offset = 0;
    CHECK_OFFSET();

    EXPECT_NOT_NULL(amalloc(a, 64));
    EXPECT_FALSE(__asan_region_is_poisoned(data_start + want_offset, 64));
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + want_offset, 65));
    want_offset += 64 + poison;
    CHECK_OFFSET();
    EXPECT_NOT_NULL(amalloc(a, 32));
    EXPECT_FALSE(__asan_region_is_poisoned(data_start + want_offset, 32));
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + want_offset, 33));
    want_offset += 32 + poison;
    CHECK_OFFSET();
    EXPECT_NO_VIOLATION();

    // ??? what
    // TODO: uncomment and make them pass.
    memset(data_start, 4, 65);
    EXPECT_EQ(*(data_start + 63), 4);
    EXPECT_FALSE(__asan_region_is_poisoned(data_start + 63, 1));
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + 64, 1));
    // EXPECT_VIOLATION();
    EXPECT_EQ(*(data_start + 64), 4);
    EXPECT_VIOLATION();

    memset(data_start, 1, 129);
    EXPECT_TRUE(__asan_region_is_poisoned(data_start, 128));
    // EXPECT_VIOLATION();
    just_violated_asan();

    data_start[64] = 1;
    EXPECT_VIOLATION();
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + 64, 1));
    data_start[63] = 1;
    EXPECT_NO_VIOLATION();
    EXPECT_FALSE(__asan_region_is_poisoned(data_start + 63, 1));
    data_start[128] = 1;
    EXPECT_VIOLATION();
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + 128, 1));
}

UTEST(arena, aexpand) {
    size_t want_offset = 0;
    Arena *a = arena_make(512);
    char *ptr1 = amalloc(a, 32);

    memset(ptr1, 42, 32);
    EXPECT_TRUE(__asan_region_is_poisoned(ptr1 + 32, 1));
    want_offset += 32 + poison;
    CHECK_OFFSET();

    char *ptr2 = aexpand(a, ptr1, 32, 48);
    EXPECT_EQ(ptr1, ptr2);
    memset(ptr2 + 32, 24, 48 - 32);
    EXPECT_FALSE(__asan_region_is_poisoned(ptr1 + 32, 1));
    EXPECT_FALSE(__asan_region_is_poisoned(ptr1 + 47, 1));
    EXPECT_TRUE(__asan_region_is_poisoned(ptr1 + 48, 1));
    want_offset += 16;
    CHECK_OFFSET();
    EXPECT_EQ(ptr1, aexpand(a, ptr1, 48, 64));
    EXPECT_EQ(ptr1, aexpand(a, ptr1, 64, 80));
    EXPECT_EQ(ptr1, aexpand(a, ptr1, 80, 96));
    want_offset += 48;
    CHECK_OFFSET();
    EXPECT_TRUE(__asan_region_is_poisoned(ptr1 + 96, 1));

    EXPECT_NOT_NULL(amalloc(a, 1));
    want_offset += align_up(1) + poison;
    CHECK_OFFSET();

    char *ptr3 = aexpand(a, ptr1, 96, 128);
    EXPECT_NE(ptr1, ptr3);
    EXPECT_TRUE(__asan_region_is_poisoned(ptr1, 96));
    want_offset += 128 + poison;
    CHECK_OFFSET();
    char *ptr4 = aexpand(a, ptr3, 128, 160);
    EXPECT_EQ(ptr3, ptr4);
    want_offset += 32;
    CHECK_OFFSET();
    EXPECT_NO_VIOLATION();

    EXPECT_MEMEQ(ptr1, ptr3, 48);
    EXPECT_VIOLATION();
}
