#include <stdio.h>
#include <stdint.h>

int main() {
    uintptr_t dir = 0x00001000;
    int *p = (int*)dir;

    printf("Intentando leer desde %p...\n", (void*)p);
    int valor = *p;
    printf("Valor leído: %d\n", valor);

    return 0;
}
