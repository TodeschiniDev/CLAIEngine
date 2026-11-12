// Incluido a forca antes de cada arquivo do Recast/Detour (como o lua_ajuste.h no Lua).
// O qsort nao e estavel e cada sistema o implementa de um jeito: com itens empatados, Windows e Linux
// sairiam em ordens diferentes (mapa de caminhos diferente). Aqui ele vira uma ordenacao estavel e igual em todos.
#pragma once
#include <stdlib.h>
#include <string.h>

static inline void clai_ordenar_estavel(void* base, size_t n, size_t tam, int (*comparar)(const void*, const void*)) {
    unsigned char* b = (unsigned char*)base;
    unsigned char guarda[64];
    if (tam > sizeof guarda) abort();
    for (size_t i = 1; i < n; i++) {  // insercao: estavel; as listas do Recast sao curtas
        memcpy(guarda, b + i * tam, tam);
        size_t j = i;
        while (j > 0 && comparar(b + (j - 1) * tam, guarda) > 0) {
            memcpy(b + j * tam, b + (j - 1) * tam, tam);
            j--;
        }
        memcpy(b + j * tam, guarda, tam);
    }
}
#define qsort clai_ordenar_estavel
