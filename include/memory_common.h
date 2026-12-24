#ifndef WANSI_CORE_MEMORY_COMMON_H
#define WANSI_CORE_MEMORY_COMMON_H

#include <sanitizer/asan_interface.h>
#include <stdalign.h>
#include <stddef.h>

#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define ASAN_ENABLED 1
#endif
#endif

#if !defined(ASAN_ENABLED) && defined(__SANITIZE_ADDRESS__)
#define ASAN_ENABLED 1
#endif

#if !defined(ASAN_ENABLED)
#define ASAN_ENABLED 0
#endif

static const size_t max_align = alignof(max_align_t);
static const size_t poison_size = ASAN_ENABLED ? max_align : 0;

size_t align_up(size_t x);
size_t effective_align(size_t n);
void memory_poison(void *addr, size_t size);
void memory_unpoison(void *addr, size_t size);

#endif // WANSI_CORE_MEMORY_COMMON_H
