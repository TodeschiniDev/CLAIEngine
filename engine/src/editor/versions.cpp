// version_save <name> | version_load <id> | version_delete <id> | version_list: the map as it was, kept by name.
#include "versions.h"
#include "scene.h"
#include "edits_text.h"
#include "editor.h"
#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace {

const char* const BEFORE = "antes-de-voltar";  // made by version_load: what was there

std::string date(const char* format) {
    const std::time_t now = std::time(nullptr);
    char b[40];
    std::strftime(b, sizeof b, format, std::localtime(&now));
    return b;
}

bool safe(const std::string& id) {  // one folder name, nothing that walks out of versions/
    return !id.empty() && std::all_of(id.begin(), id.end(), [](unsigned char c) { return std::isalnum(c) || c == '-' || c == '_'; });
}

}  // namespace

std::vector<MapVersion> map_versions(const std::string& map_folder) {
    std::vector<MapVersion> all;
    std::error_code e;
    for (const auto& d : fs::directory_iterator(map_folder + "/versions", e)) {
        std::ifstream in(d.path() / "version.txt");
        MapVersion v;
        v.id = d.path().filename().string();
        if (!std::getline(in, v.name) || !std::getline(in, v.when)) continue;
        for (std::string* s : {&v.name, &v.when})
            if (!s->empty() && s->back() == '\r') s->pop_back();
        all.push_back(v);
    }
    auto order = [](const MapVersion& v) {  // yyyymmdd hh:mm
        return v.when.size() < 16 ? std::string() : v.when.substr(6, 4) + v.when.substr(3, 2) + v.when.substr(0, 2) + v.when.substr(10) + v.id;
    };
    std::sort(all.begin(), all.end(), [&](const MapVersion& a, const MapVersion& b) { return order(a) > order(b); });
    return all;
}

std::string save_version(const std::string& map_folder, const std::string& name, std::string id) {
    const fs::path root = fs::path(map_folder) / "versions";
    if (id.empty()) {
        const std::string stamp = date("%Y-%m-%d_%H%M%S");
        id = stamp;
        for (int i = 2; fs::exists(root / id); i++) id = stamp + "-" + std::to_string(i);
    }
    std::error_code e;
    const fs::path to = root / id;
    fs::remove_all(to, e);
    fs::create_directories(to, e);
    for (const char* part : {"map.lua", "placed.lua", "base.base", "bases", "terrain", "roads", "patrols"})
        if (!e && fs::exists(fs::path(map_folder) / part)) fs::copy(fs::path(map_folder) / part, to / part, fs::copy_options::recursive, e);
    if (e) return "";
    std::ofstream out(to / "version.txt", std::ios::binary);  // last: without it the folder is not a version
    out << name << "\n" << date("%d/%m/%Y %H:%M") << "\n";
    return out ? id : "";
}

EditResult Editor::version_command(const std::string& command, World& w) {
    const size_t space = command.find(' ');
    const std::string verb = command.substr(0, space);
    std::string rest = space == std::string::npos ? "" : command.substr(space + 1);
    const std::string maps = w.folder + "/maps/", here = w.map_folder;
    if (here.rfind(maps, 0) != 0) return message = "este jogo nao tem mapas (game/maps)", fail(message);
    const std::vector<MapVersion> all = map_versions(here);
    EditResult r;
    if (verb == "version_list") {
        r.message = std::to_string(all.size()) + " versoes";
        for (const MapVersion& v : all) r.message += " | " + v.id + ": " + v.name + " (" + v.when + ")";
        return r;
    }
    if (verb == "version_save") {
        rest.erase(std::remove_if(rest.begin(), rest.end(), [](unsigned char c) { return c < 32; }), rest.end());
        if (rest.find_first_not_of(' ') == std::string::npos) rest = "Sem nome";
        if (save_version(here, rest).empty()) return message = "Não deu para salvar a versão", fail(message);
        return message = r.message = "Versão salva: " + rest, r;
    }
    const auto v = std::find_if(all.begin(), all.end(), [&](const MapVersion& m) { return m.id == rest; });
    if (v == all.end() || !safe(rest)) return fail("versao '" + rest + "' nao existe (version_list mostra)");
    if (verb == "version_delete") {
        std::error_code e;
        fs::remove_all(fs::path(here) / "versions" / v->id, e);
        if (e) return fail("nao deu para apagar: " + e.message());
        return message = r.message = "Versão apagada: " + v->name, r;
    }
    if (verb != "version_load") return fail("version_save <nome>, version_load <id>, version_delete <id>, version_list");
    std::string error;
    const auto old = new_match(w.folder, error, here.substr(maps.size()) + "/versions/" + v->id);
    if (!old) return fail("a versao nao abre: " + error);
    const std::string name = v->name;
    if (save_version(here, "Antes de voltar para: " + name, BEFORE).empty()) return fail("nao deu para guardar o mapa de agora: nada mudou");
    r = edits.replace(old->world), r.message = "Mapa de volta em: " + name;
    return r;
}
