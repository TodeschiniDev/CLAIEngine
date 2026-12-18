// The map's bases in the editor (base_slots.h): list, open another, new, copy, rename, delete. Opening goes through the
// editor's undo (as a map version: versions.cpp); the files follow the base in use at each save (Edits::save_base).
#include "base_slots.h"
#include "editor.h"
#include "edits_text.h"
#include "scene.h"
#include <algorithm>
#include <filesystem>
#include <sstream>

namespace fs = std::filesystem;

bool base_slot_command(const std::string& command) {
    for (const char* v : {"bases", "base_open ", "base_new", "base_copy", "base_rename ", "base_delete "})
        if (command.rfind(v, 0) == 0) return true;
    return false;
}

EditResult Editor::bases_command(const std::string& command, World& w) {
    const size_t space = command.find(' ');
    const std::string verb = command.substr(0, space);
    std::string name = space == std::string::npos ? "" : command.substr(space + 1);
    const std::string maps = w.folder + "/maps/", here = w.map_folder;
    if (here.rfind(maps, 0) != 0) return fail("este jogo nao tem mapas (game/maps)");
    const std::vector<std::string> all = base_names(here);
    const std::string now = edits.base().name.empty() ? FIRST_BASE : edits.base().name;
    const bool taken = std::find(all.begin(), all.end(), name) != all.end();
    EditResult r;
    if (verb == "bases") {
        r.message = std::to_string(all.size()) + " bases";
        for (const std::string& b : all) r.message += " | " + b + (b == now && edits.base().on ? " (em uso)" : "");
        return r;
    }
    if (name.empty() && (verb == "base_new" || verb == "base_copy")) name = free_base_name(here);
    if (const std::string why = base_name_problem(name); !why.empty()) return fail(why);
    if (verb == "base_open") {
        if (!taken) return fail("a base '" + name + "' nao existe (bases mostra)");
        if (name == now && edits.base().on) return r.message = "ja esta em uso: " + name, r;
        std::string error;
        const auto other = new_match(w.folder, error, here.substr(maps.size()), name);
        if (!other) return fail("a base nao abre: " + error);
        r = edits.replace(other->world), r.message = "Base em uso: " + name + " (Ctrl+Z volta)";
        return r;
    }
    if (verb == "base_delete") {
        if (!taken) return fail("a base '" + name + "' nao existe (bases mostra)");
        if (name == now && edits.base().on) return fail("a base em uso nao se apaga: abra outra antes");
        std::error_code e;
        fs::create_directories(here + "/bases/apagadas", e);
        fs::rename(base_path(here, name), here + "/bases/apagadas/" + name + ".base", e);  // kept: put it back by hand
        if (e) return fail("nao deu para apagar: " + e.message());
        return r.message = "Base apagada: " + name + " (guardada em bases/apagadas)", r;
    }
    if (taken) return fail("ja existe uma base chamada '" + name + "'");
    if (verb == "base_new") return edits.run("base_new " + name);
    r = edits.run("base_name " + name);  // base_copy, base_rename: the next save writes the new file
    if (r.ok && verb == "base_rename") {
        std::error_code e;
        fs::remove(here + "/bases/" + now + ".base", e);
        if (now == FIRST_BASE) fs::remove(here + "/base.base", e);  // an older map's: not moved to bases/ any more
        r.message = "Base renomeada: " + name;
    } else if (r.ok) {
        r.message = "Base copiada: " + name + " (agora em uso)";
    }
    return r;
}
