#include <stdio.h>
#include "parser.h"
#include "pipeline.h"
#include "memory.h"
#include "registers.h"

int main()
{
    init_registers();
    init_memory();

    if (parse_assembly("input.asm") != 0)
    {
        printf("Failed to parse input.asm\n");

        return 1;
    }

    run_pipeline();

    print_registers();
    print_memory();
    return 0;
}
