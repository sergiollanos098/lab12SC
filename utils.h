#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

#define ALIGNMENT 8

// Alinea a múltiplos de ALIGNMENT
size_t align(size_t size);

// Mensaje de fallo (termina el programa)
void fail(const char *msg);

#endif // UTILS_H
