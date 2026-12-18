#include "malloc.h"

/*
 * Simple greedy malloc/free implementation
 */

extern unsigned int brk__;

typedef struct chunk_s {
    struct chunk_s  *next;
    size_t          size;
    char            free;
} chunk_t;


void* malloc (size_t len) {
    chunk_t* it = (chunk_t*)&brk__;

    if (!len) {
        return (NULL);
    }
    for (; it; it = it->next) {
        chunk_t *next_ch;
        if (!it->free) { /* occupied */
            continue;
        }
        if (it->size < (len + sizeof(chunk_t))) {
            continue; /* free but too small  */
        }
        if ((it->size >= (len + sizeof(chunk_t))) &&
            (it->size < (len + (sizeof(chunk_t) * 2)))) {
            /* free and just enough in size, reserve it! */
            it->free = 0;
            return (((char*)it) + sizeof(chunk_t));
        }
        /* big free chunk, split it! */
        next_ch = (chunk_t*)(((char*)it) + (len + sizeof(chunk_t)));
        next_ch->next = it->next;
        it->next = next_ch;

        next_ch->free = it->free;

        next_ch->size = it->size - (len + sizeof(chunk_t));
        it->size -= next_ch->size;

        it->free = 0;
        return (((char*)it) + sizeof(chunk_t));
    }
    /* No more free memory */
    return (NULL);
}


void free (void *p) {
    chunk_t* it = (chunk_t*)&brk__;
    if (!p) {
        return;
    }
    /* mark chunk as free */
    ((chunk_t*)(((char*)p) - sizeof(chunk_t)))->free = 1;

    /* merge free chunks */
    for (; it; it = it->next) {
        while (it->free && it->next && it->next->free) {
            /* merge with next free */
            it->size += it->next->size;
            it->next = it->next->next;
        }
    }
    return;
}

void chunklist_init (void) {
    chunk_t* it = (chunk_t*)&brk__;
    it->free = 1;
    it->size = SLOTSIZE - (size_t)(&brk__) - (SLOTSIZE / 8);
    it->next = NULL;
}


int heap_free_bytes (void) {
    int b = 0;
    chunk_t* it = (chunk_t*)&brk__;

    for (; it; it = it->next) {
        if (it->free) {
            b += it->size;
        }
    }
    return b;
}
