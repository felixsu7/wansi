#include "darray.h"
#include "arena.h"
#include "memory_common.h"
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

struct DArrayHeader {
    size_t len;
    size_t cap;
    size_t element_size;
};

typedef struct DArrayHeader DArrayHeader;

static DArrayHeader *da_header(void *da) {
    return (void *)((unsigned char *)da - align_up(sizeof(DArrayHeader)));
}

static size_t da_total_size(void *da, size_t items) {
    DArrayHeader *header = da_header(da);
    return align_up(sizeof(DArrayHeader)) + items * header->element_size;
}

void *darray_make(Arena *a, size_t element_size, size_t reserve) {
    if (a == NULL || element_size == 0) {
        return NULL;
    }

    element_size = effective_align(element_size);
    size_t alloc_size = element_size * reserve + align_up(sizeof(DArrayHeader));

    DArrayHeader *header = amalloc(a, alloc_size);
    if (header == NULL) {
        return NULL;
    }
    header->len = 0;
    header->cap = reserve > 2 ? reserve : 2;
    header->element_size = element_size;

    void *da = (unsigned char *)header + align_up(sizeof(DArrayHeader));
    // We are not using these memory supposedly yet.
    memory_poison(da, header->cap * header->len);

    return da;
}

// Why this signature? It avoids having to assign manually the possibly new address of the array and
// explicitly asks for the pointer to the array itself. Perhaps messy, yeah it is, but this is the
// best I can do without macros.
int da_push(Arena *a, void **da_ptr, const void *element) {
    if (a == NULL || da_ptr == NULL || *da_ptr == NULL || element == NULL) {
        return 0;
    }

    void *da = *da_ptr;
    DArrayHeader *header = da_header(da);

    if (header->len >= header->cap) {
        da = da_grow(a, da, header->cap * 2);
        if (da == NULL) {
            return 0;
        }
        header = da_header(da);
        *da_ptr = da;
    }

    void *elem_ptr = (unsigned char *)da + header->len * header->element_size;
    memory_unpoison(elem_ptr, header->element_size);
    memcpy(elem_ptr, element, header->element_size);
    header->len++;

    return 1;
}

void *da_try_get(void *da, size_t idx) {
    if (da == NULL) {
        return NULL;
    }

    DArrayHeader *header = da_header(da);

    if (idx >= header->len) {
        return NULL;
    }

    return (unsigned char *)da + idx * header->element_size;
}

int da_remove(void *da, size_t idx, void *out) {
    void *item = da_try_get(da, idx);
    if (item == NULL) {
        return 0;
    }

    DArrayHeader *header = da_header(da);

    if (out != NULL) {
        memcpy(out, item, header->element_size);
    }

    // If idx isn't the last item.
    if (idx != header->len - 1) {
        size_t rest_size = (header->len - idx - 1) * header->element_size;
        void *rest_temp = malloc(rest_size);
        assert(rest_temp != NULL);

        // TODO: maybe memmove?
        memcpy(rest_temp, (unsigned char *)item + header->element_size, rest_size);
        memcpy(item, rest_temp, rest_size);

        free(rest_temp);
    }

    header->len--;
    memory_poison((unsigned char *)da + header->len * header->element_size, header->element_size);

    return 1;
}

int da_pop(void *da, void *out) {
    DArrayHeader *header = da_header(da);
    return da_remove(da, header->len - 1, out);
}

void *da_grow(Arena *a, void *da, size_t new_cap) {
    if (a == NULL || da == NULL) {
        return NULL;
    }

    DArrayHeader *header = da_header(da);
    if (header->cap >= new_cap) {
        return da;
    }

    size_t current_da_size = da_total_size(da, header->cap);
    size_t wanted_da_size = da_total_size(da, new_cap);

    header = aexpand(a, header, current_da_size, wanted_da_size);
    if (header == NULL) {
        return NULL;
    }

    header->cap = new_cap;
    da = (unsigned char *)header + align_up(sizeof(DArrayHeader));

    // We are not using these memory supposedly yet.
    memory_poison((unsigned char *)da + header->len * header->element_size,
                  (header->cap - header->len) * header->element_size);

    return da;
}

void da_shrinkwrap(Arena *a, void *da) {
    if (a == NULL || da == NULL) {
        return;
    }

    DArrayHeader *header = da_header(da);
    size_t current_da_size = da_total_size(da, header->cap);
    size_t wanted_da_size = da_total_size(da, header->len);
    header = ashrink(a, header, current_da_size, wanted_da_size);
    if (header == NULL) {
        return;
    }
    header->cap = header->len;
    assert(header != NULL);
}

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
