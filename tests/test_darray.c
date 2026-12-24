#include "arena.h"
#include "darray.h"
#include "testing_common.h"
#include "utest.h"

UTEST(darray, push) {
    register_asan_reporting();
    Arena *a = arena_make(1000);
    EXPECT_NOT_NULL(a);

    int *arr = darray_make(a, sizeof(int), 0);
    EXPECT_EQ(da_cap(arr), 0);
    EXPECT_EQ(da_len(arr), 0);
    EXPECT_NOT_NULL(arr);
    EXPECT_NO_VIOLATION();

    arr[0] = 1;
    EXPECT_VIOLATION();

    int val = 0;

    int *old_arr = arr;
    val++;
    arr = da_push(a, arr, &val);
    EXPECT_EQ(da_cap(arr), 2);
    EXPECT_EQ(da_len(arr), 1);
    EXPECT_EQ(arr, old_arr);

    old_arr = arr;
    val++;
    arr = da_push(a, arr, &val);
    EXPECT_EQ(da_cap(arr), 2);
    EXPECT_EQ(da_len(arr), 2);
    EXPECT_EQ(arr, old_arr);

    old_arr = arr;
    val++;
    arr = da_push(a, arr, &val);
    EXPECT_EQ(da_cap(arr), 4);
    EXPECT_EQ(da_len(arr), 3);
    EXPECT_EQ(arr, old_arr);

    old_arr = arr;
    val++;
    arr = da_push(a, arr, &val);
    EXPECT_EQ(da_cap(arr), 4);
    EXPECT_EQ(da_len(arr), 4);
    EXPECT_EQ(arr, old_arr);

    EXPECT_NOT_NULL(amalloc(a, 1));

    old_arr = arr;
    val++;
    arr = da_push(a, arr, &val);
    EXPECT_EQ(da_cap(arr), 8);
    EXPECT_EQ(da_len(arr), 5);
    EXPECT_NE(arr, old_arr);
    EXPECT_NOT_NULL(arr);

    EXPECT_EQ(arr[0], 1);
    EXPECT_EQ(arr[1], 2);
    EXPECT_EQ(arr[2], 3);
    EXPECT_EQ(arr[3], 4);
    EXPECT_EQ(arr[4], 5);
    EXPECT_NO_VIOLATION();

    EXPECT_NE(arr[5], 0);
    EXPECT_VIOLATION();
}
