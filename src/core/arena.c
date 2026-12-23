#include "arena.h"
#include <assert.h>
#include <sanitizer/asan_interface.h>
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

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

struct Arena {
    size_t cap;
    size_t offset;
};
typedef struct Arena Arena;

static const size_t max_align = alignof(max_align_t);
static const size_t poison_size = ASAN_ENABLED ? max_align : 0;
size_t align_up(size_t x) {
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

    const size_t header_size = align_up(sizeof(Arena));
    // Effective capacity after alignment.
    cap = align_up(cap);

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

    // Effective allocation after alignment. Perhaps wasteful, but it works fine for now.
    n = align_up(n);
    if ((a->offset + n) > a->cap) {
        return NULL;
    }

    const size_t header_size = align_up(sizeof(Arena));
    void *ptr = (unsigned char *)a + header_size + a->offset;

    memory_unpoison(ptr, n);
    a->offset += n + poison_size;

    return ptr;
}

void *aexpand(Arena *a, void *ptr, size_t old_size, size_t new_size) {
    old_size = align_up(old_size);
    new_size = align_up(new_size);
    // Perhaps handle cases correctly like old_size = 3 and new_size = 7, both are aligned to the
    // same value anyways, and old_size < new_size, so we should return the same pointer. TODO.
    if (a == NULL || ptr == NULL || new_size <= old_size) {
        return NULL;
    }

    // We want ptr to be actually pointing into the effective memory.
    void *data_start = (unsigned char *)a + align_up(sizeof(Arena));
    void *data_end = (unsigned char *)data_start + a->cap;
    if ((data_start > ptr) || (ptr >= data_end)) {
        return NULL;
    }

    const size_t ptr_as_offset = (size_t)((unsigned char *)ptr - (unsigned char *)data_start);

    if ((ptr_as_offset + old_size + poison_size) == a->offset) {
        // If the latest allocation is still the ptr, then we simply add more to the offset and
        // unpoison accordingly.
        size_t growth = new_size - old_size;
        if ((a->offset + growth - poison_size) >= a->cap) {
            return NULL;
        }

        memory_unpoison((unsigned char *)ptr + old_size, growth);
        a->offset += growth;
        return ptr;
    } else {
        // Otherwise, poison the old block and allocate a new block, copying memory.
        void *new_block = amalloc(a, new_size);
        if (new_block == NULL) {
            return NULL;
        }

        memcpy(new_block, ptr, old_size);
        memory_poison(ptr, old_size);
        return new_block;
    }
}

void arena_reset(Arena *a) {
    if (a == NULL) {
        return;
    }

    const size_t header_size = align_up(sizeof(Arena));
    memory_poison((unsigned char *)a + header_size, a->cap);
    a->offset = 0;
}

void arena_free(Arena *a) {
    if (a == NULL) {
        return;
    }

    const size_t header_size = align_up(sizeof(Arena));
    memory_unpoison((unsigned char *)a + header_size, a->cap);
    free(a);
}

size_t arena_cap(Arena *a) {
    return a->cap;
}
size_t arena_offset(Arena *a) {
    return a->offset;
}
