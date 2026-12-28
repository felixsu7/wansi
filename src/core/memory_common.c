#include "memory_common.h"
#include <stdalign.h>
#include <stddef.h>

#ifdef ASAN_ENABLED
#include <sanitizer/asan_interface.h>
#endif /* ifdef ASAN_ENABLED */

static const size_t max_align = alignof(max_align_t);

size_t align_up(size_t x) {
    if (x % max_align != 0) {
        x += max_align - (x % max_align);
    }
    return x;
}

size_t effective_align(size_t n) {
    size_t current_align = 1;
    while (current_align < max_align && n > current_align) {
        current_align *= 2;
    }
    return current_align;
}

void memory_poison(void *addr, size_t size) {
#ifdef ASAN_ENABLED
    ASAN_POISON_MEMORY_REGION(addr, size);
#else
    (void)0;
#endif /* ifdef ASAN_ENABLED */
}
void memory_unpoison(void *addr, size_t size) {
#ifdef ASAN_ENABLED
    ASAN_UNPOISON_MEMORY_REGION(addr, size);
#else
    (void)0;
#endif /* ifdef ASAN_ENABLED */
}
