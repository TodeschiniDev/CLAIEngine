#pragma once
#include <cstdint>

// Sorteio com semente (splitmix64). Faz parte do estado: copiar o estado copia o sorteio.
struct Sorteio {
    uint64_t s = 1;

    uint64_t proximo() {
        uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }

    // Numero em [0, 1), 53 bits.
    double real01() { return double(proximo() >> 11) * (1.0 / 9007199254740992.0); }
};
