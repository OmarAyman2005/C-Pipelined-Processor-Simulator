#include "parser.h"
#include "memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int get_opcode(const char *op)
{
    if (strcmp(op, "ADD") == 0)
        return 0;
    if (strcmp(op, "SUB") == 0)
        return 1;
    if (strcmp(op, "AND") == 0)
        return 2;
    if (strcmp(op, "OR") == 0)
        return 3;
    if (strcmp(op, "MOV") == 0)
        return 4;
    if (strcmp(op, "MOVI") == 0)
        return 5;
    if (strcmp(op, "LSL") == 0)
        return 6;
    if (strcmp(op, "LSR") == 0)
        return 7;
    if (strcmp(op, "MOVR") == 0)
        return 8;
    if (strcmp(op, "MOVM") == 0)
        return 9;
    if (strcmp(op, "JEQ") == 0)
        return 10;
    if (strcmp(op, "JMP") == 0)
        return 11;
    if (strcmp(op, "XORI") == 0)
        return 12;
    if (strcmp(op, "MUL") == 0)
        return 13;
    if (strcmp(op, "NOP") == 0)
        return 15;
    return -1;
}

int parse_immediate(const char *token)
{
    if (strncmp(token, "0x", 2) == 0 || strncmp(token, "0X", 2) == 0)
        return (int)strtol(token, NULL, 16);
    else if (strncmp(token, "0b", 2) == 0 || strncmp(token, "0B", 2) == 0)
        return (int)strtol(token + 2, NULL, 2);
    else
        return atoi(token);
}

int parse_assembly(const char *filename)
{
    FILE *file = fopen(filename, "r");
    if (!file)
        return -1;

    char line[64];
    int idx = 0;

    while (fgets(line, sizeof(line), file))
    {
        if (line[0] == '#' || strlen(line) < 2)
            continue;
        if (idx >= 1024)
        {
            printf("Error: Instruction memory overflow (max 1024 instructions)\n");
            break;
        }

        char *op = strtok(line, " \n");
        int opcode = get_opcode(op);
        uint32_t instr = (opcode & 0xF) << 28;

        int rd = 0, rs = 0, rt = 0, imm = 0;

        switch (opcode)
        {
        case 0:
        case 1:
        case 2:
        case 3:
        case 13: // R-type
            rd = atoi(strtok(NULL, "R ,\n"));
            rs = atoi(strtok(NULL, "R ,\n"));
            rt = atoi(strtok(NULL, "R ,\n"));
            instr |= (rd & 0x1F) << 23 | (rs & 0x1F) << 18 | (rt & 0x1F) << 13;
            break;

        case 4: // MOV
            rd = atoi(strtok(NULL, "R ,\n"));
            rs = atoi(strtok(NULL, "R ,\n"));
            instr |= (rd & 0x1F) << 23 | (rs & 0x1F) << 18;
            break;

        case 5: // MOVI
            rd = atoi(strtok(NULL, "R ,\n"));
            char *imm_token = strtok(NULL, " \n");
            imm = parse_immediate(imm_token);
            /*if (imm > 131071 || imm < -131072)
            {
                printf("Error: Immediate value %d out of MOVI 18-bit signed range [-131072, 131071]\n", imm);
                exit(1);
            }*/
            instr |= (rd & 0x1F) << 23 | (imm & 0x3FFFF);

            break;

        case 6:
        case 7: // LSL,LSR
            rd = atoi(strtok(NULL, "R ,\n"));
            rs = atoi(strtok(NULL, "R ,\n"));
            char *imm_token67 = strtok(NULL, " \n");
            imm = parse_immediate(imm_token67);
            instr |= (rd & 0x1F) << 23 | (rs & 0x1F) << 18 | (imm & 0x1F);
            break;

        case 8:
        case 9: // MOVR,MOVM
            rd = atoi(strtok(NULL, "R ,\n"));
            rs = atoi(strtok(NULL, "R ,\n"));
            char *imm_token89 = strtok(NULL, " \n");
            imm = parse_immediate(imm_token89);
            instr |= (rd & 0x1F) << 23 | (rs & 0x1F) << 18 | (imm & 0xFFFF);
            break;

        case 10: // JEQ
        {
            char *rs_token = strtok(NULL, "R ,\n");
            char *rt_token = strtok(NULL, "R ,\n");
            char *imm_token = strtok(NULL, " \n");

            rs = rs_token ? atoi(rs_token) : 0;
            rt = rt_token ? atoi(rt_token) : 0;
            imm = imm_token ? parse_immediate(imm_token) : 0;

            instr |= (rs & 0x1F) << 23 | (rt & 0x1F) << 18 | (imm & 0x3FFFF);
            break;
        }

        case 11: // JMP
        {
            char *imm_token = strtok(NULL, " \n");
            imm = parse_immediate(imm_token);
            instr |= (imm & 0xFFFFFF);
            break;
        }

        case 12: // XORI
            rd = atoi(strtok(NULL, "R ,\n"));
            rs = atoi(strtok(NULL, "R ,\n"));
            char *imm_token12 = strtok(NULL, " \n");
            imm = parse_immediate(imm_token12);
            instr |= (rd & 0x1F) << 23 | (rs & 0x1F) << 18 | (imm & 0xFFFF);
            break;
        }

        memory[idx++] = instr;
    }

    fclose(file);
    return 0;
}
