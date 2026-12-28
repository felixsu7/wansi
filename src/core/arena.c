#include "arena.h"
#include "memory_common.h"
#include "stddef.h"
#include "stdlib.h"
#include <stdalign.h>
#include <stddef.h>

struct Arena {
    size_t cap;
    size_t offset;
    alignas(max_align_t) unsigned char data[];
};
typedef struct Arena Arena;
static const size_t arena_header_size = offsetof(Arena, data);

Arena *arena_make(size_t cap) {
    if (cap == 0) {
        return NULL;
    }

    // Effective capacity after alignment.
    cap = align_up(cap);

    unsigned char *buf = malloc(arena_header_size + cap);
    if (buf == NULL) {
        return NULL;
    }

    memory_poison(buf + arena_header_size, cap);

    Arena *a = (void *)buf;
    a->cap = cap;
    a->offset = 0;

    return a;
}

void *aalloc(Arena *a, size_t size) {
    if (a == NULL || size == 0) {
        return NULL;
    }

    // Effective allocation after alignment. Perhaps wasteful, but it works fine for now.
    size = align_up(size);
    if ((a->offset + size) > a->cap) {
        return NULL;
    }

    void *block = &a->data[a->offset];
    memory_unpoison(block, size);
    a->offset += size + poison_size;

    return block;
}

static void *internal_arena_grow(Arena *a, void *ptr, size_t old_size, size_t new_size) {
    size_t ptr_as_offset = (size_t)((unsigned char *)ptr - a->data);

    if (arena_len(a) == (ptr_as_offset + old_size)) {
        // If this is the latest allocation then we simply move and unpoison accordingly.
        size_t growth = new_size - old_size;
        if ((a->offset + growth - poison_size) >= a->cap) {
            return NULL;
        }

        memory_unpoison((unsigned char *)ptr + old_size, growth);
        a->offset += growth;
        return ptr;
    } else {
        // Otherwise, copy old contents to a new block and poison accordingly.
        void *new_block = aalloc(a, new_size);
        if (new_block == NULL) {
            return NULL;
        }

        memcpy(new_block, ptr, old_size);
        memory_poison(ptr, old_size);
        return new_block;
    }
}

static void *internal_arena_shrink(Arena *a, void *ptr, size_t old_size, size_t new_size) {
    size_t ptr_as_offset = (size_t)((unsigned char *)ptr - a->data);

    // We never need to allocate a new block.

    size_t shrink = old_size - new_size;

    memory_poison((unsigned char *)ptr + new_size, shrink);

    // Reclaim effective memory if this is the latest allocation.
    if (arena_len(a) == (ptr_as_offset + old_size)) {
        a->offset -= shrink;
    }

    return ptr;
}

void *arealloc(Arena *a, void *ptr, size_t old_size, size_t new_size) {
    if (a == NULL || ptr == NULL || old_size == 0 || new_size == 0) {
        return NULL;
    }

    old_size = align_up(old_size);
    new_size = align_up(new_size);

    void *active_mem_start = a->data;
    void *active_mem_end = (unsigned char *)active_mem_start + a->cap;
    // Is ptr even valid within the arena?
    if ((active_mem_start > ptr) || (ptr >= active_mem_end)) {
        return NULL;
    }
    if ((size_t)ptr % alignof(max_align_t)) {
        return NULL;
    }

    if (new_size > old_size) {
        return internal_arena_grow(a, ptr, old_size, new_size);
    } else if (new_size < old_size) {
        return internal_arena_shrink(a, ptr, old_size, new_size);
    } else {
        return ptr;
    }
}

void arena_reset(Arena *a) {
    if (a == NULL) {
        return;
    }

    memory_poison(a->data, a->cap);
    a->offset = 0;
}

void arena_free(Arena *a) {
    if (a == NULL) {
        return;
    }

    memory_poison(a, arena_header_size + a->cap);
    free(a);
}

size_t arena_cap(const Arena *a) {
    return a->cap;
}
size_t arena_len(const Arena *a) {
    if (a->offset == 0) {
        return 0;
    } else {
        return a->offset - poison_size;
    }
}
