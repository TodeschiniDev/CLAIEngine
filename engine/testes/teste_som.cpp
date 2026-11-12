// Testes de som sem caixa de som: receitas, sons gerados (medidos em numeros) e jogo.som.
#include "apoio.h"
#include "sintese.h"
#include "som.h"
#include <cmath>

namespace {

const char* SINO = R"(
som { nome = "sino", frequencia = 440, duracao = 1, volume = 0.2 }
som { nome = "mar", tipo = "ruido", duracao = 2, volume = 0.05, suave = 0.97, repetir = true }
comportamento("sineiro", function(eu)
  if jogo.passo() % 30 == 0 then jogo.som("sino") end
end)
chao {}
caixa { nome = "s", y = 0.5, parado = true, comportamento = "sineiro" }
)";

// Quanto o som "treme" de uma amostra para a outra (agudo treme mais), relativo ao volume.
double aspereza(const std::vector<float>& a) {
    double s = 0;
    for (size_t i = 1; i < a.size(); i++) s += std::fabs(double(a[i]) - a[i - 1]);
    return s / double(a.size()) / volume_medio(a);
}

}  // namespace

void testes_som() {
    teste("som{} e jogo.som: anota o que tocou", [] {
        Jogo j;
        j.scripts.rodar_texto(SINO, "sino.lua", j.mundo);
        j.mundo.carregando = false;
        for (int i = 0; i < 61; i++) avancar_um(j);
        checar(j.mundo.receitas_som.size() == 2 && j.mundo.sons_pendentes.size() == 3, "sons pendentes errados");
        std::string r = responder(j, "sons");
        checar(contem(r, "passo 0 sino; passo 30 sino; passo 60 sino"), r);
    });
    teste("tom: duracao, volume e se apaga", [] {
        ReceitaSom r;
        r.frequencia = 440, r.duracao = 1, r.volume = 0.2;
        auto a = sintetizar(r);
        checar(a.size() == size_t(TAXA_SOM), "amostras: " + std::to_string(a.size()));
        float pico = 0, fim = 0;
        for (size_t i = 0; i < a.size(); i++) pico = std::fmax(pico, std::fabs(a[i])), fim = i > a.size() * 9 / 10 ? std::fmax(fim, std::fabs(a[i])) : fim;
        checar(pico <= 0.2f && pico > 0.15f && fim < 0.02f, "pico " + num(pico) + " fim " + num(fim));
    });
    teste("ruido: suave e mais grave; laco emenda sem estalo", [] {
        ReceitaSom r;
        r.tipo = "ruido", r.duracao = 2, r.volume = 0.1, r.repetir = true, r.suave = 0.5;
        auto chiado = sintetizar(r);
        r.suave = 0.97;
        auto mar = sintetizar(r);
        checar(aspereza(mar) < aspereza(chiado) / 3, "suave nao abafou");
        double salto = std::fabs(double(mar.front()) - mar.back()), tipico = aspereza(mar) * volume_medio(mar);
        checar(salto < tipico * 4, "estalo na emenda: " + num(salto) + " (tipico " + num(tipico) + ")");
        checar(volume_medio(mar) > 0.02 && volume_medio(mar) < 0.04, "volume do mar " + num(volume_medio(mar)));
    });
    teste("erros claros de som", [] {
        Jogo j;
        j.scripts.rodar_texto("comportamento('x', function(eu) jogo.som('nada') end) chao {} "
                              "caixa { nome = 'x', y = 1, comportamento = 'x' }", "f.lua", j.mundo);
        j.mundo.carregando = false;
        std::string e = erro_de([&] { avancar_um(j); });
        checar(contem(e, "nao ha som chamado 'nada'"), e);
        e = erro_de([&] { j.scripts.rodar_texto("som { nome = 'a' }", "f.lua", j.mundo); });
        checar(contem(e, "som{} so pode aparecer na fase"), e);
    });
    teste("sem caixa de som aberta, tocar nao quebra", [] {
        Som s;
        ReceitaSom r;
        r.nome = "a";
        s.receitas({r});
        s.tocar("a");
        s.tocar("inexistente");
    });
}
