#include "commands.h"
#include "collision_mesh.h"
#include <algorithm>
#include <filesystem>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

const char* HELP_TEXT =
    "comandos: where <nome> | objects | path <nome> <x> <y> <z> | step [n] | input <jogador> <comando> | log [n] | sounds | "
    "pause | resume | save | restore | fingerprint | record_replay <nome> | replay <nome> | screen | menu <n> | "
    "photo <nome> | limbs <nome> | camera [giro <graus>] | look <nome> [lado] [dist] [altura] | frames <nome> <passos> <n> <arquivo> [lados] | switch <chave de teste> | quit";

std::string hex(uint64_t v) {
    char buf[20];
    std::snprintf(buf, sizeof buf, "%016llx", (unsigned long long)v);
    return buf;
}

std::string where(Game& j, const std::string& name) {
    Object* o = find_object(j.world, name);
    if (!o) return "erro: nao ha objeto '" + name + "'. Use 'objetos' para ver a lista";
    Vector3 p = j.world.physics.position(o->body), v = j.world.physics.velocity(o->body);
    char buf[200];
    std::snprintf(buf, sizeof buf, " x=%.2f y=%.2f z=%.2f vel=%.2f,%.2f,%.2f", p.x, p.y, p.z, v.x, v.y, v.z);
    std::string r = name + buf;
    if (j.world.physics.grounded(o->body, o->half_height)) r += " apoiado";
    if (j.world.physics.sleeping(o->body)) r += " dormindo";
    for (const auto& [key, v] : o->values) {
        std::snprintf(buf, sizeof buf, "%.4g", v.number);
        r += " " + key + "=" + (v.text ? v.str : std::string(buf));
    }
    return r;
}

// Turning points of the object's path to x y z (x and z only; y follows the ground).
std::string path(Game& j, std::istringstream& in) {
    std::string name;
    Vector3 target;
    if (!(in >> name >> target.x >> target.y >> target.z)) return "erro: exemplo: path shadow_1 0 1 2";
    Object* o = find_object(j.world, name);
    if (!o) return "erro: nao ha objeto '" + name + "'";
    if (!j.world.navigation.ready()) return "erro: a fase nao tem navigation{}";
    std::vector<Vector3> pts = j.world.navigation.path(j.world.physics.position(o->body), target);
    if (pts.empty()) return "sem caminho";
    std::string r = std::to_string(pts.size()) + " pontos:";
    char buf[48];
    for (const Vector3& p : pts) std::snprintf(buf, sizeof buf, " (%.2f %.2f)", p.x, p.z), r += buf;
    return r;
}

std::string objects(Game& j) {
    const auto& list = j.world.state.objects;
    std::string r = std::to_string(list.size()) + " objetos:";
    for (size_t i = 0; i < list.size() && i < 20; i++) r += " " + list[i].name;
    if (list.size() > 20) r += " ...";
    return r;
}

std::string advance(Game& j, std::istringstream& remainder) {
    long n = 1;
    if (!(remainder >> n)) n = 1;
    if (n < 1 || n > 100000) return "erro: passo aceita de 1 a 100000";
    for (long i = 0; i < n; i++)
        if (step_once(j); j.stepped) j.stepped(j);
    return "passo " + std::to_string(j.world.state.step);
}

std::string entry(Game& j, std::istringstream& remainder) {
    InputEntry e;
    if (!(remainder >> e.player) || e.player < 1 || e.player > 8)
        return "erro: formato e 'entrada <jogador 1 a 8> <comando>'. Exemplo: entrada 1 pular";
    std::getline(remainder >> std::ws, e.command);
    if (e.command.empty()) return "erro: falta o comando. Exemplo: entrada 1 pular";
    j.queue.push_back(e);
    return "input do jogador " + std::to_string(e.player) + " vale no passo " + std::to_string(j.world.state.step);
}

// Replay name: letters, digits, _ and - only. Stored in <folder>/replays/<name>.txt
std::string replay_path(const Game& j, const std::string& name) {
    if (name.empty()) throw std::runtime_error("diga o nome do replay. Exemplo: gravar_replay teste1");
    for (char c : name)
        if (!isalnum((unsigned char)c) && c != '_' && c != '-')
            throw std::runtime_error("nome de replay so pode ter letras, numeros, _ e -");
    return j.folder + "/replays/" + name + ".txt";
}

std::string record_replay(Game& j, const std::string& name) {
    std::string path = replay_path(j, name);
    std::ofstream f(path, std::ios::binary);
    if (!f) return "erro: nao consegui criar " + path + " (a pasta replays existe?)";
    f << to_text(j.recording);
    return "replay '" + name + "' gravado: " + std::to_string(j.recording.finish) + " passos, " +
           std::to_string(j.recording.inputs.size()) + " entradas";
}

}  // namespace

void step_once(Game& j) {
    State& e = j.world.state;
    e.inputs.clear();
    if (std::string r = robot_command(j.world); !r.empty()) j.queue.push_back({0, j.world.robot.player, r});
    for (; j.follow && j.follow_next < j.follow->inputs.size() && j.follow->inputs[j.follow_next].step == e.step; j.follow_next++)
        j.queue.push_back(j.follow->inputs[j.follow_next]);
    for (InputEntry& en : j.queue) {
        en.step = e.step;
        e.inputs.push_back(en);
        j.recording.inputs.push_back(en);
    }
    j.queue.clear();
    step(j.scripts, j.world);
    e.inputs.clear();
    j.recording.finish = e.step;
    if (j.follow && e.step >= j.follow->finish) j.follow.reset();  // the followed match is over: the controls are back
    if (e.step % Recording::CHECKPOINT_EVERY == 0) j.recording.checkpoints.push_back({e.step, fingerprint(j.world)});
}

std::string verify(const Recording& g, const std::string& folder, const std::string& map) {
    Game r;
    load(r, folder, map);
    if (r.recording.level != g.level)
        return "replay nao confere: a fase mudou desde a gravacao (fase " + hex(g.level) + ", agora " +
               hex(r.recording.level) + ")";
    size_t next_input = 0, next_checkpoint = 0;
    uint64_t last_match = 0;
    while (r.world.state.step < g.finish) {
        uint64_t p = r.world.state.step;
        while (next_input < g.inputs.size() && g.inputs[next_input].step == p)
            r.queue.push_back(g.inputs[next_input++]);
        step_once(r);
        if (next_checkpoint < g.checkpoints.size() && g.checkpoints[next_checkpoint].first == r.world.state.step) {
            if (g.checkpoints[next_checkpoint].second != r.recording.checkpoints.back().second)
                return "replay divergiu entre os passos " + std::to_string(last_match) + " e " +
                       std::to_string(r.world.state.step) + " (fase igual: a simulacao nao repetiu)";
            last_match = r.world.state.step;
            next_checkpoint++;
        }
    }
    return "replay ok: " + std::to_string(g.finish) + " passos, " + std::to_string(g.inputs.size()) + " entradas, " +
           std::to_string(next_checkpoint) + " marcas conferidas";
}

std::string respond(Game& j, const std::string& line) {
    std::istringstream in(line);
    std::string cmd, arg;
    in >> cmd;
    const std::string current_step = std::to_string(j.world.state.step);
    try {
        if (cmd == "where") return (in >> arg) ? where(j, arg) : "erro: diga qual objeto. Exemplo: onde heroi";
        if (cmd == "objects") return objects(j);
        if (cmd == "path") return path(j, in);
        if (cmd == "step") return advance(j, in);
        if (cmd == "input") return entry(j, in);
        if (cmd == "sounds") {
            std::string r;
            const auto& t = j.world.played_sounds;
            for (size_t i = t.size() > 10 ? t.size() - 10 : 0; i < t.size(); i++)
                r += (r.empty() ? "" : "; ") + std::string("passo ") + std::to_string(t[i].first) + " " + t[i].second;
            return r.empty() ? "nenhum som tocado" : r;
        }
        if (cmd == "log") {
            long n = 5;
            if (!(in >> n) || n < 1) n = 5;
            return j.world.events.recent(size_t(n > 50 ? 50 : n));
        }
        if (cmd == "pause") { j.paused = true; return "pausado no passo " + current_step; }
        if (cmd == "switch") { std::string name; in >> name; return toggle_switch(j, name); }
        if (cmd == "resume") { j.paused = false; return "rodando"; }
        if (cmd == "save") { j.saved = snapshot(j.world); return "salvo no passo " + current_step; }
        if (cmd == "restore") {
            if (!j.saved) return "erro: nada salvo ainda. Use 'salvar' antes";
            restore(j.world, *j.saved);
            j.recording.truncate(j.world.state.step);
            j.queue.clear();
            j.world.events.add(j.world.state.step, "restaurado (gravacao cortada aqui)");
            return "restaurado para o passo " + std::to_string(j.world.state.step);
        }
        if (cmd == "fingerprint") return "passo " + current_step + " impressao " + hex(fingerprint(j.world));
        if (cmd == "record_replay") { in >> arg; return record_replay(j, arg); }
        if (cmd == "replay") {
            in >> arg;
            return verify(from_text(read_text_file(replay_path(j, arg))), j.folder, j.map);
        }
        if (cmd == "quit") { j.quit = true; return "tchau"; }
        if (cmd == "help" || cmd.empty()) return HELP_TEXT;
        return "erro: comando '" + cmd + "' desconhecido. " + HELP_TEXT;
    } catch (const std::exception& e) {
        j.paused = true;
        j.world.events.add(j.world.state.step, std::string("erro: ") + e.what());
        return std::string("erro (jogo pausado): ") + e.what();
    }
}
