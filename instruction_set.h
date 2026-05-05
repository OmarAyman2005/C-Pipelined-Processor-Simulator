#ifndef INSTRUCTION_SET_H
#define INSTRUCTION_SET_H

enum Opcode
{
    ADD = 0,
    SUB,
    AND,
    MUL,
    MOV,
    MOVI,
    LSL,
    LSR,
    MOVR,
    MOVM,
    JEQ,
    J,
    XORI,
    NOP = 15
};

#endif
