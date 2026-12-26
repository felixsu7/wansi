#ifndef WANSI_CORE_HASHMAP_H
#define WANSI_CORE_HASHMAP_H

#include "arena.h"
#include "stddef.h"

typedef struct HashMap HashMap;

HashMap *hm_make(Arena *a, size_t value_size, size_t reserve);

size_t hm_len(const HashMap *hm);
size_t hm_cap(const HashMap *hm);

void *hm_set(Arena *a, HashMap *hm, const void *key, const void *value);
void *hm_get(const HashMap *hm, const void *key);
int hm_delete(HashMap *hm, const void *key);

void *hm_grow(Arena *a, HashMap *hm, size_t new_cap);
int hm_vacuum(Arena *a, HashMap *hm);

#endif /* ifndef WANSI_CORE_HASHMAP_H */
