// "Posicao inicial" (pedido do dono): o botao arma, o proximo clique no chao leva o jogador
// para la. Fica guardado em player_start.txt na pasta do jogo: recomecar a fase (R, ou um arquivo dela mudado)
// e abrir o jogo de novo comecam la, ate mudar de novo ("player_reset" pela conversa apaga o arquivo).
#include "editor.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {

std::string fixed(float v) {
    char text[32];
    std::snprintf(text, sizeof text, "%.2f", double(v));
    return text;
}

const Object* player(const World& w) {  // what the camera follows (or what the terrain loads around)
    const std::string& who = w.camera.follow.empty() ? w.terrain.focus : w.camera.follow;
    for (const Object& o : w.state.objects)
        if (o.name == who) return &o;
    return nullptr;
}

}  // namespace

bool Editor::player_input(const World& w, const Controls& c, const float from[3], const float dir[3], std::vector<std::string>& out) {
    start_hit = player_pick && !c.mouse_away && ground_hit(w, from, dir, start_at);
    if (player_pick && c.toggle_pause) return player_pick = false;  // Esc
    if (!player_pick || !c.mouse_left_down) return false;
    float at[3];
    if (!ground_hit(w, from, dir, at)) return message = "clique no chao (o ceu nao vale)", true;
    player_pick = false;
    out.push_back("player_at " + fixed(at[0]) + " " + fixed(at[1]) + " " + fixed(at[2]));
    return true;
}

EditResult Editor::player_command(const std::string& command, World& w) {
    EditResult t;
    if (command == "player_reset") {
        std::error_code e;
        if (!folder.empty()) std::filesystem::remove(folder + "/player_start.txt", e);
        player_moved = false, t.ok = true;
        return message = t.message = "posicao inicial: a da fase", t;
    }
    float at[3] = {center[0], center[1], center[2]};
    bool ground = center_hit;  // player_here: the middle of the screen (the conversation's way)
    if (command != "player_here") {
        std::istringstream in(command.substr(10));
        ground = bool(in >> at[0] >> at[1] >> at[2]);
    }
    const Object* o = player(w);
    t.ok = o && ground;
    if (t.ok) player_at = {at[0], at[1], at[2]}, player_moved = true, player_start(w);
    if (t.ok && !folder.empty())
        std::ofstream(folder + "/player_start.txt") << fixed(at[0]) << " " << fixed(at[1]) << " " << fixed(at[2]) << "\n";
    t.message = !o ? "nao ha jogador (camera{} sem follow)"
              : !ground ? "olhe para o chao: o jogador vai para o meio da tela"
                        : "posicao inicial em x " + fixed(at[0]) + " z " + fixed(at[2]);
    return message = t.message, t;
}

std::string Editor::player_where(const World& w) const {
    const Object* o = player(w);
    if (!o) return "";
    const Vector3 p = w.physics.position(o->body);
    return "; jogador em x " + fixed(float(p.x)) + " y " + fixed(float(p.y)) + " z " + fixed(float(p.z));
}

void Editor::player_start(World& w) {
    if (!player_moved && !folder.empty()) {  // kept from an earlier opening
        std::ifstream in(folder + "/player_start.txt");
        player_moved = bool(in >> player_at[0] >> player_at[1] >> player_at[2]);
    }
    if (const Object* o = player(w); o && player_moved)
        w.physics.place(o->body, {player_at[0], player_at[1] + o->half_height + 0.1, player_at[2]});
}
