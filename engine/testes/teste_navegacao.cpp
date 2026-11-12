// Testes de caminhos (navegacao{} e jogo.rumo): contornar um muro, repetir igual, voltar no tempo.
#include "apoio.h"
#include <cmath>

namespace {

// Um muro de caixas paradas entre o andarilho e o destino: ele precisa dar a volta.
const char* MURO = R"(
comportamento("andarilho", function(eu)
  local dx, dz, falta = jogo.rumo(eu, 3, 0.5, 0)
  local vx, _, vz = jogo.velocidade(eu)
  if dx == nil or falta < 0.2 then jogo.impulso(eu, -vx, 0, -vz) return end
  jogo.impulso(eu, dx * 2 - vx, 0, dz * 2 - vz)
end)
semente(3)
chao {}
navegacao { raio = 0.35, tamanho = 8 }
for z = -2, 2 do caixa { nome = "muro_" .. z, x = 0, y = 0.5, z = z, parado = true } end
esfera { nome = "andarilho", x = -3, y = 0.3, z = 0.2, raio = 0.3, comportamento = "andarilho" }
)";

void preparar(Jogo& j, const char* fase = MURO) {
    j.scripts.rodar_texto(fase, "muro.lua", j.mundo);
    j.mundo.carregando = false;
    construir_navegacao(j.mundo);
}

void avancar(Jogo& j, int n) {
    for (int i = 0; i < n; i++) avancar_um(j);
}

Vetor onde(Jogo& j, const char* nome) { return j.mundo.fisica.posicao(achar(j.mundo, nome)->corpo); }

}  // namespace

// Usada no --impressao: o mapa e a caminhada precisam dar o mesmo numero em Windows e Linux.
uint64_t impressao_navegacao() {
    Jogo j;
    preparar(j);
    avancar(j, 600);
    return impressao(j.mundo) ^ j.mundo.navegacao.impressao();
}

void testes_navegacao() {
    teste("mapa de caminhos feito ao carregar", [] {
        Jogo j;
        preparar(j);
        checar(j.mundo.navegacao.pronta() && j.mundo.navegacao.poligonos() > 0, "mapa nao foi feito");
        checar(contem(j.mundo.registro.ultimas(5), "mapa de caminhos"), j.mundo.registro.ultimas(5));
    });
    teste("caminho contorna o muro", [] {
        Jogo j;
        preparar(j);
        std::string r = responder(j, "caminho andarilho 3 0.5 0");
        auto pts = j.mundo.navegacao.caminho(onde(j, "andarilho"), {3, 0.5, 0});
        checar(pts.size() >= 3, "caminho reto atravessaria o muro: " + r);
        for (const Vetor& p : pts)
            checar(std::fabs(p.x) > 0.5 + 0.3 || std::fabs(p.z) > 2.5 + 0.3, "ponto dentro ou rente ao muro: " + r);
    });
    teste("andarilho chega ao destino dando a volta", [] {
        Jogo j;
        preparar(j);
        double maior_z = 0;
        for (int i = 0; i < 900; i++) avancar_um(j), maior_z = std::fmax(maior_z, std::fabs(onde(j, "andarilho").z));
        Vetor p = onde(j, "andarilho");
        checar(std::fabs(p.x - 3) < 0.4 && std::fabs(p.z) < 0.4, "parou em x=" + num(p.x) + " z=" + num(p.z));
        checar(maior_z > 2.5, "nao deu a volta no muro (maior |z| " + num(maior_z) + ")");
    });
    teste("caminhada repete igual, inclusive voltando no tempo", [] {
        Jogo a, b;
        preparar(a), preparar(b);
        checar(a.mundo.navegacao.impressao() == b.mundo.navegacao.impressao(), "mapa saiu diferente");
        avancar(a, 300);
        avancar(b, 120);
        Foto f = fotografar(b.mundo);
        avancar(b, 100);
        restaurar(b.mundo, f);
        avancar(b, 180);
        checar(impressao(a.mundo) == impressao(b.mundo), "voltar no tempo mudou a caminhada");
    });
    teste("jogo.perto lista quem esta perto, na ordem dos objetos", [] {
        Jogo j;
        preparar(j, "comportamento('olho', function(eu) local t = {} "
                    "for _, o in ipairs(jogo.perto(eu, 2)) do t[#t + 1] = jogo.nome(o) end "
                    "jogo.registrar('perto: ' .. table.concat(t, ' ')) end) "
                    "chao {} caixa { nome = 'longe', x = 5, y = 0.5, parado = true } "
                    "caixa { nome = 'b', x = 1, y = 0.5, parado = true } "
                    "esfera { nome = 'olho', y = 0.5, comportamento = 'olho', parado = true } "
                    "caixa { nome = 'a', x = -1.5, y = 0.5, parado = true }");
        avancar_um(j);
        checar(contem(j.mundo.registro.ultimas(1), "perto: b a"), j.mundo.registro.ultimas(1));
    });
    teste("jogo.no_feixe: o feixe do farol passa pelo objeto e depois sai", [] {
        Jogo j;
        preparar(j, "comportamento('alvo', function(eu) jogo.definir(eu, 'luz', jogo.no_feixe(eu) and 1 or 0) end) "
                    "chao {} farol { y = 5, alcance = 30, giro = 1, abertura = 0.3, inclinacao = -0.6 } "
                    "esfera { nome = 'alvo', x = 7, y = 0.5, z = 0, parado = true, comportamento = 'alvo' } "
                    "esfera { nome = 'longe', x = 60, y = 0.5, z = 0, parado = true, comportamento = 'alvo' }");
        avancar_um(j);  // passo 0: o feixe aponta para +x, descendo: pega o alvo a 7 m
        checar(achar(j.mundo, "alvo")->valores["luz"].numero == 1, "feixe apontado para o alvo nao acertou");
        checar(achar(j.mundo, "longe")->valores["luz"].numero == 0, "acertou alem do alcance");
        avancar(j, 180);  // 3 s a 1 rad/s: o feixe virou para o outro lado
        checar(achar(j.mundo, "alvo")->valores["luz"].numero == 0, "feixe virado para o outro lado ainda acerta");
    });
    teste("jogo.no_feixe: farol preso a objeto, uma volta inteira pega o alvo uma vez", [] {
        Jogo j;
        preparar(j, "comportamento('alvo', function(eu) if jogo.no_feixe(eu) then "
                    "jogo.definir(eu, 'vezes', jogo.valor(eu, 'vezes', 0) + 1) end end) "
                    "chao {} caixa { nome = 'lampada', y = 5.3, parado = true } "
                    "farol { objeto = 'lampada', alcance = 45, giro = 0.6, abertura = 0.4, inclinacao = -0.5 } "
                    "esfera { nome = 'alvo', x = -10, y = 0.35, z = 8.3, parado = true, comportamento = 'alvo' }");
        avancar(j, 630);  // 10,5 s: uma volta a 0,6 rad/s
        double vezes = achar(j.mundo, "alvo")->valores["vezes"].numero;
        checar(vezes > 40 && vezes < 200, "passos no feixe em uma volta: " + num(vezes));
    });
    teste("erros claros de navegacao", [] {
        Jogo j;
        std::string e = erro_de([&] {
            preparar(j, "comportamento('x', function(eu) jogo.rumo(eu, 0, 0, 0) end) chao {} "
                        "esfera { nome = 'a', y = 1, comportamento = 'x' }");
            avancar_um(j);
        });
        checar(contem(e, "navegacao{}"), e);
        Jogo k;
        e = erro_de([&] { preparar(k, "navegacao { raio = 0.3 }"); });
        checar(contem(e, "objetos parados"), e);
    });
}
