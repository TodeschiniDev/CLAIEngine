#pragma once
#include <cstdint>

// Sorteio com seed (splitmix64). Faz parte do estado: copiar o estado copia o sorteio.
struct Rng {
    uint64_t s = 1;

    uint64_t next() {
        uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }

    // Numero em [0, 1), 53 bits.
    double real01() { return double(next() >> 11) * (1.0 / 9007199254740992.0); }
};
