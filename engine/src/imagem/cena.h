#pragma once
#include "comandos.h"
#include "video.h"
#include <memory>
#include <string>
#include <vector>

// Liga a simulacao (Mundo) a imagem (Desenho). So le o mundo: nao muda a partida.
struct MalhasDaCena {
    int cubo = 0, esfera = 0;
};
std::vector<Desenho> montar_cena(const Mundo& m, const MalhasDaCena& malhas);
// Luzes da fase nas posicoes de agora; o feixe do farol gira conforme o passo.
Iluminacao montar_luz(const Mundo& m);
// Paineis da fase (texto e barra) para uma tela deste tamanho.
Tela montar_tela(const Mundo& m, int largura, int altura);

// Partida nova a partir dos arquivos da pasta. Erro na fase: devolve vazio e explica em 'erro'.
std::unique_ptr<Jogo> nova_partida(const std::string& pasta, std::string& erro);

// Comando do jogador 1 a partir das teclas, relativo a camera (W = para longe da camera).
// Vazio = nenhum. 'andando' lembra se o heroi estava andando (para mandar "mover 0 0" ao soltar).
std::string comando_do_jogador(const ControleJogador& c, const Vista& v, bool& andando);
