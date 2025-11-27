#include <stdio.h>
#include <stdint.h>

#define PROCGEN_IMPLEMENTATION
#include "procgen.h"

int32_t main(void) {
    int32_t x = 32;
    uint32_t hash = hash32(1, &x, sizeof(int32_t));
    printf("0x%.8x\n", hash);

    return 0;
}
