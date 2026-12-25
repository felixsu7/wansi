#include "arena.h"
#include "memory_common.h"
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

    if (a == NULL || ptr == NULL || new_size < old_size) {
        return NULL;
    }
    if (old_size == new_size) {
        return ptr;
    }

    // We want ptr to be actually pointing into the active memory.
    void *active_mem_start = (unsigned char *)a + align_up(sizeof(Arena));
    void *active_mem_end = (unsigned char *)active_mem_start + a->offset - poison_size;
    if ((active_mem_start > ptr) || (ptr >= active_mem_end)) {
        return NULL;
    }

    const size_t ptr_as_offset = (size_t)((unsigned char *)ptr - (unsigned char *)active_mem_start);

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

void *ashrink(Arena *a, void *ptr, size_t old_size, size_t new_size) {
    old_size = align_up(old_size);
    new_size = align_up(new_size);

    if (a == NULL || ptr == NULL || new_size > old_size) {
        return NULL;
    }
    if (old_size == new_size) {
        return ptr;
    }

    // We want ptr to be actually pointing into the active memory.
    void *active_mem_start = (unsigned char *)a + align_up(sizeof(Arena));
    void *active_mem_end = (unsigned char *)active_mem_start + a->offset - poison_size;
    if ((active_mem_start > ptr) || (ptr >= active_mem_end)) {
        return NULL;
    }

    const size_t ptr_as_offset = (size_t)((unsigned char *)ptr - (unsigned char *)active_mem_start);
    size_t shrink = old_size - new_size;

    memory_poison((unsigned char *)ptr + new_size, shrink);

    // If ptr is still the latest allocation then we can reclaim more effective memory. Otherwise we
    // can't.
    if ((ptr_as_offset + old_size + poison_size) == a->offset) {
        a->offset -= shrink;
    }
    return ptr;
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
    memory_poison((unsigned char *)a + header_size, a->cap);
    free(a);
}

size_t arena_cap(Arena *a) {
    return a->cap;
}
size_t arena_offset(Arena *a) {
    return a->offset;
}
