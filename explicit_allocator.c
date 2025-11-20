#include "allocator.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

typedef struct block {
    size_t size;
    int allocated;
    struct block *prev; // prev free
    struct block *next; // next free
} block_t;

static uint8_t *heap = NULL;
static size_t heap_size = 0;
static block_t *free_list = NULL; 

static block_t* heap_start(void) {
    if (!heap) return NULL;
    return (block_t*)heap;
}

static block_t* next_block(block_t *b) {
    if (!b) return NULL;
    uint8_t *next = (uint8_t*)b + b->size;
    if (next >= heap + heap_size) return NULL;
    return (block_t*)next;
}

// Inserta al inicio de la free list (O(1))
static void insert_free(block_t *b) {
    if (!b) return;
    b->prev = NULL;
    b->next = free_list;
    if (free_list) free_list->prev = b;
    free_list = b;
}

// Remueve b de la free list (O(1))
static void remove_free(block_t *b) {
    if (!b) return;
    if (b->prev) b->prev->next = b->next;
    else free_list = b->next;
    if (b->next) b->next->prev = b->prev;
    b->prev = b->next = NULL;
}

// Buscar primer bloque libre que quepa (first-fit) en la free list
static block_t* find_fit(size_t asize) {
    block_t *b = free_list;
    while (b) {
        if (!b->allocated && b->size >= asize) return b;
        b = b->next;
    }
    return NULL;
}

static const size_t MIN_BLOCK = sizeof(block_t) + ALIGNMENT;

static void split_block(block_t *b, size_t asize) {
    if (!b) return;
    if (b->size >= asize + MIN_BLOCK) {
        size_t old_size = b->size;
        b->size = asize;
        // b->allocated se setea en mm_malloc, no aqui
        
        uint8_t *newpos = (uint8_t*)b + asize;
        block_t *nb = (block_t*)newpos;
        nb->size = old_size - asize;
        nb->allocated = 0;
        nb->prev = nb->next = NULL;
        
        insert_free(nb);
    }
}

// Encuentra el bloque anterior físicamente
static block_t* find_phys_prev(block_t *b) {
    block_t *cur = heap_start();
    block_t *prev = NULL;
    while (cur && cur != b) {
        prev = cur;
        cur = next_block(cur);
    }
    return prev;
}

static void coalesce(block_t *b) {
    if (!b) return;
    
    // Fusionar con siguiente físico
    block_t *n = next_block(b);
    if (n && !n->allocated) {
        remove_free(n);
        b->size += n->size;
    }

    // Fusionar con anterior físico
    block_t *p = find_phys_prev(b);
    if (p && !p->allocated) {
        remove_free(p);
        p->size += b->size;
        insert_free(p); // p es el nuevo bloque libre fusionado
    } else {
        insert_free(b); // b es el bloque libre
    }
}

void allocator_init(size_t size) {
    if (heap) return;
    heap_size = align(size);
    heap = malloc(heap_size);
    if (!heap) fail("allocator_init: malloc fallo (explicit)");

    block_t *b = (block_t*)heap;
    b->size = heap_size;
    b->allocated = 0;
    b->prev = b->next = NULL;
    free_list = b;
}

void allocator_destroy(void) {
    if (heap) {
        free(heap);
        heap = NULL;
        heap_size = 0;
        free_list = NULL;
    }
}

void* mm_malloc(size_t size) {
    if (size == 0) return NULL;
    if (!heap) fail("mm_malloc: allocator no inicializado (explicit)");

    size_t asize = align(size + sizeof(block_t));
    if (asize < MIN_BLOCK) asize = MIN_BLOCK;

    block_t *b = find_fit(asize);
    if (!b) return NULL;

    remove_free(b);
    split_block(b, asize);
    b->allocated = 1;

    return (void*)((uint8_t*)b + sizeof(block_t));
}

void mm_free(void *ptr) {
    if (!ptr) return;
    block_t *b = (block_t*)((uint8_t*)ptr - sizeof(block_t));
    if ((uint8_t*)b < heap || (uint8_t*)b >= heap + heap_size) return;

    b->allocated = 0;
    b->prev = b->next = NULL;
    coalesce(b);
}

void* mm_realloc(void *ptr, size_t size) {
    if (!ptr) return mm_malloc(size);
    if (size == 0) {
        mm_free(ptr);
        return NULL;
    }
    block_t *old = (block_t*)((uint8_t*)ptr - sizeof(block_t));
    size_t old_payload = old->size - sizeof(block_t);

    if (size <= old_payload) return ptr;

    void *newptr = mm_malloc(size);
    if (!newptr) return NULL;
    memcpy(newptr, ptr, old_payload);
    mm_free(ptr);
    return newptr;
}

void allocator_stats(void) {
    if (!heap) {
        printf("Allocator no inicializado.\n");
        return;
    }

    // contar bloques libres desde la free list
    int free_count = 0;
    size_t free_total = 0, largest_free = 0;
    block_t *b = free_list;
    while (b) {
        free_count++;
        free_total += b->size;
        if (b->size > largest_free) largest_free = b->size;
        b = b->next;
    }

    // contar usados recorriendo el heap
    int used_count = 0;
    size_t used_total = 0;
    block_t *cur = heap_start();
    while (cur) {
        if (cur->allocated) {
            used_count++;
            used_total += cur->size;
        }
        cur = next_block(cur);
    }

    printf("=== Explicit Allocator Stats ===\n");
    printf("Heap size: %zu bytes\n", heap_size);
    printf("Bloques usados: %d, total usado (incl headers): %zu bytes\n", used_count, used_total);
    printf("Bloques libres (en free list): %d, total libre: %zu bytes\n", free_count, free_total);
    printf("Mayor hueco libre: %zu bytes\n", largest_free);
}
