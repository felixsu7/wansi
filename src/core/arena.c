#include "arena.h"
#include "memory_common.h"
#include "stddef.h"
#include "stdlib.h"

struct Arena {
    size_t cap;
    size_t offset;
};
typedef struct Arena Arena;

static const size_t arena_header_size =
    sizeof(Arena) +
    // align_up() basically.
    ((sizeof(Arena) % max_align != 0) ? (max_align - (sizeof(Arena) % max_align)) : 0);

Arena *arena_make(size_t reserve) {
    if (reserve == 0) {
        return NULL;
    }

    // Effective capacity after alignment.
    reserve = align_up(reserve);

    void *buf = malloc(arena_header_size + reserve);
    if (buf == NULL) {
        return NULL;
    }

    memory_poison((unsigned char *)buf + arena_header_size, reserve);

    Arena *a = (Arena *)buf;
    a->cap = reserve;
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

    const size_t header_size = align_up(sizeof(Arena));
    void *ptr = (unsigned char *)a + header_size + a->offset;

    memory_unpoison(ptr, size);
    a->offset += size + poison_size;

    return ptr;
}

static void *internal_arena_grow(Arena *a, void *ptr, size_t old_size, size_t new_size) {
    size_t ptr_as_offset =
        (size_t)((unsigned char *)ptr - ((unsigned char *)a + arena_header_size));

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
    size_t ptr_as_offset =
        (size_t)((unsigned char *)ptr - ((unsigned char *)a + arena_header_size));

    // We never need to allocate a new block.

    size_t shrink = old_size - new_size;

    memory_poison((unsigned char *)ptr + new_size, shrink);

    // Reclaim effective memory if this is the latest allocation.
    if ((ptr_as_offset + old_size + poison_size) == a->offset) {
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

    void *active_mem_start = (unsigned char *)a + align_up(sizeof(Arena));
    void *active_mem_end = (unsigned char *)active_mem_start + a->offset - poison_size;
    // Is ptr even valid within the arena?
    if ((active_mem_start > ptr) || (ptr >= active_mem_end)) {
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

    const size_t header_size = align_up(sizeof(Arena));
    memory_poison((unsigned char *)a + header_size, a->cap);
    a->offset = 0;
}

void arena_free(Arena *a) {
    if (a == NULL) {
        return;
    }

    memory_poison((unsigned char *)a, arena_header_size + a->cap);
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
