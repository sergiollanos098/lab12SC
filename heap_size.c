#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
int main() {
 printf("Heap start: %p\n", sbrk(0));
 int *a = malloc(sizeof(int) * 100);
 printf("After malloc: %p\n", sbrk(0));
 free(a);
 printf("After free : %p\n", sbrk(0));
 return 0;
}
