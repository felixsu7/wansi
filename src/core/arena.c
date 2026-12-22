#include "arena.h"
#include <assert.h>
#include <sanitizer/asan_interface.h>
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct Arena {
    size_t cap;
    size_t offset;
};
typedef struct Arena Arena;

static const size_t max_align = alignof(max_align_t);
size_t aligned(size_t x) {
    if (x % max_align != 0) {
        x += max_align - (x % max_align);
    }
    return x;
}

void memory_poison(void *addr, size_t size);
void memory_unpoison(void *addr, size_t size);
void memory_poison(void *addr, size_t size) {
    ASAN_POISON_MEMORY_REGION(addr, size);
}
void memory_unpoison(void *addr, size_t size) {
    ASAN_UNPOISON_MEMORY_REGION(addr, size);
}

Arena *arena_make(size_t cap) {
    if (cap == 0) {
        return NULL;
    }

    const size_t header_size = aligned(sizeof(Arena));
    // Effective capacity after alignment.
    cap = aligned(cap);

    void *buf = malloc(header_size + cap);
    if (buf == NULL) {
        return NULL;
    }

    memory_poison((unsigned char *)buf + header_size, cap);

    Arena *a = (Arena *)buf;
    a->cap = cap;
    a->offset = 0;

    return a;
}

void *amalloc(Arena *a, size_t n) {
    if (a == NULL || n == 0) {
        return NULL;
    }

    const size_t header_size = aligned(sizeof(Arena));
    // We allocate effective memory as exactly requested. The reminder after alignment will
    // be considered as poisoned. If reminder is 0 then we still have a poisoned block.
    const size_t poison_size = max_align - (n % max_align);

    if ((a->offset + n + poison_size) >= a->cap) {
        return NULL;
    }

    void *ptr = (unsigned char *)a + header_size + a->offset;
    memory_unpoison(ptr, n);
    a->offset += n + poison_size;

    return ptr;
}

void arena_reset(Arena *a) {
    if (a == NULL) {
        return;
    }

    const size_t header_size = aligned(sizeof(Arena));
    memory_poison((unsigned char *)a + header_size, a->cap);
    a->offset = 0;
}

void arena_free(Arena *a) {
    if (a == NULL) {
        return;
    }

    const size_t header_size = aligned(sizeof(Arena));
    memory_unpoison((unsigned char *)a + header_size, a->cap);
    free(a);
}

size_t arena_cap(Arena *a) {
    return a->cap;
}
size_t arena_offset(Arena *a) {
    return a->offset;
}
