#pragma once
#include "mundo.h"
#include <memory>
#include <string>
#include <vector>

// Caixa de som (miniaudio). Unica porta de entrada para ele: nada fora de som.cpp inclui o miniaudio.
// Sem caixa de som (ou nos testes): abrir() devolve o motivo e tocar() nao faz nada.
class Som {
public:
    Som();
    ~Som();
    Som(const Som&) = delete;
    Som& operator=(const Som&) = delete;

    std::string abrir();  // vazio se abriu
    // Troca as receitas (partida nova): para tudo, gera os sons e comeca os que repetem.
    void receitas(const std::vector<ReceitaSom>& r);
    void tocar(const std::string& nome);
    void volume_geral(float v);  // 0 a 1

private:
    struct Dados;
    std::unique_ptr<Dados> d;
};
