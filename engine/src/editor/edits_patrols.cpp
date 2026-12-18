// The patrol commands of the editor (patrol_new, patrol_add, ...) and writing the route files.
#include "edits.h"
#include "edits_text.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>

EditResult Edits::patrol_command(const std::string& verb, std::istringstream& in) {
    EditResult r;
    std::vector<double> v;
    std::string name;
    if (verb == "patrol_new") {
        if (!numbers(in, 2, v)) return fail("patrol_new <x> <z>. Exemplo: patrol_new 10 5");
        int top = 0;
        for (const Patrol& p : doc.patrols) top = std::max(top, std::atoi(p.name.c_str() + 7));
        char b[32];
        std::snprintf(b, sizeof b, "patrol_%03d", top + 1);
        doc.patrols.push_back(Patrol{b, {{v[0], v[1], 0}}});
        r.patrol = b, r.patrol_point = 0;
    } else {
        if (!(in >> name)) return fail(verb + " <patrulha> ...");
        auto it = std::find_if(doc.patrols.begin(), doc.patrols.end(), [&](const Patrol& p) { return p.name == name; });
        if (it == doc.patrols.end()) return fail("patrulha '" + name + "' nao existe");
        auto& pts = it->points;
        auto point = [&](double i) { return i >= 0 && i < double(pts.size()); };
        r.patrol = name;
        if (verb == "patrol_add" && numbers(in, 2, v)) {
            pts.push_back({v[0], v[1], 0}), r.patrol_point = int(pts.size()) - 1;
        } else if (verb == "patrol_insert" && numbers(in, 3, v) && v[0] >= 1 && v[0] <= double(pts.size())) {
            pts.insert(pts.begin() + long(v[0]), PatrolPoint{v[1], v[2], 0}), r.patrol_point = int(v[0]);
        } else if (verb == "patrol_move" && numbers(in, 3, v) && point(v[0])) {
            pts[size_t(v[0])].x = v[1], pts[size_t(v[0])].z = v[2], r.patrol_point = int(v[0]);
        } else if (verb == "patrol_wait" && numbers(in, 2, v) && point(v[0]) && v[1] >= 0 && v[1] <= 600) {
            pts[size_t(v[0])].wait = v[1], r.patrol_point = int(v[0]);
        } else if (verb == "patrol_erase" && numbers(in, 1, v) && point(v[0])) {
            if (pts.size() == 1) doc.patrols.erase(it), r.patrol.clear();  // the last point: the route goes
            else pts.erase(pts.begin() + long(v[0])), r.patrol_point = std::min(int(v[0]), int(pts.size()) - 1);
        } else if (verb == "patrol_delete") {
            doc.patrols.erase(it), r.patrol.clear();
        } else {
            return fail("patrulha: patrol_new x z, patrol_add p x z, patrol_insert p <antes de> x z, patrol_move p i x z, "
                        "patrol_wait p i segundos (0 a 600), patrol_erase p i, patrol_delete p (numeros ou ponto errados)");
        }
    }
    r.patrols = true;
    r.message = r.patrol.empty() ? "patrulha apagada" : r.patrol + " mudada";
    return r;
}

const Patrol* Edits::patrol(const std::string& name) const {
    for (const Patrol& p : doc.patrols)
        if (p.name == name) return &p;
    return nullptr;
}

void Edits::save_patrols(const std::string& folder) {
    std::error_code e;
    const std::vector<Patrol> mine = map_patrols(doc.patrols);  // the base's are in its file
    for (const Patrol& old : saved_patrols)
        if (std::none_of(mine.begin(), mine.end(), [&](const Patrol& p) { return p.name == old.name; }))
            std::filesystem::remove(std::filesystem::path(folder) / patrol_path(old.name), e);
    for (const Patrol& now : mine) {
        auto was = std::find_if(saved_patrols.begin(), saved_patrols.end(), [&](const Patrol& o) { return o.name == now.name; });
        if (was != saved_patrols.end() && *was == now) continue;
        const std::filesystem::path file = std::filesystem::path(folder) / patrol_path(now.name);
        std::filesystem::create_directories(file.parent_path(), e);
        std::ofstream(file, std::ios::binary) << write_patrol(now);
    }
    saved_patrols = mine;
}
