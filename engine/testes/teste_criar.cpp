// Testes de criar e destruir objetos durante a partida (inclusive voltando no tempo).
#include "apoio.h"
#include <algorithm>
#include <cmath>

namespace {

// Uma "fabrica" solta esferas de tempos em tempos; cada esfera some sozinha depois de pousar.
const char* FABRICA = R"(
comportamento("fabrica", function(eu)
  local p = jogo.passo()
  if p % 40 == 10 then
    jogo.criar("esfera", { x = (p % 7) - 3, y = 6, z = (p % 5) - 2, raio = 0.3, comportamento = "efemera" })
  end
end)
comportamento("efemera", function(eu)
  if jogo.no_chao(eu) and jogo.sorteio() < 0.05 then jogo.destruir(eu) end
end)
semente(5)
chao {}
caixa { nome = "fabrica", y = 0.5, parado = true, comportamento = "fabrica" }
caixa { nome = "pedra", x = 1, y = 0.5, z = 1 }
)";

void preparar(Jogo& j) {
    j.scripts.rodar_texto(FABRICA, "fabrica.lua", j.mundo);
    j.mundo.carregando = false;
}

void avancar(Jogo& j, int n) {
    for (int i = 0; i < n; i++) avancar_um(j);
}

uint64_t sem_voltar(int passos) {
    Jogo j;
    preparar(j);
    avancar(j, passos);
    return impressao(j.mundo);
}

}  // namespace

// Usada no --impressao: Windows e Linux precisam dar o mesmo numero.
uint64_t impressao_criar() { return sem_voltar(600); }

void testes_criar() {
    teste("objetos nascem e somem durante a partida", [] {
        Jogo j;
        preparar(j);
        size_t inicio = j.mundo.estado.objetos.size(), maior = inicio;
        for (int i = 0; i < 600; i++) {
            avancar_um(j);
            maior = std::max(maior, j.mundo.estado.objetos.size());
        }
        checar(j.mundo.estado.criados == 15, "criados: " + std::to_string(j.mundo.estado.criados));
        checar(maior > inicio && j.mundo.estado.objetos.size() < inicio + 15, "nao nasceu ou nao sumiu nenhum");
        checar(!j.mundo.estado.corpos_livres.empty() || j.mundo.estado.proximo_corpo < 20, "numeros de corpo nao reaproveitados");
    });
    teste("voltar antes de criar: objetos criados depois somem e nascem de novo iguais", [] {
        Jogo j;
        preparar(j);
        avancar(j, 100);
        Foto f = fotografar(j.mundo);
        avancar(j, 250);
        restaurar(j.mundo, f);
        checar(j.mundo.estado.passo == 100, "passo errado");
        avancar(j, 500);
        checar(impressao(j.mundo) == sem_voltar(600), "partida com volta no tempo deu outro resultado");
    });
    teste("voltar depois de destruir: objetos destruidos voltam", [] {
        Jogo j;
        preparar(j);
        avancar(j, 300);
        Foto f = fotografar(j.mundo);
        size_t antes = j.mundo.estado.objetos.size();
        avancar(j, 200);
        restaurar(j.mundo, f);
        checar(j.mundo.estado.objetos.size() == antes, "numero de objetos nao voltou");
        avancar(j, 300);
        checar(impressao(j.mundo) == sem_voltar(600), "partida com volta no tempo deu outro resultado");
    });
    teste("restaurar a mesma foto duas vezes da a mesma fisica", [] {
        Jogo a, b;
        preparar(a);
        avancar(a, 250);
        Foto f = fotografar(a.mundo);
        preparar(b);
        avancar(b, 40);
        restaurar(a.mundo, f);
        restaurar(b.mundo, f);
        avancar(a, 200);
        avancar(b, 200);
        checar(impressao(a.mundo) == impressao(b.mundo), "historias diferentes, mesma foto, resultados diferentes");
    });
    teste("criar e destruir com erro explica", [] {
        Jogo j;
        preparar(j);
        std::string e = erro_de([&] { j.scripts.rodar_texto("jogo.criar('piramide', {})", "t.lua", j.mundo); });
        checar(contem(e, "aceita \"caixa\" ou \"esfera\""), e);
        e = erro_de([&] { j.scripts.rodar_texto("caixa { nome = 'x' }", "t.lua", j.mundo); });
        checar(contem(e, "durante a partida, crie com jogo.criar(\"caixa\""), e);
        e = erro_de([&] { j.scripts.rodar_texto("jogo.criar('caixa', { nome = 'pedra' })", "t.lua", j.mundo); });
        checar(contem(e, "ja existe um objeto chamado 'pedra'"), e);
    });
}

void testes_posicionar() {
    teste("posicionar leva o objeto parado e vale na volta no tempo", [] {
        Jogo j;
        preparar(j);
        j.scripts.rodar_texto("jogo.posicionar(jogo.achar('pedra'), 2, 3, -1)", "t.lua", j.mundo);
        Vetor p = j.mundo.fisica.posicao(achar(j.mundo, "pedra")->corpo);
        checar(std::abs(p.x - 2) < 1e-5 && std::abs(p.y - 3) < 1e-5 && std::abs(p.z + 1) < 1e-5, "posicao errada");
        Foto f = fotografar(j.mundo);
        avancar(j, 100);
        uint64_t a = impressao(j.mundo);
        restaurar(j.mundo, f);
        avancar(j, 100);
        checar(impressao(j.mundo) == a, "volta no tempo deu outro resultado");
    });
}
