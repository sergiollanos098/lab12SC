#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

// Inicializa el heap simulado con tamaño 'heap_size' bytes
void allocator_init(size_t heap_size);

// Libera recursos del heap completo
void allocator_destroy(void);

// Funciones de asignación (implementaciones mm_*)
void* mm_malloc(size_t size);
void mm_free(void* ptr);
void* mm_realloc(void* ptr, size_t size);

// Imprime estadísticas del asignador
void allocator_stats(void);

#endif // ALLOCATOR_H
