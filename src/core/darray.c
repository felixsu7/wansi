#include "darray.h"
#include "arena.h"
#include "memory_common.h"
#include <assert.h>
#include <stddef.h>
#include <string.h>

struct DArrayHeader {
    size_t len;
    size_t cap;
    size_t element_size;
};

typedef struct DArrayHeader DArrayHeader;

static DArrayHeader *da_header(void *ptr) {
    return (void *)((unsigned char *)ptr - align_up(sizeof(DArrayHeader)));
}

void *darray_make(Arena *a, size_t element_size, size_t reserve) {
    if (a == NULL || element_size == 0) {
        return NULL;
    }

    element_size = effective_align(element_size);
    size_t alloc_size = element_size * reserve + align_up(sizeof(DArrayHeader));

    DArrayHeader *da_header = amalloc(a, alloc_size);
    if (da_header == NULL) {
        return NULL;
    }
    da_header->len = 0;
    da_header->cap = reserve;
    da_header->element_size = element_size;

    void *da = (unsigned char *)da_header + align_up(sizeof(DArrayHeader));
    memory_poison(da, element_size * reserve);

    return da;
}

void *da_push(Arena *a, void *da, const void *element) {
    if (a == NULL || da == NULL || element == NULL) {
        return NULL;
    }

    DArrayHeader *header = da_header(da);

    // Expand.
    if (header->len >= header->cap) {
        // If we are somehow already beyond the end, something is really wrong.
        assert(header->len == header->cap);

        size_t current_da_size =
            align_up(sizeof(DArrayHeader)) + header->cap * header->element_size;
        size_t wanted_da_size = align_up(sizeof(DArrayHeader)) +
                                (header->cap != 0 ? header->cap : 1) * header->element_size * 2;

        header = aexpand(a, header, current_da_size, wanted_da_size);
        if (header == NULL) {
            return NULL;
        }

        header->cap = (header->cap != 0 ? header->cap * 2 : 2);
        da = (unsigned char *)header + align_up(sizeof(DArrayHeader));
        memory_poison((unsigned char *)da + header->len * header->element_size,
                      (header->cap - header->len) * header->element_size);
    }

    void *elem_ptr = (unsigned char *)da + header->len * header->element_size;
    memory_unpoison(elem_ptr, header->element_size);
    memcpy(elem_ptr, element, header->element_size);
    header->len++;

    return da;
}

void *da_try_get(void *da, size_t idx);
void *da_remove(void *da, size_t idx);
void *da_pop(void *da);
void *da_grow(Arena *a, void *da, size_t new_cap);

size_t da_len(void *da) {
    if (da == NULL) {
        return 0;
    }

    return da_header(da)->len;
}

size_t da_cap(void *da) {
    if (da == NULL) {
        return 0;
    }

    return da_header(da)->cap;
}
