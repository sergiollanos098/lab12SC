#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> // Necesario para sbrk

int main() {
    // 1. Imprime donde termina el heap actualmente
    void* current_break = sbrk(0);
    printf("Heap start (break): %p\n", current_break);

    // 2. Pide memoria (malloc)
    // Pedimos espacio para 100 enteros (400 bytes aprox)
    int *ptr = malloc(sizeof(int) * 100); 
    
    // 3. Imprime el break después del malloc
    void* after_malloc = sbrk(0);
    printf("After malloc:       %p\n", after_malloc);

    // 4. Libera la memoria
    free(ptr);

    // 5. Imprime el break después del free
    void* after_free = sbrk(0);
    printf("After free:         %p\n", after_free);

    return 0;
}
