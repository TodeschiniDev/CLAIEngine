// Testes de imagem: cena, fotos de teste (placa simulada), controles.
#include "apoio.h"
#include "cena.h"
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {

const int TOLERANCIA_CANAL = 2;          // mesma margem do prototipo 3 (medido: 0)
const double TOLERANCIA_PIXELS = 0.005;

std::unique_ptr<Jogo> partida() {
    std::string erro;
    auto j = nova_partida(CLAI_TESTES_DADOS, erro);
    checar(j != nullptr, erro);
    return j;
}

struct Camara {
    Video video{Video::Modo::teste};
    MalhasDaCena malhas;
    Camara() {
        video.carregar_shaders(CLAI_SHADERS_BIN "/cena.vert.spv", CLAI_SHADERS_BIN "/cena.frag.spv");
        malhas.cubo = video.enviar(cubo());
        malhas.esfera = video.enviar(esfera());
        video.carregar_tela(CLAI_SHADERS_BIN "/tela.vert.spv", CLAI_SHADERS_BIN "/tela.frag.spv", CLAI_FONTE);
    }
};
Camara& camara() {
    static Camara c;
    return c;
}

// Noite de teste: escuro, nevoa, luz presa a uma esfera e um farol girando.
const char* NOITE = R"(
ambiente { ceu = { 0.02, 0.03, 0.06 }, nevoa_inicio = 6, nevoa_fim = 28, luz_geral = 0.06, sol = 0.04 }
chao { cor = { 0.1, 0.14, 0.2 } }
caixa { nome = "torre", y = 2, tamanho = 1, parado = true, cor = { 0.8, 0.8, 0.75 } }
esfera { nome = "lanterna", x = -3, y = 0.4, z = 2, raio = 0.4, cor = { 0.9, 0.7, 0.3 } }
caixa { nome = "c1", x = 4, y = 0.5, z = 1, cor = { 0.6, 0.5, 0.4 } }
caixa { nome = "c2", x = -2, y = 0.5, z = -4, cor = { 0.6, 0.5, 0.4 } }
luz { objeto = "lanterna", alcance = 5, intensidade = 1.5 }
farol { y = 3.2, alcance = 30, intensidade = 3, giro = 0.8 }
)";

// Painel com acento, sobre a noite: o tanque fica escondido debaixo do chao.
const char* PAINEL = R"(
caixa { nome = "tanque", y = -5, parado = true, valores = { oleo = 60 } }
painel { objeto = "tanque", valor = "oleo", rotulo = "Óleo do farol", maximo = 100 }
)";

// cena: 0 = fase de teste (dados/), 1 = noite, 2 = noite com painel
Imagem foto_no_passo(long passos, int cena = 0) {
    std::unique_ptr<Jogo> j;
    if (cena > 0) {
        j = std::make_unique<Jogo>();
        j->scripts.rodar_texto(NOITE, "noite.lua", j->mundo);
        if (cena == 2) j->scripts.rodar_texto(PAINEL, "painel.lua", j->mundo);
        j->mundo.carregando = false;
    } else {
        j = partida();
    }
    for (long i = 0; i < passos; i++) avancar_um(*j);
    return camara().video.foto(320, 200, Vista{}, montar_cena(j->mundo, camara().malhas), montar_luz(j->mundo),
                               montar_tela(j->mundo, 320, 200));
}

const struct {
    const char* nome;
    long passo;
    int cena;
} FOTOS[] = {{"fase_inicio", 0, 0}, {"fase_passo_300", 300, 0}, {"noite_0", 0, 1}, {"noite_60", 60, 1}, {"painel", 0, 2}};

void conferir_foto(const std::string& nome, long passo, int noite) {
    Imagem atual = foto_no_passo(passo, noite);
    Imagem ref = ler_png(CLAI_TESTES_FOTOS "/" + nome + ".png");
    checar(!ref.rgba.empty(), "falta a referencia fotos/" + nome + ".png (rode testes --atualizar-fotos)");
    Diferenca d = comparar(atual, ref, TOLERANCIA_CANAL);
    if (d.pixels <= int(TOLERANCIA_PIXELS * ref.largura * ref.altura)) return;
    std::filesystem::create_directories(CLAI_FOTOS_FALHAS);
    salvar_png(CLAI_FOTOS_FALHAS "/" + nome + "_atual.png", atual);
    if (!d.mapa.rgba.empty()) salvar_png(CLAI_FOTOS_FALHAS "/" + nome + "_diferenca.png", d.mapa);
    throw std::runtime_error(std::to_string(d.pixels) + " pixels diferentes; veja build/fotos_falhas/" + nome + "_*.png");
}

}  // namespace

int fotos_de_referencia(const std::string& modo) {
        std::filesystem::create_directories(CLAI_TESTES_FOTOS);
        for (const auto& f : FOTOS) {
            std::string c = CLAI_TESTES_FOTOS "/" + std::string(f.nome) + ".png";
            if (modo == "--atualizar-fotos") {
                salvar_png(c, foto_no_passo(f.passo, f.cena));
                continue;
            }
            Diferenca d = comparar(foto_no_passo(f.passo, f.cena), ler_png(c), 0);
            std::printf("%s: %d pixels diferentes, maior diferenca %d\n", f.nome, d.pixels, d.maior);
        }
        if (modo == "--atualizar-fotos") std::printf("%d fotos de referencia regravadas\n", int(std::size(FOTOS)));
    return 0;
}

void testes_imagem() {
    teste("noite: farol gira (fotos em passos diferentes mudam)", [] {
        Diferenca d = comparar(foto_no_passo(0, 1), foto_no_passo(60, 1), 2);
        checar(d.pixels > 200, "so " + std::to_string(d.pixels) + " pixels mudaram");
    });
    teste("noite: luz e ambiente so na fase", [] {
        Jogo j;
        j.mundo.carregando = false;
        std::string e;
        try {
            j.scripts.rodar_texto("luz { x = 1 }", "t.lua", j.mundo);
        } catch (const std::exception& x) {
            e = x.what();
        }
        checar(e.find("luz{} so pode aparecer na fase") != std::string::npos, e);
    });
    teste("luz enfraquece e apaga com o combustivel", [] {
        Jogo j;
        j.scripts.rodar_texto("chao {} esfera { nome = 'l', y = 1, parado = true, valores = { oleo = 10 } } "
                              "luz { objeto = 'l', intensidade = 2, combustivel = 'oleo', reserva = 20 } "
                              "farol { objeto = 'l', intensidade = 4, combustivel = 'oleo', reserva = 5 }",
                              "f.lua", j.mundo);
        Iluminacao l = montar_luz(j.mundo);
        checar(l.pontos[0].intensidade == 1.0f && l.farol_intensidade == 4.0f, "metade da reserva / acima da reserva");
        achar(j.mundo, "l")->valores["oleo"].numero = 0;
        l = montar_luz(j.mundo);
        checar(l.pontos[0].intensidade == 0 && l.farol_intensidade == 0, "sem oleo devia apagar");
    });
    teste("fonte: acentos viram letras, o resto vira '?'", [] {
        Fonte f;
        f.carregar(CLAI_FONTE);
        std::vector<Fonte::Vertice> v;
        const float branco[4] = {1, 1, 1, 1};
        f.escrever(v, "Óleo", 0, 0, 20, branco);
        checar(v.size() == 24, "vertices: " + std::to_string(v.size()));
        checar(f.largura("Ó", 20) != f.largura("?", 20) && f.largura("€", 20) == f.largura("?", 20), "acento errado");
        checar(f.largura("Óleo", 40) > 1.9f * f.largura("Óleo", 20), "tamanho nao muda a largura");
    });
    teste("enfeite acompanha o objeto, brilha e some com ele; luz com borda", [] {
        Jogo j;
        j.scripts.rodar_texto("chao {} esfera { nome = 'h', x = 2, y = 1, parado = true } "
                              "enfeite { objeto = 'h', forma = 'esfera', tamanho = 0.1, x = 0.5, y = 0.2, brilho = 1 } "
                              "luz { objeto = 'h', alcance = 3, borda = 0.2 }", "f.lua", j.mundo);
        auto cena = montar_cena(j.mundo, {7, 9});
        checar(cena.size() == 3 && cena[2].malha == 9 && cena[2].brilho == 1 && cena[0].brilho == 0, "enfeite na cena");
        checar(std::fabs(cena[2].modelo.m[12] - 2.5f) < 1e-5f && std::fabs(cena[2].modelo.m[13] - 1.2f) < 1e-5f, "posicao");
        checar(montar_luz(j.mundo).pontos[0].borda == 0.2f, "borda da luz");
        j.mundo.a_destruir.push_back("h");
        aplicar_pedidos(j.mundo);
        checar(montar_cena(j.mundo, {7, 9}).size() == 1, "enfeite ficou sem o objeto");
    });
    teste("botao de acao vira comando", [] {
        Vista v;
        bool andando = false;
        ControleJogador c;
        c.acao = c.frente = true;
        checar(comando_do_jogador(c, v, andando) == "acao", comando_do_jogador(c, v, andando));
    });
    teste("cena tem um desenho por objeto, com forma e cor", [] {
        auto j = partida();
        auto cena = montar_cena(j->mundo, {7, 9});
        checar(cena.size() == 60, "desenhos: " + std::to_string(cena.size()));
        checar(cena[0].malha == 7 && cena.back().malha == 9 && cena.back().cor[2] == 1.0f, "chao ou heroi errado");
    });
    teste("cor errada na fase explica", [] {
        Jogo j;
        try {
            j.scripts.rodar_texto("caixa { nome = 'a', cor = { 1, 'x', 0 } }", "f.lua", j.mundo);
            checar(false, "nao deu erro");
        } catch (const std::exception& e) {
            checar(std::string(e.what()).find("cor e uma lista de 3 numeros") != std::string::npos, e.what());
        }
    });
    teste("fase com erro mantem explicacao e nao cria partida", [] {
        std::string pasta = std::string(CLAI_FOTOS_FALHAS) + "/fase_ruim";
        std::filesystem::create_directories(pasta);
        std::ofstream(pasta + "/comportamentos.lua") << "";
        std::ofstream(pasta + "/fase.lua") << "caixa { y = 1 }";
        std::string erro;
        checar(nova_partida(pasta, erro) == nullptr && erro.find("objeto sem nome") != std::string::npos, erro);
    });
    teste("teclas viram comando relativo a camera", [] {
        Vista v;
        v.giro = 0;
        bool andando = false;
        ControleJogador c;
        c.frente = true;
        checar(comando_do_jogador(c, v, andando) == "mover 0.000 -1.000", comando_do_jogador(c, v, andando));
        c.frente = false;
        checar(comando_do_jogador(c, v, andando) == "mover 0 0", "soltar a tecla para o heroi");
        checar(comando_do_jogador(c, v, andando).empty(), "parado nao manda nada");
        c.pular = c.direita = true;
        checar(comando_do_jogador(c, v, andando) == "pular", "pular tem prioridade");
    });
    teste("heroi anda na velocidade certa e para", [] {
        auto j = partida();
        for (int i = 0; i < 30; i++) j->fila.push_back({0, 1, "mover 1 0"}), avancar_um(*j);
        uint32_t c = achar(j->mundo, "heroi")->corpo;
        checar(std::abs(j->mundo.fisica.velocidade(c).x - 3) < 0.2, "vx " + std::to_string(j->mundo.fisica.velocidade(c).x));
        j->fila.push_back({0, 1, "mover 0 0"});
        avancar_um(*j);
        checar(std::abs(j->mundo.fisica.velocidade(c).x) < 0.2, "nao parou");
    });
    for (const auto& f : FOTOS)
        teste((std::string("foto confere: ") + f.nome).c_str(), [&] { conferir_foto(f.nome, f.passo, f.cena); });

}
