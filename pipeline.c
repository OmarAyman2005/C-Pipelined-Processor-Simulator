#include "pipeline.h"
#include "memory.h"
#include "registers.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define NOP 0xFFFFFFFF
#define MAX_STAGES 5

#define SREG_C 0x01
#define SREG_Z 0x02
#define SREG_V 0x04
#define SREG_N 0x08
#define SREG_S 0x10

typedef struct
{
    uint32_t instr;
    int remaining_cycles;
    bool active;
    int stage;
    int pc_snapshot;
    bool flushed;
} Stage;

Stage IF = {NOP, 0, false, 0, 0, false};
Stage ID = {NOP, 0, false, 1, 0, false};
Stage EX = {NOP, 0, false, 2, 0, false};
Stage MEM = {NOP, 0, false, 3, 0, false};
Stage WB = {NOP, 0, false, 4, 0, false};

bool running = true;
int cycle = 1;
bool skip_fetch_this_cycle = false;

void decode(uint32_t instr, int *opcode, int *rd, int *rs, int *rt, int *imm)
{
    *opcode = (instr >> 28) & 0xF;
    if (*opcode == 10)
    { // JEQ
        *rs = (instr >> 23) & 0x1F;
        *rt = (instr >> 18) & 0x1F;
        *imm = instr & 0x3FFFF;
        if (*imm & (1 << 17))
            *imm |= 0xFFFC0000;
    }
    else if (*opcode == 5)
    { // MOVI
        *rd = (instr >> 23) & 0x1F;
        *imm = instr & 0x3FFFF; 
        if (*imm & (1 << 17))
            *imm |= 0xFFFC0000; 
        *rs = *rt = 0;
    }
    else if (*opcode == 6 || *opcode == 7)
    { // LSL, LSR
        *rd = (instr >> 23) & 0x1F;
        *rs = (instr >> 18) & 0x1F;
        *imm = instr & 0x1F; 
        *rt = 0;             
    }
    else
    {
        *rd = (instr >> 23) & 0x1F;
        *rs = (instr >> 18) & 0x1F;
        *rt = (instr >> 13) & 0x1F;
        *imm = instr & 0xFFFF;
        if (*imm & 0x8000)
            *imm |= 0xFFFF0000;
    }
}

void print_decoded(uint32_t instr)
{
    int opcode = (instr >> 28) & 0xF;
    int rd = (instr >> 23) & 0x1F;
    int rs = (instr >> 18) & 0x1F;
    int rt = (instr >> 13) & 0x1F;
    int imm = instr & 0x3FFFF;
    if (imm & (1 << 17))
        imm |= 0xFFFC0000; 

    switch (opcode)
    {
    case 0:
        printf("ADD R%d R%d R%d", rd, rs, rt);
        break;
    case 1:
        printf("SUB R%d R%d R%d", rd, rs, rt);
        break;
    case 2:
        printf("AND R%d R%d R%d", rd, rs, rt);
        break;
    case 3:
        printf("OR  R%d R%d R%d", rd, rs, rt);
        break;
    case 4:
        printf("MOV R%d R%d", rd, rs);
        break;
    case 5:
        printf("MOVI R%d %d", rd, imm);
        break;
    case 6:
        printf("LSL R%d R%d %d", rd, rs, imm);
        break;
    case 7:
        printf("LSR R%d R%d %d", rd, rs, imm);
        break;
    case 8:
        printf("MOVR R%d R%d %d", rd, rs, imm);
        break;
    case 9:
        printf("MOVM R%d R%d %d", rd, rs, imm);
        break;
    case 10:
    {
        int jeq_rs = (instr >> 23) & 0x1F;
        int jeq_rt = (instr >> 18) & 0x1F;
        printf("JEQ R%d R%d %d", jeq_rs, jeq_rt, imm);
        break;
    }
    case 11:
        printf("JMP %d", imm);
        break;
    case 12:
        printf("XORI R%d R%d %d", rd, rs, imm);
        break;
    case 13:
        printf("MUL R%d R%d R%d", rd, rs, rt);
        break;
    case 15:
        printf("NOP");
        break;
    default:
        printf("NOP");
        break;
    }
}

void flush_pipeline()
{
    EX.instr = NOP;
    EX.active = false;
    EX.flushed = true;
    MEM.instr = NOP;
    MEM.active = false;
    MEM.flushed = true;
    WB.instr = NOP;
    WB.active = false;
    WB.flushed = true;
}

void execute_instruction(uint32_t instr, int stage_pc)
{
    int opcode, rd, rs, rt, imm;
    decode(instr, &opcode, &rd, &rs, &rt, &imm);

    switch (opcode)
    {
    case 0: // ADD
        if (rd != 0)
        {
            int32_t a = registers[rs];
            int32_t b = registers[rt];
            int32_t result = a + b;
            registers[rd] = result;            
            uint8_t sreg = 0;
            uint64_t ua = (uint32_t)a;
            uint64_t ub = (uint32_t)b;
            uint64_t ures = ua + ub;
            if (ures & 0x100000000)
                sreg |= SREG_C;
            if (result == 0)
                sreg |= SREG_Z;
            if (result < 0)
                sreg |= SREG_N;
            int carry30 = ((a & 0x40000000) >> 30) + ((b & 0x40000000) >> 30);
            int carry31 = ((a & 0x80000000) >> 31) + ((b & 0x80000000) >> 31) + ((carry30 & 0x1));
            if (((carry30 >> 0) ^ (carry31 >> 0)) & 0x1)
                sreg |= SREG_V;
            if (((sreg & SREG_N) >> 3) ^ ((sreg & SREG_V) >> 2))
                sreg |= SREG_S;
            SREG = sreg;

            if (sreg & SREG_V)
                printf("\t[Overflow Detected]\n");
            if (sreg & SREG_C)
                printf("\t[Carry Detected]\n");
            if (sreg & SREG_N)
                printf("\t[Negative Detected]\n");
            printf("\tR%d = %d (ADD)\n", rd, result);
        }
        break;

    case 1: 
        if (rd != 0)
        {
            int32_t a = registers[rs];
            int32_t b = registers[rt];
            int32_t result = a - b;
            registers[rd] = result;

            uint8_t sreg = 0;
            if ((uint32_t)a < (uint32_t)b)
                sreg |= SREG_C;
            if (result == 0)
                sreg |= SREG_Z;
            if (result < 0)
                sreg |= SREG_N;
            int carry30 = ((a & 0x40000000) >> 30) - ((b & 0x40000000) >> 30);
            int carry31 = ((a & 0x80000000) >> 31) - ((b & 0x80000000) >> 31) + ((carry30 & 0x1));
            if (((carry30 >> 0) ^ (carry31 >> 0)) & 0x1)
                sreg |= SREG_V;
            if (((sreg & SREG_N) >> 3) ^ ((sreg & SREG_V) >> 2))
                sreg |= SREG_S;
            SREG = sreg;
            if (sreg & SREG_V)
                printf("\t[Overflow Detected]\n");
            if (sreg & SREG_C)
                printf("\t[Carry Detected]\n");
            if (sreg & SREG_N)
                printf("\t[Negative Detected]\n");
            printf("\tR%d = %d (SUB)\n", rd, result);
        }
        break;

    case 2: // AND
        if (rd != 0)
            registers[rd] = registers[rs] & registers[rt];
        printf("\tR%d = %d (AND)\n", rd, registers[rd]);
        break;

    case 3: // OR
        if (rd != 0)
            registers[rd] = registers[rs] | registers[rt];
        printf("\tR%d = %d (OR)\n", rd, registers[rd]);
        break;

    case 4: // MOV
        if (rd != 0)
            registers[rd] = registers[rs];
        printf("\tR%d = %d (MOV)\n", rd, registers[rd]);
        break;

    case 5: // MOVI
        if (rd != 0)
            registers[rd] = imm;
        printf("\tR%d = %d (MOVI)\n", rd, registers[rd]);
        break;

    case 6: // LSL
        if (rd != 0)
            registers[rd] = registers[rs] << imm;
        printf("\tR%d = %d (LSL)\n", rd, registers[rd]);
        break;

    case 7: // LSR
        if (rd != 0)
            registers[rd] = ((uint32_t)registers[rs]) >> imm;
        printf("\tR%d = %d (LSR)\n", rd, registers[rd]);
        break;

    case 8: // MOVR (LOAD)
        if (rd != 0) {
            int addr = registers[rs] + imm;
            if (addr < 0 || addr >= 2048) {
                printf("\tError: Memory access out of bounds at address %d\n", addr);
            } else {
                registers[rd] = memory[addr];
                printf("\tR%d = %d (LOAD)\n", rd, registers[rd]);
            }
        }
        break;

    case 9: // MOVM (STORE)
        {
            int addr = registers[rs] + imm;
            if (addr < 1024 || addr >= 2048) {
                printf("\tError: Data memory access out of bounds at address %d\n", addr);
            } else {
                memory[addr] = registers[rd];
                printf("\tMEM[%d] = %d (STORE)\n", addr, registers[rd]);
            }
        }
        break;

    case 10: // JEQ
        if (registers[rs] == registers[rt])
        {
            if (EX.remaining_cycles == 0)
            {
                PC = stage_pc + 1 + imm;
                printf("\tJEQ taken to PC = %u\n", PC);
                IF.active = ID.active = false;
                IF.instr = ID.instr = 0xFFFFFFFF;
                skip_fetch_this_cycle = true;
                flush_pipeline();
            }
            else
            {
                printf("\tJEQ condition true - waiting for EX to complete\n");
            }
        }
        else
        {
            printf("\tJEQ not taken\n");
        }
        break;

    case 11: // J
        if (EX.remaining_cycles == 0)
        {
            PC = imm;
            printf("\tJUMP to PC = %u\n", PC);
            IF.active = ID.active = false;
            IF.instr = ID.instr = 0xFFFFFFFF;
            skip_fetch_this_cycle = true;
            flush_pipeline();
        }
        else
        {
            printf("\tJUMP pending EX cycle\n");
        }
        break;

    case 12: // XORI
        if (rd != 0)
            registers[rd] = registers[rs] ^ imm;
        printf("\tR%d = %d (XORI)\n", rd, registers[rd]);
        break;

    case 13: // MUL
        if (rd != 0)
        {
            int32_t a = registers[rs];
            int32_t b = registers[rt];
            int64_t result = (int64_t)a * (int64_t)b;
            registers[rd] = (int32_t)result;
            uint8_t sreg = 0;
            if ((int32_t)result == 0)
                sreg |= SREG_Z;
            if ((int32_t)result < 0)
                sreg |= SREG_N;
            if (result > INT32_MAX || result < INT32_MIN)
                sreg |= SREG_V;
            if (((sreg & SREG_N) >> 3) ^ ((sreg & SREG_V) >> 2))
                sreg |= SREG_S;
            SREG = sreg;
            if (sreg & SREG_V)
                printf("\t[Overflow Detected]\n");
            if (sreg & SREG_N)
                printf("\t[Negative Detected]\n");
            printf("\tR%d = %d (MUL)\n", rd, registers[rd]);
        }
        break;
    }
}
void run_pipeline()
{
    while (running || IF.active || ID.active || EX.active || MEM.active || WB.active)
    {
        printf("\nCycle %d:\n", cycle);

        // Write Back
        if (WB.active || WB.flushed)
        {
            printf("WB:  ");
            if (WB.flushed)
            {
                printf("[FLUSHED]\n");
                WB.flushed = false;
            }
            else
            {
                print_decoded(WB.instr);
                printf("\n");
                int opcode, rd, rs, rt, imm;
                decode(WB.instr, &opcode, &rd, &rs, &rt, &imm);
                printf("\tWriteback: ");
                if (opcode <= 3 || opcode == 4 || opcode == 5 || opcode == 6 || opcode == 7 || opcode == 8 || opcode == 12)
                {
                    if (rd != 0)
                    {
                        printf("R%d = %d\n", rd, registers[rd]);
                    }
                    else
                    {
                        printf("R0 not written\n");
                    }
                }
                else if (opcode == 9)
                {
                    int addr = registers[rs] + imm;
                    printf("MEM[%d] = %d\n", addr, memory[addr]);
                }
            }
            WB.active = false;
        }

        // Memory
        if (MEM.active || MEM.flushed)
        {
            printf("MEM: ");
            if (MEM.flushed)
            {
                printf("[FLUSHED]\n");
                MEM.flushed = false;
            }
            else
            {
                print_decoded(MEM.instr);
                printf("\n");
                int opcode, rd, rs, rt, imm;
                decode(MEM.instr, &opcode, &rd, &rs, &rt, &imm);
                printf("\tOperands: ");
                if (opcode <= 3)
                    printf("R%d = %d, R%d = %d\n", rs, registers[rs], rt, registers[rt]);
                else if (opcode == 4)
                    printf("R%d = %d\n", rs, registers[rs]);
                else if (opcode == 5 || opcode == 12)
                    printf("IMM = %d\n", imm);
                else if (opcode == 6 || opcode == 7)
                    printf("R%d = %d, IMM = %d\n", rs, registers[rs], imm);
                else if (opcode == 8 || opcode == 9)
                    printf("R%d = %d, IMM = %d\n", rs, registers[rs], imm);
                else if (opcode == 10)
                    printf("R%d = %d, R%d = %d, IMM = %d\n", rs, registers[rs], rt, registers[rt], imm);
                else if (opcode == 11)
                    printf("IMM = %d\n", imm);
            }
            WB = MEM;
            MEM.active = false;
        }
        else
        {
            WB.active = false;
        }

        // Execute
        if (EX.active || EX.flushed)
        {
            printf("EX:  ");
            if (EX.flushed)
            {
                printf("[FLUSHED]\n");
                EX.flushed = false;
            }
            else
            {
                print_decoded(EX.instr);
                printf("\n");
                int opcode, rd, rs, rt, imm;
                decode(EX.instr, &opcode, &rd, &rs, &rt, &imm);
                printf("\tOperands: ");
                if (opcode <= 3)
                    printf("R%d = %d, R%d = %d\n", rs, registers[rs], rt, registers[rt]);
                else if (opcode == 4)
                    printf("R%d = %d\n", rs, registers[rs]);
                else if (opcode == 5 || opcode == 12)
                    printf("IMM = %d\n", imm);
                else if (opcode == 6 || opcode == 7)
                    printf("R%d = %d, IMM = %d\n", rs, registers[rs], imm);
                else if (opcode == 8 || opcode == 9)
                    printf("R%d = %d, IMM = %d\n", rs, registers[rs], imm);
                else if (opcode == 10)
                    printf("R%d = %d, R%d = %d, IMM = %d\n", rs, registers[rs], rt, registers[rt], imm);
                else if (opcode == 11)
                    printf("IMM = %d\n", imm);
                EX.remaining_cycles--;
                if (EX.remaining_cycles == 0)
                {
                    execute_instruction(EX.instr, EX.pc_snapshot);
                    MEM = EX;
                    EX.active = false;
                }
            }
        }

        // Decode
        if (ID.active)
        {
            printf("ID:  ");
            print_decoded(ID.instr);
            printf("\n");

            int opcode, rd, rs, rt, imm;
            decode(ID.instr, &opcode, &rd, &rs, &rt, &imm);

            printf("\tOperands: ");
            if (opcode <= 3)
                printf("R%d = %d, R%d = %d\n", rs, registers[rs], rt, registers[rt]);
            else if (opcode == 4)
                printf("R%d = %d\n", rs, registers[rs]);
            else if (opcode == 5 || opcode == 12)
                printf("IMM = %d\n", imm);
            else if (opcode == 6 || opcode == 7)
                printf("R%d = %d, IMM = %d\n", rs, registers[rs], imm);
            else if (opcode == 8 || opcode == 9)
                printf("R%d = %d, IMM = %d\n", rs, registers[rs], imm);
            else if (opcode == 10)
                printf("R%d = %d, R%d = %d, IMM = %d\n", rs, registers[rs], rt, registers[rt], imm);
            else if (opcode == 11)
                printf("IMM = %d\n", imm);

            ID.remaining_cycles--;
            if (ID.remaining_cycles == 0)
            {
                EX = ID;
                EX.remaining_cycles = 2;
                EX.active = true;
                EX.pc_snapshot = ID.pc_snapshot;
                ID.active = false;
            }
        }

        // Fetch
        if ((cycle % 2 == 1) && !skip_fetch_this_cycle && PC < 1024)
        {
            if (EX.flushed || MEM.flushed || WB.flushed) {
                IF.active = false;
            } else {
                uint32_t fetched = memory[PC];
                if (fetched == 0 || fetched == 0xFFFFFFFF)
                {
                    bool any_remaining = false;
                    for (int i = PC + 1; i < 1024; i++)
                    {
                        if (memory[i] != 0 && memory[i] != 0xFFFFFFFF)
                        {
                            any_remaining = true;
                            break;
                        }
                    }
                    if (!any_remaining)
                    {
                        running = false;
                    }
                    else
                    {
                        skip_fetch_this_cycle = true;
                    }
                }
                else
                {
                    IF.instr = fetched;
                    IF.active = true;
                    IF.pc_snapshot = PC;
                    printf("IF:   ");
                    print_decoded(fetched);
                    printf("\n");
                    PC++;
                }
            }
        }
        else
        {
            IF.active = false;
        }

        // Prevent IF/ID from being activated right after a flush
        if ((EX.flushed || MEM.flushed || WB.flushed)) {
            IF.active = false;
            ID.active = false;
            EX.flushed = MEM.flushed = WB.flushed = false;
        } else if (IF.active) {
            ID = IF;
            ID.remaining_cycles = 2;
            ID.active = true;
            IF.active = false;
        }

        skip_fetch_this_cycle = false;
        cycle++;
    }
    printf("\n--- Pipeline Execution Complete ---\n");
    printf("Total Clock Cycles: %d\n", cycle - 1);
}
