#ifndef REGISTERS_H
#define REGISTERS_H

#include <stdint.h>

extern int32_t registers[32];
extern uint32_t PC;
extern uint8_t SREG;

void init_registers();
void print_registers();

#endif
