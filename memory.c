#include "memory.h"
#include <stdio.h>

uint32_t memory[2048];

void init_memory()
{
    for (int i = 0; i < 2048; i++)
        memory[i] = 0;
}

void print_memory()
{
    printf("\n--- Memory Dump ---\n");
    for (int i = 0; i < 2048; i++)
    {
        if (memory[i] != 0)
            printf("MEM[%4d] = %10d\n", i, memory[i]);
        ;
    }
}
