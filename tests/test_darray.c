#include "arena.h"
#include "darray.h"
#include "testing_common.h"
#include "utest.h"

// UTEST(darray, push) {
//     register_asan_reporting();
//     Arena *a = arena_make(1000);
//     EXPECT_NOT_NULL(a);
//
//     int *arr = darray_make(a, sizeof(int), 0);
//     EXPECT_EQ(da_cap(arr), 2);
//     EXPECT_EQ(da_len(arr), 0);
//     EXPECT_NOT_NULL(arr);
//     EXPECT_NO_VIOLATION();
//
//     arr[0] = 1;
//     EXPECT_VIOLATION();
//
//     int val = 0;
//
//     int *old_arr = arr;
//     val++;
//     arr = da_push(a, arr, &val);
//     EXPECT_EQ(da_cap(arr), 2);
//     EXPECT_EQ(da_len(arr), 1);
//     EXPECT_EQ(arr, old_arr);
//
//     old_arr = arr;
//     val++;
//     arr = da_push(a, arr, &val);
//     EXPECT_EQ(da_cap(arr), 2);
//     EXPECT_EQ(da_len(arr), 2);
//     EXPECT_EQ(arr, old_arr);
//
//     old_arr = arr;
//     val++;
//     arr = da_push(a, arr, &val);
//     EXPECT_EQ(da_cap(arr), 4);
//     EXPECT_EQ(da_len(arr), 3);
//     EXPECT_EQ(arr, old_arr);
//
//     old_arr = arr;
//     val++;
//     arr = da_push(a, arr, &val);
//     EXPECT_EQ(da_cap(arr), 4);
//     EXPECT_EQ(da_len(arr), 4);
//     EXPECT_EQ(arr, old_arr);
//
//     EXPECT_NOT_NULL(amalloc(a, 1));
//
//     old_arr = arr;
//     val++;
//     arr = da_push(a, arr, &val);
//     EXPECT_EQ(da_cap(arr), 8);
//     EXPECT_EQ(da_len(arr), 5);
//     EXPECT_NE(arr, old_arr);
//     EXPECT_NOT_NULL(arr);
//
//     EXPECT_EQ(arr[0], 1);
//     EXPECT_EQ(arr[1], 2);
//     EXPECT_EQ(arr[2], 3);
//     EXPECT_EQ(arr[3], 4);
//     EXPECT_EQ(arr[4], 5);
//     EXPECT_NO_VIOLATION();
//
//     EXPECT_NE(arr[5], 0);
//     EXPECT_VIOLATION();
// }
//
// UTEST(darray, remove) {
//     register_asan_reporting();
//     Arena *a = arena_make(1000);
//     EXPECT_NOT_NULL(a);
//
//     int *arr = darray_make(a, sizeof(int), 10);
//     EXPECT_NOT_NULL(arr);
//
//     int val = 0;
//     arr = da_push(a, arr, &val);
//     val++;
//     arr = da_push(a, arr, &val);
//     val++;
//     arr = da_push(a, arr, &val);
//     val++;
//     arr = da_push(a, arr, &val);
//
//     EXPECT_EQ(arr[0], 0);
//     ASSERT_TRUE(da_remove(arr, 0, NULL));
//     EXPECT_EQ(arr[0], 1);
//     ASSERT_TRUE(da_remove(arr, 1, NULL));
//     EXPECT_EQ(arr[1], 3);
//     ASSERT_FALSE(da_remove(arr, 2, NULL));
//
//     EXPECT_EQ(da_cap(arr), 10);
//     size_t current_offset = arena_offset(a);
//     da_shrinkwrap(a, arr);
//     EXPECT_EQ(da_cap(arr), 2);
//     EXPECT_EQ(arena_offset(a), current_offset - sizeof(int) * 8);
//     EXPECT_REGION_POISONED(&arr[2], sizeof(int) * 8);
//
//     EXPECT_NO_VIOLATION();
// }
