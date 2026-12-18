// The base file (base_file.h): written and read back the same, bad lines refused, never run as Lua; a map whose lot holds
// a base loads it, and the editor writes it again without losing anything.
#include "base_file.h"
#include "editor.h"
#include "scene.h"
#include "support.h"
#include <filesystem>
#include <fstream>

namespace {

const char* FILE_TEXT =
    "-- Base (feita pelo editor; plano-bases.md). So dados: o jogo nunca roda isto.\n"
    "base 1\n"
    "lot 10 0 -5 60 40\n"
    "edge north\n"
    "hour 22.5\n"
    "season winter\n"
    "objective keycard\n"
    "building Posto 2 0 3 90\n"
    "building Posto -10 0 3 0 as Posto 2\n"
    "piece block_a 1.5 0.5 -2 30 0.5 0.5 0.5\n"
    "piece block_a 3 0.5 -2 0 0.5 1 0.25 paint ff0000 - - - - 00ff00 spot 0 0 0 0 Posto in Posto 3\n"
    "fence wall 2.85 closed -20 -15 20 -15 20 15 -20 15 gaps 0 0.5 4 gates 0\n"
    "fence cable 7 open 0 0 5 5\n"
    "patrol patrol_001 B\n"
    "point -5 -5 wait 2\n"
    "point 5 -5\n";

const char* LEVEL = R"(
ground {}
character { name = "player", x = 0, y = 1, z = -40, height = 1.8, radius = 0.3 }
archetype { name = "block_a" }
patrols { behavior = "soldier" }
building { name = "Posto", pieces = { { "block_a", 0, 0, 0, 2, 0.1, 1.5 }, { "block_a", 1.5, 1, 0, 0.1, 1, 1.5 }, { "block_a", -1, 0.5, 1, 0.3, 0.3, 0.3, 45 } } }
)";

std::string folder_with(const std::string& base, const std::string& placed = "") {
    const std::string folder = (std::filesystem::temp_directory_path() / "claie_base_test").string();
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder + "/maps/m");
    std::ofstream(folder + "/behaviors.lua") << "behavior(\"soldier\", function(self) end)\n";
    std::ofstream(folder + "/level.lua") << LEVEL;
    std::ofstream(folder + "/maps/m/placed.lua") << placed;
    if (!base.empty()) std::ofstream(folder + "/maps/m/base.base", std::ios::binary) << base;
    return folder;
}

}  // namespace

void tests_base_file() {
    test("base: ler e escrever de novo da o mesmo arquivo", [] {
        BaseFile b;
        check(read_base(FILE_TEXT, b).empty(), read_base(FILE_TEXT, b));
        check(write_base(b) == FILE_TEXT, write_base(b));
        check(b.buildings.size() == 2 && b.buildings[1].group == "Posto 2" && b.pieces[1].group == "Posto 3" && b.pieces[1].paint[5] == 0x00ff00 &&
                  b.fences[0].gaps.size() == 1 && b.fences[0].gaps[0].gate && b.patrols[0].grade == "B" && b.patrols[0].points[0].wait == 2 &&
                  b.lot.edge == "north" && b.lot.hour == 22.5,
              "campos lidos");
        BaseFile again;
        check(read_base(write_base(b), again).empty() && again == b, "ida e volta");
    });
    test("base: linhas erradas recusadas com o numero da linha; Lua nunca roda", [] {
        const std::string head = "base 1\nlot 0 0 0 10 10\n";
        auto refused = [&](const std::string& text, const std::string& says) {
            BaseFile b;
            const std::string why = read_base(text, b);
            check(contains(why, says), "'" + text + "' -> " + why);
        };
        refused("", "primeira linha");
        refused("lot 0 0 0 10 10\n", "primeira linha");
        refused("base 2\n", "mais nova");
        refused("base 1\n", "falta a linha lot");
        refused(head + "os.exit(1)\n", "linha 3: palavra desconhecida");
        refused(head + "building Posto 1 2\n", "linha 3");
        refused(head + "point 1 2\n", "antes de uma patrol");
        refused(head + "patrol p D\n", "C|B|A");
        refused(head + "patrol p C\n", "sem pontos");
        refused(head + "objective ouro\n", "keycard");
        refused(head + "edge up\n", "south");
        refused(head + "piece block_a 0 0 0 0 1 1 0\n", "maior que zero");
        refused(head + "piece block_a 0 0 0 0 1 1 1 in\n", "in <grupo>");
        refused(head + "fence lava 2 open 0 0 1 1\n", "nao existe");
        refused(head + "fence wall 2 half 0 0 1 1\n", "open ou closed");
        refused(head + "lot 0 0 0 1 1\n", "duas vezes");
        refused(head + "hour 25\n", "0 a 24");
    });
    test("base: o mapa com base.base carrega os predios, pecas, muros e a patrulha no lote", [] {
        std::string error;
        auto j = new_match(folder_with(FILE_TEXT), error, "m");
        check(j != nullptr, error);
        if (!j) return;
        World& w = j->world;
        check(w.base.on && w.base.x == 10 && w.base.edge == "north", "lote");
        check(w.placed.size() == 3 + 3 + 2, "pecas: " + std::to_string(w.placed.size()));
        const Placement& first = w.placed[0];  // Posto at (12, 0, -2), turned 90: its floor
        check(first.name == "base_1" && std::fabs(first.x - 12) < 1e-9 && std::fabs(first.z + 2) < 1e-9 && first.group == "Posto" && !first.spot.empty(),
              "primeiro predio: " + first.name + " " + std::to_string(first.x) + " " + std::to_string(first.z));
        check(w.placed[3].group == "Posto 2" && find_object(w, "base_1") != nullptr, "segundo predio e objetos");
        check(w.fences.size() == 2 && std::fabs(w.fences[0].points[0].x + 10) < 1e-9 && w.fences[1].kind == "cable", "muro e fio no lugar do lote");
        check(w.patrols.size() == 1 && w.patrols[0].points[0].x == 5 && find_object(w, "patrol_001") != nullptr, "patrulha e soldado");
    });
    test("base: o editor escreve a base de novo igual, e o placed.lua sem ela", [] {
        std::string error;
        auto j = new_match(folder_with(FILE_TEXT, "place { name = \"placed_1\", archetype = \"block_a\", x = 200, y = 0.5, z = 0, box = { 1, 1, 1 } }\n"), error, "m");
        check(j != nullptr, error);
        if (!j) return;
        Edits e;
        e.load(j->world);
        check(e.base_text() == FILE_TEXT, e.base_text());
        const std::string lua = e.to_lua();
        check(contains(lua, "placed_1") && !contains(lua, "base_") && !contains(lua, "fence"), lua);
        // a piece of a building moved: the building is written as its pieces
        check(e.run("move base_2 13.5 1 -2.2").ok, "mover");
        const std::string changed = e.base_text();
        check(contains(changed, "building Posto -10 0 3 0 as Posto 2") && !contains(changed, "building Posto 2 0 3 90") && contains(changed, " in Posto\n"), changed);
        check(e.run("base_lot off").ok && !e.has_base() && contains(e.to_lua(), "base_2"), "sem base: tudo no placed.lua");
        check(e.run("undo").ok && e.has_base(), "desfazer");
    });
    test("base: base_lot leva o que esta no lote para a base (predio pelo nome)", [] {
        std::string error;
        auto j = new_match(folder_with(""), error, "m");
        check(j != nullptr, error);
        if (!j) return;
        Edits e;
        e.load(j->world);
        check(e.run("place building/Posto 5 0 5 180").ok && e.run("place block_a 1 0.5 1").ok && e.run("place block_a 90 0.5 1").ok, "colocar");
        check(e.run("patrol_new 0 0").ok && e.run("patrol_add patrol_001 4 0").ok, "patrulha");
        check(contains(e.run("base_lot 0 0 40 40 west").message, "1 grupos, 4 pecas, 0 muros e fios, 1 patrulhas"), "comando");
        const std::string text = e.base_text();
        check(contains(text, "lot 0 0 0 40 40\nedge west\n") && contains(text, "building Posto 5 0 5 180\n") && contains(text, "piece block_a 1 0.5 1 0 0.5 0.5 0.5\n") &&
                  contains(text, "patrol patrol_001 C\npoint 0 0\npoint 4 0\n"),
              text);
        check(!contains(e.to_lua(), "x = 5,") && contains(e.to_lua(), "x = 90,"), e.to_lua());
        check(e.map_patrols(e.patrols()).empty(), "patrulha so na base");
        BaseFile b;
        check(read_base(text, b).empty(), "le de volta");
    });
}
