#ifndef WANSI_CORE_MEMORY_COMMON_H
#define WANSI_CORE_MEMORY_COMMON_H

#include <stdalign.h>
#include <stddef.h>

// Clang
#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define ASAN_ENABLED 1
#endif
#endif

// GCC
#if !defined(ASAN_ENABLED) && defined(__SANITIZE_ADDRESS__)
#define ASAN_ENABLED 1
#endif

#if !defined(ASAN_ENABLED)
#define ASAN_ENABLED 0
#endif

static const size_t max_align = alignof(max_align_t);
static const size_t poison_size = ASAN_ENABLED ? max_align : 0;

// Returns a value that is "aligned to the system's memory" of at least size.
size_t align_up(size_t size);
// Returns a power of two of at least size if under max_align and a multiple of max_align
// otherwise.
size_t effective_align(size_t size);

// NOP without Asan.
void memory_poison(void *addr, size_t size);
// NOP without Asan.
void memory_unpoison(void *addr, size_t size);

#endif /* ifndef WANSI_CORE_MEMORY_COMMON_H */
