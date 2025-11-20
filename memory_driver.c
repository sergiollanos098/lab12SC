#include "allocator.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// Aumentamos a 2,000 operaciones para que el tiempo sea medible
#define OPS 2000
#define PTRS 1000
// Aumentamos el heap a 256 KB para soportar más operaciones sin quedarse sin memoria
#define HEAP_BYTES (1024 * 256) 

int main(int argc, char *argv[]) {
    (void)argc; 
    (void)argv;

    allocator_init(HEAP_BYTES);

    void *ptrs[PTRS];
    for (int i = 0; i < PTRS; ++i) ptrs[i] = NULL;

    // Semilla fija (42) para que ambos allocators (implicit y explicit)
    // reciban EXACTAMENTE la misma secuencia de mallocs y frees.
    srand(42); 

    // --- INICIO CRONÓMETRO ---
    clock_t start = clock();

    for (int i = 0; i < OPS; ++i) {
        int idx = rand() % PTRS;
        int op = rand() % 3; 
        // 0: malloc, 1: free, 2: realloc

        if (op == 0) { // malloc
            size_t size = rand() % 512; 
            void *p = mm_malloc(size);
            
            if (p) {
                // Si ya había algo ahí, libéralo primero
                if (ptrs[idx]) mm_free(ptrs[idx]); 
                ptrs[idx] = p;
                
                // Escribir algo para simular uso real y detectar errores
                if (size > 0) ((char*)p)[0] = (char)(i & 0xFF);
            }
        } else if (op == 1) { // free
            if (ptrs[idx]) {
                mm_free(ptrs[idx]);
                ptrs[idx] = NULL;
            }
        } else { // realloc
            if (ptrs[idx]) {
                size_t size = rand() % 512;
                void *p = mm_realloc(ptrs[idx], size);
                if (p) ptrs[idx] = p;
            } else {
                // si no hay puntero, hacer malloc
                size_t size = rand() % 512;
                ptrs[idx] = mm_malloc(size);
            }
        }
    }

    // --- FIN CRONÓMETRO ---
    clock_t end = clock();
    double time_taken = ((double)(end - start)) / CLOCKS_PER_SEC;

    allocator_stats();

    printf("------------------------------------------------\n");
    printf(" RESULTADO DE TIEMPO (Menos es mejor):\n");
    printf(" Tiempo de ejecución CPU: %f segundos\n", time_taken);
    printf("------------------------------------------------\n");

    allocator_destroy();
    return 0;
}
