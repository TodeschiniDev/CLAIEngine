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

std::string read_text_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("arquivo nao encontrado: " + path);
    std::stringstream ss;
    ss << f.rdbuf();
    std::string text = ss.str();
    // Fim de linha do Windows (\r\n) vira \n: editar no Bloco de Notas nao muda a impressao da fase.
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}

uint64_t fingerprint_text(uint64_t h, const std::string& s) {
    for (unsigned char c : s) h = (h ^ c) * 1099511628211ull;
    return h;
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

// Pontos de virada do caminho do objeto ate x y z (so x e z, que o y segue o chao).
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

// Nome de replay: so letras, numeros, _ e -. Fica em <pasta>/replays/<nome>.txt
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

void load(Game& j, const std::string& folder) {
    j.folder = folder;
    j.world.folder = folder;
    // tuning.lua (opcional): numeros que o dono muda; vem antes, para os outros arquivos ja os verem.
    const std::string tuning_path = folder + "/tuning.lua";
    std::string tuning = std::filesystem::exists(tuning_path) ? read_text_file(tuning_path) : "";
    std::string behaviors = read_text_file(folder + "/behaviors.lua");
    std::string level = read_text_file(folder + "/level.lua");
    // placed.lua (optional): what the editor placed and adjusted; after the level, whose archetypes it uses.
    const std::string placed_path = folder + "/placed.lua";
    std::string placed = std::filesystem::exists(placed_path) ? read_text_file(placed_path) : "";
    j.recording.level = fingerprint_text(fingerprint_text(1469598103934665603ull, behaviors), level);
    if (!tuning.empty()) {
        j.recording.level = fingerprint_text(j.recording.level, tuning);  // replay sabe se os ajustes mudaram
        j.scripts.run_text(tuning, "tuning.lua", j.world);
    }
    j.scripts.run_text(behaviors, "behaviors.lua", j.world);
    j.scripts.run_text(level, "level.lua", j.world);
    for (const auto& [name, text] : j.world.used) j.recording.level = fingerprint_text(j.recording.level, text);
    if (j.world.terrain.enabled && std::filesystem::is_directory(folder + "/terrain")) {  // the owner's sculpting
        auto layer = std::make_shared<TerrainLayer>();
        layer->points = j.world.terrain.samples - 1;
        std::vector<std::filesystem::path> files;
        for (const auto& f : std::filesystem::directory_iterator(folder + "/terrain")) files.push_back(f.path());
        std::sort(files.begin(), files.end());  // the same order everywhere (fingerprint)
        for (const auto& path : files) {
            TileKey k;
            if (!tile_of(path.filename().string(), k)) continue;
            const std::string text = read_text_file(path.string());
            auto t = std::make_shared<TerrainTile>();
            if (const std::string problem = read_tile(text, layer->points, *t); !problem.empty())
                throw std::runtime_error(path.string() + ": " + problem);
            t->version = uint32_t(layer->tiles.size() + 1);
            layer->tiles[k] = t;
            j.recording.level = fingerprint_text(j.recording.level, text);
        }
        if (!layer->tiles.empty()) j.world.terrain.layer = layer;
    }
    if (j.world.terrain.enabled && std::filesystem::is_directory(folder + "/roads")) {  // roads drawn in the editor
        std::vector<std::filesystem::path> files;
        for (const auto& f : std::filesystem::directory_iterator(folder + "/roads"))
            if (f.path().extension() == ".road") files.push_back(f.path());
        std::sort(files.begin(), files.end());  // the order the roads are built in (a later one on top)
        std::vector<Road> roads;
        for (const auto& path : files) {
            const std::string text = read_text_file(path.string());
            Road r;
            r.name = path.stem().string();
            if (const std::string problem = read_road(text, r); !problem.empty()) throw std::runtime_error(path.string() + ": " + problem);
            roads.push_back(r);
            j.recording.level = fingerprint_text(j.recording.level, text);
        }
        set_roads(j.world, roads);
    }
    if (std::filesystem::is_directory(folder + "/patrols")) {  // soldiers' routes drawn in the editor
        std::vector<std::filesystem::path> files;
        for (const auto& f : std::filesystem::directory_iterator(folder + "/patrols"))
            if (f.path().extension() == ".patrol") files.push_back(f.path());
        std::sort(files.begin(), files.end());  // the soldiers are made in name order
        for (const auto& path : files) {
            const std::string text = read_text_file(path.string());
            Patrol p;
            p.name = path.stem().string();
            if (const std::string problem = read_patrol(text, p); !problem.empty()) throw std::runtime_error(path.string() + ": " + problem);
            j.world.patrols.push_back(p);
            j.recording.level = fingerprint_text(j.recording.level, text);
        }
    }
    if (!placed.empty()) {
        j.recording.level = fingerprint_text(j.recording.level, placed);
        j.scripts.run_text(placed, "placed.lua", j.world);
        for (const auto& [name, c] : j.world.collisions)  // the replay knows if a collision file changed
            j.recording.level = fingerprint_text(j.recording.level, write_collision(*c, name));
    }
    sync_patrol_soldiers(j.world);  // one soldier per route (patrols{} of the level)
    j.world.loading = false;
    update_terrain(j.world, true);
    build_navigation(j.world);
    j.world.events.add(0, "fase carregada: " + std::to_string(j.world.state.objects.size()) + " objetos");
}

void step_once(Game& j) {
    State& e = j.world.state;
    e.inputs.clear();
    if (std::string r = robot_command(j.world); !r.empty()) j.queue.push_back({0, j.world.robot.player, r});
    for (InputEntry& en : j.queue) {
        en.step = e.step;
        e.inputs.push_back(en);
        j.recording.inputs.push_back(en);
    }
    j.queue.clear();
    step(j.scripts, j.world);
    e.inputs.clear();
    j.recording.finish = e.step;
    if (e.step % Recording::CHECKPOINT_EVERY == 0) j.recording.checkpoints.push_back({e.step, fingerprint(j.world)});
}

std::string verify(const Recording& g, const std::string& folder) {
    Game r;
    load(r, folder);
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
            return verify(from_text(read_text_file(replay_path(j, arg))), j.folder);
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
