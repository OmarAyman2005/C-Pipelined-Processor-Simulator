#include "registers.h"
#include <stdio.h>

int32_t registers[32];
uint32_t PC = 0;
uint8_t SREG = 0;

void init_registers()
{
    for (int i = 0; i < 32; i++)
        registers[i] = 0;
    PC = 0;
    SREG = 0;
}

void print_registers()
{
    printf("\n--- Registers ---\n");
    for (int i = 0; i < 32; i++)
    {
        printf("R%-2d = %10d\n", i, registers[i]);
    }
    printf("PC  = %10u\n", PC);
    printf("SREG = 0x%02X\n", SREG);
}
