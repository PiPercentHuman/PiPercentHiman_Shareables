/* beacon.exe <seed> <inputs>  ->  prints the final checksum (the behaviour test compares this) */
#include <stdio.h>
#include <stdlib.h>
#include "beacon.h"

int main(int argc, char **argv)
{
    uint32_t seed = argc > 1 ? (uint32_t)strtoul(argv[1], 0, 10) : 1u;
    const char *inputs = argc > 2 ? argv[2] : "";
    printf("%08x\n", play(seed, inputs));
    return 0;
}
