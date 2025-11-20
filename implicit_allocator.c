#include "allocator.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

typedef struct {
    size_t size;      // tamaño total del bloque: header + payload (+padding)
    int allocated;    // 0 libre, 1 ocupado
} header_t;

static uint8_t *heap = NULL;
static size_t heap_size = 0;

static header_t* heap_start(void) {
    if (!heap) return NULL;
    return (header_t*)heap;
}

// Devuelve puntero al next block o NULL si se sale del heap
static header_t* next_block(header_t *h) {
    if (!h) return NULL;
    uint8_t *next = (uint8_t*)h + h->size;
    if (next >= heap + heap_size) return NULL;
    return (header_t*)next;
}

// Buscar primer bloque libre con tamaño >= asize
static header_t* find_fit(size_t asize) {
    header_t *h = heap_start();
    while (h) {
        if (!h->allocated && h->size >= asize) return h;
        h = next_block(h);
    }
    return NULL;
}

static const size_t MIN_BLOCK = sizeof(header_t) + ALIGNMENT; 

// Divide el bloque h para dejar un bloque de tamaño asize y uno libre con el resto
static void split_block(header_t *h, size_t asize) {
    if (!h) return;
    if (h->size >= asize + MIN_BLOCK) {
        size_t old_size = h->size;
        h->size = asize;
        
        uint8_t *newpos = (uint8_t*)h + asize;
        header_t *newb = (header_t*)newpos;
        newb->size = old_size - asize;
        newb->allocated = 0;
    }
}

// Coalescencia simple: recorre el heap y concatena bloques libres contiguos
static void coalesce_all(void) {
    header_t *h = heap_start();
    while (h) {
        header_t *n = next_block(h);
        if (n && !h->allocated && !n->allocated) {
            h->size += n->size; // merge
            // No avanzamos h para intentar fusionar múltiples vecinos
        } else {
            h = n;
        }
    }
}

void allocator_init(size_t size) {
    if (heap) return; 
    heap_size = align(size);
    heap = malloc(heap_size);
    if (!heap) fail("allocator_init: malloc fallo");

    // crear un único bloque libre que ocupa todo el heap
    header_t *h = (header_t*)heap;
    h->size = heap_size;
    h->allocated = 0;
}

void allocator_destroy(void) {
    if (heap) {
        free(heap);
        heap = NULL;
        heap_size = 0;
    }
}

void* mm_malloc(size_t size) {
    if (size == 0) return NULL;
    if (!heap) fail("mm_malloc: allocator no inicializado");

    size_t asize = align(size + sizeof(header_t));
    if (asize < MIN_BLOCK) asize = MIN_BLOCK;

    header_t *h = find_fit(asize);
    if (!h) return NULL; // sin memoria suficiente

    split_block(h, asize);
    h->allocated = 1;
    
    return (void*)((uint8_t*)h + sizeof(header_t));
}

void mm_free(void *ptr) {
    if (!ptr) return;
    header_t *h = (header_t*)((uint8_t*)ptr - sizeof(header_t));
    
    if ((uint8_t*)h < heap || (uint8_t*)h >= heap + heap_size) return; // ptr inválido

    h->allocated = 0;
    coalesce_all();
}

void* mm_realloc(void *ptr, size_t size) {
    if (!ptr) return mm_malloc(size);
    if (size == 0) {
        mm_free(ptr);
        return NULL;
    }

    header_t *old = (header_t*)((uint8_t*)ptr - sizeof(header_t));
    size_t old_payload = old->size - sizeof(header_t);

    if (size <= old_payload) return ptr; // reutilizamos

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

    header_t *h = heap_start();
    int used = 0, free_blocks = 0;
    size_t free_total = 0, largest_free = 0, used_total = 0;

    while (h) {
        if (h->allocated) {
            used++;
            used_total += h->size;
        } else {
            free_blocks++;
            free_total += h->size;
            if (h->size > largest_free) largest_free = h->size;
        }
        h = next_block(h);
    }

    printf("=== Implicit Allocator Stats ===\n");
    printf("Heap size: %zu bytes\n", heap_size);
    printf("Bloques usados: %d, total usado (incl headers): %zu bytes\n", used, used_total);
    printf("Bloques libres: %d, total libre: %zu bytes\n", free_blocks, free_total);
    printf("Mayor hueco libre: %zu bytes\n", largest_free);
}
