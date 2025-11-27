#ifndef PROCGEN_H
#define PROCGEN_H

#include <stdint.h>
#include <stddef.h>

extern uint32_t hash32(uint32_t seed, const void* data, size_t length);

#ifdef PROCGEN_IMPLEMENTATION

uint32_t hash32(uint32_t seed, const void* data, size_t length) {
    // https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function
    uint32_t hash = 0x811c9dc5 ^ seed;
    for (size_t i = 0; i < length; i++) {
        hash ^= ((uint8_t*) data)[i];
        hash *= 0x01000193;
    }
    return hash;
}

#endif // PROCGEN_IMPLEMENTATION
#endif // PROCGEN_H
