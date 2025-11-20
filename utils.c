#include "utils.h"
#include <stdlib.h>
#include <stdio.h>

size_t align(size_t size) {
    // Alineación estándar a 8 bytes: (size + 7) & ~7
    return (size + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);
}

void fail(const char *msg) {
    fprintf(stderr, "ERROR: %s\n", msg);
    exit(EXIT_FAILURE);
}
