#ifndef WANSI_CORE_DARRAY_H
#define WANSI_CORE_DARRAY_H

#include "arena.h"

void *darray_make(Arena *a, size_t element_size, size_t reserve);
void *da_push(Arena *a, void *da, const void *element);
void *da_try_get(void *da, size_t idx);
void *da_remove(void *da, size_t idx);
void *da_pop(void *da);
void *da_grow(Arena *a, void *da, size_t new_cap);
size_t da_len(void *da);
size_t da_cap(void *da);

#endif // WANSI_CORE_DARRAY_H
