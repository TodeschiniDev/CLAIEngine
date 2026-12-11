#pragma once
#include "commands.h"
#include "video.h"
#include <memory>
#include <string>
#include <vector>

// Liga a simulacao (Mundo) a imagem (Desenho). So le o mundo: nao muda a partida.
struct SceneMeshes {
    int cube = 0, sphere = 0, capsule = 0;
};
std::vector<DrawItem> build_scene(const World& m, const SceneMeshes& meshes);
// Luzes da fase nas posicoes de agora; o feixe do farol gira conforme o passo.
Lighting build_lighting(const World& m);
// Paineis da fase (texto e barra) para uma tela deste tamanho.
Overlay build_overlay(const World& m, int width, int height);

// Partida nova a partir dos arquivos da pasta. Erro na fase: devolve vazio e explica em 'erro'.
std::unique_ptr<Game> new_match(const std::string& folder, std::string& error);

// Comando do jogador 1 a partir das teclas, relativo a camera (W = para longe da camera).
// Vazio = nenhum. 'andando' lembra se o heroi estava andando (para mandar "move 0 0" ao soltar).
std::string player_command(const PlayerInput& c, const View& v, bool& walking, double key_walk = 1);  // "move x z", jump, action, crouch, attack
