#include "darray.h"
#include "arena.h"
#include "memory_common.h"
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

struct DynamicArrayHeader {
    size_t len;
    size_t cap;
    size_t element_size;
};
typedef struct DynamicArrayHeader DynamicArrayHeader;

static const size_t darray_header_size =
    sizeof(DynamicArrayHeader) +
    // align_up() basically.
    ((sizeof(DynamicArrayHeader) % max_align != 0)
         ? (max_align - (sizeof(DynamicArrayHeader) % max_align))
         : 0);

static DynamicArrayHeader *da_header(void *da) {
    return (void *)((unsigned char *)da - darray_header_size);
}

static size_t da_total_size(void *da, size_t count) {
    DynamicArrayHeader *header = da_header(da);
    return darray_header_size + count * header->element_size;
}

void *darray_make(Arena *a, size_t element_size, size_t reserve) {
    if (a == NULL || element_size == 0) {
        return NULL;
    }

    element_size = effective_align(element_size);
    size_t alloc_size = element_size * reserve + darray_header_size;
    DynamicArrayHeader *header = aalloc(a, alloc_size);
    if (header == NULL) {
        return NULL;
    }

    header->len = 0;
    header->cap = reserve > 2 ? reserve : 2;
    header->element_size = element_size;

    void *da = (unsigned char *)header + darray_header_size;
    // We are not using these memory supposedly yet.
    memory_poison(da, header->cap * header->len);

    return da;
}

void *darray_push(Arena *a, void *da, const void *element) {
    if (a == NULL || da == NULL || element == NULL) {
        return NULL;
    }

    DynamicArrayHeader *header = da_header(da);

    if (header->len >= header->cap) {
        da = darray_grow(a, da, header->cap * 2);
        if (da == NULL) {
            return NULL;
        }
        header = da_header(da);
    }

    void *element_inside = (unsigned char *)da + header->len * header->element_size;
    memory_unpoison(element_inside, header->element_size);
    memcpy(element_inside, element, header->element_size);
    header->len++;

    return da;
}

void *darray_get(void *da, size_t idx) {
    if (da == NULL) {
        return NULL;
    }

    DynamicArrayHeader *header = da_header(da);

    if (idx >= header->len) {
        return NULL;
    }

    return (unsigned char *)da + idx * header->element_size;
}

int darray_remove(void *da, size_t idx, void *out) {
    void *item = darray_get(da, idx);
    if (item == NULL) {
        return 0;
    }

    DynamicArrayHeader *header = da_header(da);

    // Shift left the rest of the elements if there is any.
    if (idx != header->len - 1) {
        size_t rest_size = (header->len - idx - 1) * header->element_size;
        // memcpy requires non-overlapping ranges.
        void *rest_temp = malloc(rest_size);
        if (rest_temp == NULL) {
            return 0;
        }

        if (out != NULL) {
            memcpy(out, item, header->element_size);
        }

        // TODO: maybe memmove?
        memcpy(rest_temp, (unsigned char *)item + header->element_size, rest_size);
        memcpy(item, rest_temp, rest_size);

        free(rest_temp);
    } else {
        // We should do this exactly once.
        if (out != NULL) {
            memcpy(out, item, header->element_size);
        }
    }

    header->len--;
    memory_poison((unsigned char *)da + header->len * header->element_size, header->element_size);

    return 1;
}

int darray_pop(void *da, void *out) {
    DynamicArrayHeader *header = da_header(da);
    return darray_remove(da, header->len - 1, out);
}

void *darray_grow(Arena *a, void *da, size_t new_cap) {
    if (a == NULL || da == NULL) {
        return NULL;
    }

    DynamicArrayHeader *header = da_header(da);
    if (header->cap >= new_cap) {
        return da;
    }

    size_t current_da_size = da_total_size(da, header->cap);
    size_t wanted_da_size = da_total_size(da, new_cap);

    header = arealloc(a, header, current_da_size, wanted_da_size);
    if (header == NULL) {
        return NULL;
    }

    header->cap = new_cap;
    da = (unsigned char *)header + darray_header_size;

    // We are not using these memory supposedly yet.
    memory_poison((unsigned char *)da + header->len * header->element_size,
                  (header->cap - header->len) * header->element_size);

    return da;
}

void darray_vacuum(Arena *a, void *da) {
    if (a == NULL || da == NULL) {
        return;
    }

    DynamicArrayHeader *header = da_header(da);
    size_t current_da_size = da_total_size(da, header->cap);
    size_t wanted_da_size = da_total_size(da, header->len);
    header = arealloc(a, header, current_da_size, wanted_da_size);
    if (header == NULL) {
        return;
    }
    header->cap = header->len;
    assert(header != NULL);
}

size_t darray_len(const void *da) {
    if (da == NULL) {
        return 0;
    }

    const DynamicArrayHeader *header =
        (const void *)((const unsigned char *)da - darray_header_size);

    return header->len;
}

size_t darray_cap(const void *da) {
    if (da == NULL) {
        return 0;
    }

    const DynamicArrayHeader *header =
        (const void *)((const unsigned char *)da - darray_header_size);

    return header->cap;
}
