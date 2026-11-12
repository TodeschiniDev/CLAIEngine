// Testes da partida inteira: ajustes.lua, fim, textos por idioma, ceu que muda, menus.
#include "apoio.h"
#include "cena.h"
#include "menu.h"
#include <filesystem>
#include <cmath>
#include <fstream>

namespace {

void rodar(Jogo& j, const char* codigo) { j.scripts.rodar_texto(codigo, "t.lua", j.mundo); }

// Pasta de jogo de mentira, com ou sem ajustes.lua.
std::string pasta_de_jogo(const char* nome, const char* ajustes) {
    std::string p = std::string(CLAI_FOTOS_FALHAS) + "/" + nome;
    std::filesystem::create_directories(p);
    std::ofstream(p + "/comportamentos.lua") << "comportamento('v', function(eu) "
                                                "jogo.impulso(eu, jogo.ajuste('VELOCIDADE'), 0, 0) end)";
    std::ofstream(p + "/fase.lua") << "chao {} esfera { nome = 'a', y = 0.5, comportamento = 'v' }";
    if (ajustes) std::ofstream(p + "/ajustes.lua") << ajustes;
    else std::filesystem::remove(p + "/ajustes.lua");
    return p;
}

}  // namespace

void testes_partida() {
    teste("ajustes.lua: o jogo le, e mudar muda a impressao da fase", [] {
        Jogo a, b;
        carregar(a, pasta_de_jogo("ajustes_a", "ajustes { VELOCIDADE = 1 }"));
        carregar(b, pasta_de_jogo("ajustes_b", "ajustes { VELOCIDADE = 2 }"));
        avancar_um(a), avancar_um(b);
        checar(b.mundo.fisica.velocidade(achar(b.mundo, "a")->corpo).x > a.mundo.fisica.velocidade(achar(a.mundo, "a")->corpo).x,
               "ajuste nao chegou ao comportamento");
        checar(a.gravacao.fase != b.gravacao.fase, "replay nao perceberia ajustes diferentes");
    });
    teste("ajuste com nome errado explica", [] {
        Jogo j;
        std::string e = erro_de([&] {
            carregar(j, pasta_de_jogo("ajustes_c", "ajustes { VELOCIDAD = 1 }"));
            avancar_um(j);
        });
        checar(contem(e, "ajuste 'VELOCIDADE' nao existe"), e);
    });
    teste("jogo.fim: vale o primeiro, entra na foto e na impressao", [] {
        Jogo j;
        rodar(j, "comportamento('f', function(eu) local p = jogo.passo() "
                 "if p == 3 then jogo.fim('amanheceu') end if p == 5 then jogo.fim('apagou') end end) "
                 "chao {} caixa { nome = 'f', y = 0.5, parado = true, comportamento = 'f' }");
        j.mundo.carregando = false;
        Foto f = fotografar(j.mundo);
        for (int i = 0; i < 8; i++) avancar_um(j);
        checar(j.mundo.estado.fim == "amanheceu", "fim: " + j.mundo.estado.fim);
        checar(contem(j.mundo.registro.ultimas(3), "fim da partida: amanheceu"), j.mundo.registro.ultimas(3));
        uint64_t com_fim = impressao(j.mundo);
        restaurar(j.mundo, f);
        checar(j.mundo.estado.fim.empty() && impressao(j.mundo) != com_fim, "restaurar nao desfez o fim");
    });
    teste("textos por idioma: cai no portugues, depois na chave", [] {
        Jogo j;
        rodar(j, "textos { pt = { a = 'Amanheceu', b = 'Só pt' }, en = { a = 'Dawn' } }");
        j.mundo.textos.idioma = "en";
        checar(j.mundo.textos("a") == "Dawn" && j.mundo.textos("b") == "Só pt" && j.mundo.textos("c") == "c", "traducao");
        checar(j.mundo.textos.tem("b") && !j.mundo.textos.tem("c"), "tem()");
    });
    teste("ceu muda com o tempo e luz de objeto sumido apaga", [] {
        Jogo j;
        rodar(j, "ambiente { ceu = { 0, 0, 0 }, luz_geral = 0 } mudar_ambiente { de = 1, ate = 3, ceu = { 1, 0.5, 0 }, "
                 "luz_geral = 0.4 } chao {} esfera { nome = 'l', y = 1 } luz { objeto = 'l' } luz { x = 1 }");
        j.mundo.carregando = false;
        checar(montar_luz(j.mundo).ceu[0] == 0 && montar_luz(j.mundo).n_pontos == 2, "comeco");
        j.mundo.estado.passo = 120;  // 2 s: metade
        Iluminacao l = montar_luz(j.mundo);
        checar(std::fabs(l.ceu[0] - 0.5f) < 1e-5f && std::fabs(l.luz_geral - 0.2f) < 1e-5f, "metade: " + num(l.ceu[0]));
        j.mundo.estado.passo = 600;
        checar(montar_luz(j.mundo).ceu[1] == 0.5f, "fim");
        j.mundo.a_destruir.push_back("l");
        aplicar_pedidos(j.mundo);
        checar(montar_luz(j.mundo).n_pontos == 1, "luz do objeto sumido continuou acesa");
    });
    teste("menus: inicio, pausa e fim pelos controles", [] {
        Jogo j;
        rodar(j, "menu_inicial { titulo = 'titulo', opcoes = { { 'um', 'jogadores 1' }, { 'dois', 'jogadores 2' } } }");
        Menus m;
        m.abrir_inicio(j.mundo.menu_inicial);
        checar(m.descrever(j.mundo.textos) == "titulo: [um] dois Sair", m.descrever(j.mundo.textos));
        Controles c;
        c.menu_baixo = true;
        m.tratar(c);
        c = Controles{}, c.confirmar = true;
        checar(m.tratar(c) == "jogar jogadores 2" && !m.aberto(), "escolha do inicio");
        m.abrir_pausa();
        c = Controles{}, c.menu_cima = true;
        m.tratar(c);  // volta do primeiro para o ultimo
        checar(m.descrever(j.mundo.textos) == "Pausado: Continuar Recomeçar [Sair]", m.descrever(j.mundo.textos));
        c = Controles{}, c.pausar = true;
        checar(m.tratar(c) == "continuar" && !m.aberto(), "pausa nao fechou com a mesma tecla");
        m.abrir_fim("amanheceu");
        checar(m.escolher(1) == "inicio", "fim: jogar de novo");
        Fonte f;
        f.carregar(CLAI_FONTE);
        m.abrir_fim("amanheceu");
        Tela t = m.desenhar(j.mundo.textos, f, 640, 400);
        checar(t.textos.size() == 3 && t.textos[1].texto == "> Jogar de novo <", "desenho do menu");
    });
}
