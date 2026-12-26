#ifndef WANSI_CORE_TESTING_COMMON_H
#define WANSI_CORE_TESTING_COMMON_H

#include <sanitizer/asan_interface.h>

void register_asan_reporting(void);
int just_violated_asan(void);

#define EXPECT_REGION_POISONED(addr, size) EXPECT_TRUE(__asan_region_is_poisoned(addr, size))
#define EXPECT_REGION_NOT_POISONED(addr, size) EXPECT_FALSE(__asan_region_is_poisoned(addr, size))
#define EXPECT_BYTE_POISONED(addr) EXPECT_TRUE(__asan_region_is_poisoned(addr, 1))
#define EXPECT_BYTE_NOT_POISONED(addr) EXPECT_FALSE(__asan_region_is_poisoned(addr, 1))
#define EXPECT_NULL(x) EXPECT_EQ(x, NULL)
#define EXPECT_NOT_NULL(x) EXPECT_NE(x, NULL)
#define EXPECT_VIOLATION() EXPECT_TRUE(just_violated_asan())
#define EXPECT_NO_VIOLATION() EXPECT_FALSE(just_violated_asan())

#endif /* ifndef WANSI_CORE_TESTING_COMMON_H */
