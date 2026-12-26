#ifndef WANSI_CORE_ARENA_H
#define WANSI_CORE_ARENA_H

#include <stddef.h>

typedef struct Arena Arena;

// Actually allocates align_up(sizeof(Arena)) + align_up(reserve) bytes of
// backing memory.
Arena *arena_make(size_t reserve);
void arena_free(Arena *a);
void arena_reset(Arena *a);
size_t arena_len(const Arena *a);
size_t arena_cap(const Arena *a);

void *aalloc(Arena *a, size_t size);
void *arealloc(Arena *a, void *ptr, size_t old_size, size_t new_size);

#endif /* ifndef WANSI_CORE_ARENA_H */
