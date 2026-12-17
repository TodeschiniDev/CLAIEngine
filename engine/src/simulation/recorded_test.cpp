// The owner's recorded tests (recorded_test.h).
#include "recorded_test.h"
#include <algorithm>
#include <ctime>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

namespace {

using Facts = std::map<std::string, std::string>;  // "object key" -> value as text ("*exists" for being there)

std::string text_of(const Value& v) {
    if (v.text) return v.str.empty() ? "\"\"" : v.str;
    char b[32];
    std::snprintf(b, sizeof b, "%.4g", v.number);
    return b;
}

Facts facts_of(const World& w) {
    Facts f;
    for (const Object& o : w.state.objects) {
        f[o.name + " *exists"] = "1";
        for (const auto& [key, v] : o.values)
            if (key.find(' ') == std::string::npos && o.name.find(' ') == std::string::npos) f[o.name + " " + key] = text_of(v);
    }
    return f;
}

bool same(const std::string& a, const std::string& b) {  // numbers: a little off is the same
    char* end = nullptr;
    const double x = std::strtod(a.c_str(), &end);
    if (end == a.c_str() || *end) return a == b;
    const double y = std::strtod(b.c_str(), &end);
    if (end == b.c_str() || *end) return false;
    return std::fabs(x - y) <= 0.02 * std::max(1.0, std::fabs(x));
}

// Runs the inputs in r until step 'to'.
void play(Game& r, const Recording& g, size_t& next, uint64_t to) {
    while (r.world.state.step < to) {
        while (next < g.inputs.size() && g.inputs[next].step == r.world.state.step) r.queue.push_back(g.inputs[next++]);
        step_once(r);
    }
}

// The player where the editor said it starts (Editor::player_start: what the camera follows, or the terrain's focus).
void put_start(Game& r, const std::string& start) {
    float p[3];
    if (std::sscanf(start.c_str(), "%f %f %f", p, p + 1, p + 2) != 3) return;
    const std::string& who = r.world.camera.follow.empty() ? r.world.terrain.focus : r.world.camera.follow;
    for (const Object& o : r.world.state.objects)
        if (o.name == who) r.world.physics.place(o.body, {p[0], p[1] + o.half_height + 0.1, p[2]});
}

std::string line_after(const std::string& text, const std::string& key) {
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);)
        if (line.rfind(key + " ", 0) == 0) return line.substr(key.size() + 1);
        else if (line == "recording") break;
    return "";
}

}  // namespace

std::string record_test(const Game& j, const std::string& name, const std::string& says, const std::string& path, const float* start, bool problem) {
    if (name.empty() || !std::all_of(name.begin(), name.end(), [](char c) { return std::isalnum((unsigned char)c) || c == '_' || c == '-'; }))
        return "erro: o nome do teste so pode ter letras sem acento, numeros, _ e -";
    Recording g = j.recording;
    g.truncate(std::min(g.finish, j.world.state.step));  // the Linha do tempo back in time: the test ends there
    if (g.finish < 2 * Recording::CHECKPOINT_EVERY) return "erro: partida curta demais (jogue pelo menos 2 segundos)";
    char at[80] = "";
    if (start) std::snprintf(at, sizeof at, "%.3f %.3f %.3f", start[0], start[1], start[2]);
    Game r;
    load(r, j.folder, j.map);
    put_start(r, at);
    if (r.recording.level != g.level) return "erro: o mapa ou o jogo mudou durante esta partida. Aperte F9, faca de novo e grave.";
    Facts first = facts_of(r.world);
    size_t next = 0;
    play(r, g, next, Recording::CHECKPOINT_EVERY);  // what the first second sets up (a soldier's status) is not news
    first.merge(facts_of(r.world));
    play(r, g, next, g.finish - Recording::CHECKPOINT_EVERY);
    const Facts before = facts_of(r.world);
    play(r, g, next, g.finish);
    if (fingerprint(r.world) != fingerprint(j.world)) return "erro: a repeticao nao saiu igual a sua partida. Aperte F9, faca de novo e grave.";
    Facts end = facts_of(r.world), kept;
    for (const auto& [k, v] : first)
        if (!end.count(k)) end[k] = k.size() > 7 && k.compare(k.size() - 7, 7, "*exists") == 0 ? "0" : "";
    for (const auto& [k, v] : end) {
        const auto s = first.find(k);
        const auto b = before.find(k);
        if (v.empty() || (s != first.end() && s->second == v) || (b != before.end() && b->second != v && v != "0")) continue;
        kept[k] = v;
    }
    if (kept.empty() && !problem) return "erro: nada mudou e ficou parado no fim da partida: nao ha o que conferir";
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    std::ofstream f(path, std::ios::binary);
    if (!f) return "erro: nao consegui escrever " + path;
    f << "# Gravado pelo dono no editor (Gravar para o Claude). Se virar teste, o jogo repete a partida e confere os fatos.\n";
    f << "says " << says << "\nmap " << j.map << "\n";
    if (start) f << "start " << at << "\n";
    for (const auto& [k, v] : kept) f << "fact " << k << " " << v << "\n";
    f << "recording\n" << to_text(g);
    std::string some;
    int n = 0;
    for (const auto& [k, v] : kept)
        if (n++ < 3) some += (some.empty() ? "" : ", ") + k + " = " + v;
    if (problem) return "gravado (" + std::to_string(g.finish / 60) + " s): vai junto no proximo Enviar ao Claude";
    return "teste '" + name + "' gravado: " + std::to_string(g.finish / 60) + " s, " + std::to_string(kept.size()) + " fatos (" + some + (n > 3 ? "..." : "") + ")";
}

std::string record_test_command(Game& j, const std::string& command, const std::string& folder, const float* start) {
    std::istringstream in(command);
    std::string verb, name, says;
    in >> verb >> name;
    std::getline(in >> std::ws, says);
    if (verb == "record") {  // the owner's button: a name from the clock, the words are all of it
        char stamp[40];
        const std::time_t now = std::time(nullptr);
        std::strftime(stamp, sizeof stamp, "%d%m_%H%M%S", std::localtime(&now));
        const std::string made = std::string("gravacao_") + stamp;
        return record_test(j, made, name + (says.empty() ? "" : " " + says), folder + "/recordings/" + made + ".txt", start, true);
    }
    if (verb == "record_test") return record_test(j, name, says, folder + "/recorded_tests/" + name + ".txt", start);
    if (verb != "follow") return "";
    for (const char* place : {"/recordings/", "/recorded_tests/"})
        if (std::filesystem::exists(folder + place + name + ".txt")) return follow_recorded(j, read_text_file(folder + place + name + ".txt"));
    return "erro: nao ha gravacao '" + name + "'";
}

std::string follow_recorded(Game& j, const std::string& text) {
    const size_t at = text.find("\nrecording\n");
    if (at == std::string::npos) return "erro: arquivo sem gravacao";
    j.follow = from_text(text.substr(at + 11)), j.follow_next = 0;
    put_start(j, line_after(text, "start"));
    return "seguindo a gravacao: " + std::to_string(j.follow->finish) + " passos (" + recorded_test_says(text) + ")";
}

std::string recorded_test_says(const std::string& text) { return line_after(text, "says"); }

std::string run_recorded_test(const std::string& text, const std::string& folder) {
    const size_t at = text.find("\nrecording\n");
    if (at == std::string::npos) return "arquivo sem gravacao";
    const Recording g = from_text(text.substr(at + 11));
    Game r;
    load(r, folder, line_after(text, "map"));
    put_start(r, line_after(text, "start"));
    size_t next = 0;
    play(r, g, next, g.finish);
    const Facts now = facts_of(r.world);
    std::string wrong;
    std::istringstream in(text.substr(0, at));
    for (std::string line; std::getline(in, line);) {
        if (line.rfind("fact ", 0) != 0) continue;
        std::istringstream l(line.substr(5));
        std::string who, key, want;
        l >> who >> key;
        std::getline(l >> std::ws, want);
        auto it = now.find(who + " " + key);
        const std::string got = it != now.end() ? it->second : key == "*exists" ? "0" : "(nada)";
        if (!same(want, got)) wrong += (wrong.empty() ? "" : "; ") + who + " " + key + " era " + want + ", ficou " + got;
    }
    return wrong;
}

std::vector<std::string> recorded_tests(const std::string& folder) {
    std::vector<std::string> out;
    const std::filesystem::path dir = std::filesystem::path(folder) / "recorded_tests";
    if (std::filesystem::is_directory(dir))
        for (const auto& e : std::filesystem::directory_iterator(dir))
            if (e.path().extension() == ".txt") out.push_back(e.path().string());
    std::sort(out.begin(), out.end());
    return out;
}
