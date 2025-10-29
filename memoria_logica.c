#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>

int global_init = 10;    // .data
int global_uninit;       // .bss

void funcion_local() {
    int local = 42;     // stack
    printf("  [funcion_local] variable local: %p\n", (void*)&local);
}

int main() {
    static int estatico = 99;   // .data
    int local_main = 5;         // stack
    void *heap_ptr = malloc(1024 * 10);  // 10 KB en heap
    void *mmap_ptr = mmap(NULL, 4096, PROT_READ | PROT_WRITE,
                          MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);  // memoria anónima

    printf("PID: %d\n\n", getpid());
    printf("Segmento .text  (código):        %p\n", (void*)&main);
    printf("Segmento .data  (global_init):   %p\n", (void*)&global_init);
    printf("Segmento .bss   (global_uninit): %p\n", (void*)&global_uninit);
    printf("Segmento .data  (estático):      %p\n", (void*)&estatico);
    printf("Heap (malloc):                   %p\n", heap_ptr);
    printf("Stack (local_main):              %p\n", (void*)&local_main);
    printf("Mmap (memoria anónima):          %p\n", mmap_ptr);

    printf("\nLlamando a funcion_local()...\n");
    funcion_local();

    getchar();  // Pausa: inspeccionar con cat /proc/<PID>/maps

    free(heap_ptr);
    munmap(mmap_ptr, 4096);
    return 0;
}
