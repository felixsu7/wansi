#ifndef WANSI_CORE_ARENA_H
#define WANSI_CORE_ARENA_H

#include <stdalign.h>
#include <stddef.h>

typedef struct Arena Arena;

// Returns x that is memory aligned according to max_align_t.
size_t aligned(size_t x);

// Makes a new arena using stdlib's malloc() and returns its pointer. The arena will have at least
// the given capacity; a little more backing memory are allocated for header, alignment padding and
// poisoning.
Arena *arena_make(size_t cap);

size_t arena_cap(Arena *a);
size_t arena_offset(Arena *a);

// Frees the arena itself using stdlib's free().
void arena_free(Arena *a);

// "Frees" all the memory inside.
void arena_reset(Arena *a);

// Allocates a block of memory inside the arena with the given size and returns its pointer. Returns
// NULL if it cannot allocate anymore.
void *amalloc(Arena *a, size_t size);

#endif // WANSI_CORE_ARENA_H
