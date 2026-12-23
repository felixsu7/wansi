#ifndef WANSI_CORE_ARENA_H
#define WANSI_CORE_ARENA_H

#include <stdalign.h>
#include <stddef.h>

typedef struct Arena Arena;

// Returns a value that is divisible by the maxinum alignment (alignof(max_align_t)).
size_t align_up(size_t x);

// Makes a new arena using stdlib's malloc(). The arena will have at least the given capacity; a
// little more backing memory are allocated for header, alignment padding and poisoning.
Arena *arena_make(size_t cap);

size_t arena_cap(Arena *a);
size_t arena_offset(Arena *a);

// Frees the arena itself using stdlib's free().
void arena_free(Arena *a);

// Resets the arena to a clean state. All previous contents are considered as invalid.
void arena_reset(Arena *a);

// Allocates a block of memory inside the arena with at least the given size and returns its
// pointer. Returns NULL if it cannot allocate anymore. The size of the block are always a multiple
// of the maxinum alignment.
void *amalloc(Arena *a, size_t size);

// Expand the given block inside the arena. old_size must be smaller than new_size. Returns the
// pointer of the expanded block.
void *aexpand(Arena *a, void *ptr, size_t old_size, size_t new_size);

// Shrinks the given block inside the arena. old_size must be larger than new_size. Returns the
// pointer of the shrunk block.
void *ashrink(Arena *a, void *ptr, size_t old_size, size_t new_size);

#endif // WANSI_CORE_ARENA_H
