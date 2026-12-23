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

#define CHECK_OFFSET EXPECT_EQ(arena_offset(a), want_offset)

UTEST(arena, allocation) {
    size_t want_offset = 0;

    Arena *a = arena_make(62);
    EXPECT_EQ(arena_cap(a), align_up(63));
    CHECK_OFFSET;

    EXPECT_EQ(amalloc(a, 65), NULL);
    EXPECT_EQ(amalloc(NULL, 65), NULL);
    EXPECT_EQ(amalloc(a, 0), NULL);
    EXPECT_EQ(amalloc(NULL, 0), NULL);

    char *ptr1 = amalloc(a, sizeof(char) * 7);
    want_offset += align_up(sizeof(char) * 7) + poison;
    CHECK_OFFSET;

    memset(ptr1, 'A', 7);
    ptr1[3] = 'B';
    EXPECT_EQ(ptr1[0], 'A');
    EXPECT_EQ(ptr1[1], 'A');
    EXPECT_EQ(ptr1[3], 'B');
    EXPECT_EQ(ptr1[6], 'A');

    EXPECT_NE(amalloc(a, sizeof(double) * 3), NULL);
    want_offset += align_up(sizeof(double) * 3) + poison;
    CHECK_OFFSET;

    arena_reset(a);
    want_offset = 0;
    CHECK_OFFSET;

    EXPECT_NE(amalloc(a, sizeof(int) * 10), NULL);
    want_offset += align_up(sizeof(int) * 10) + poison;
    CHECK_OFFSET;

    arena_reset(a);
    want_offset = 0;
    CHECK_OFFSET;

    EXPECT_NE(amalloc(a, 64), NULL);
    EXPECT_EQ(amalloc(a, 1), NULL);

    arena_free(a);
}

UTEST(arena, poisoning) {
    __asan_set_error_report_callback(on_asan_report);
    size_t want_offset = 0;

    Arena *a = arena_make(128);
    uint8_t *data_start = amalloc(a, 1);
    want_offset = alignof(max_align_t) + poison;
    CHECK_OFFSET;

    *data_start = 1;
    // Actual effective allocation was max_align, not 1, so we didn't violated anything, yet.
    EXPECT_FALSE(just_violated_asan());

    data_start[align_up(1)] = 112;
    EXPECT_TRUE(just_violated_asan());
    EXPECT_FALSE(just_violated_asan());
    EXPECT_EQ(data_start[align_up(1)], 112);
    EXPECT_EQ(*(data_start - 1), *(data_start - 1));
    EXPECT_TRUE(just_violated_asan());
    arena_reset(a);
    want_offset = 0;

    EXPECT_NE(amalloc(a, 128), NULL);
    memset(data_start, 1, 128);
    EXPECT_FALSE(just_violated_asan());
    memset(data_start, 1, 129);
    EXPECT_TRUE(just_violated_asan());
    // Turns out, ASan will not trigger on repeated violations from anything.
    memset(data_start, 1, 129);
    EXPECT_FALSE(just_violated_asan());
    arena_free(a);
    data_start[0] = 1;
    EXPECT_TRUE(just_violated_asan());

    a = arena_make(128);
    data_start = amalloc(a, 1);
    EXPECT_NE(data_start, NULL);
    arena_reset(a);
    want_offset = 0;
    CHECK_OFFSET;

    EXPECT_NE(amalloc(a, 64), NULL);
    EXPECT_FALSE(__asan_region_is_poisoned(data_start + want_offset, 64));
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + want_offset, 65));
    want_offset += 64 + poison;
    CHECK_OFFSET;
    EXPECT_NE(amalloc(a, 32), NULL);
    EXPECT_FALSE(__asan_region_is_poisoned(data_start + want_offset, 32));
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + want_offset, 33));
    want_offset += 32 + poison;
    CHECK_OFFSET;
    EXPECT_FALSE(just_violated_asan());

    // ??? what
    // TODO: uncomment and make them pass.
    memset(data_start, 4, 65);
    EXPECT_EQ(*(data_start + 63), 4);
    EXPECT_FALSE(__asan_region_is_poisoned(data_start + 63, 1));
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + 64, 1));
    // EXPECT_TRUE(just_violated_asan());
    EXPECT_EQ(*(data_start + 64), 4);
    EXPECT_TRUE(just_violated_asan());

    memset(data_start, 1, 129);
    EXPECT_TRUE(__asan_region_is_poisoned(data_start, 128));
    // EXPECT_TRUE(just_violated_asan());
    just_violated_asan();

    data_start[64] = 1;
    EXPECT_TRUE(just_violated_asan());
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + 64, 1));
    data_start[63] = 1;
    EXPECT_FALSE(just_violated_asan());
    EXPECT_FALSE(__asan_region_is_poisoned(data_start + 63, 1));
    data_start[128] = 1;
    EXPECT_TRUE(just_violated_asan());
    EXPECT_TRUE(__asan_region_is_poisoned(data_start + 128, 1));
}
