#ifndef WANSI_CORE_DARRAY_H
#define WANSI_CORE_DARRAY_H

#include "arena.h"
#include "stddef.h"

void *darray_make(Arena *a, size_t element_size, size_t reserve);

void *darray_push(Arena *a, void *da, const void *element);
void *darray_get(void *da, size_t idx);
int darray_remove(void *da, size_t idx, void *out);
int darray_pop(void *da, void *out);

void *darray_grow(Arena *a, void *da, size_t new_cap);
void darray_vacuum(Arena *a, void *da);
size_t darray_len(const void *da);
size_t darray_cap(const void *da);

#endif /* ifndef WANSI_CORE_DARRAY_H */
