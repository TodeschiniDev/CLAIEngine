// A base in a file (plano-bases.md step 1): data only, never Lua. <map>/base.base holds what is on the map's lot (BaseLot):
// buildings by name (building{} of the level: its pieces are the game's, never the file's), loose pieces, walls and cable
// lines, patrols with their grade, objectives. Coordinates from the lot's middle. One line each; "--" starts a comment:
//   base 1                                  the format's version (first line)
//   lot <x> <y> <z> <width> <depth>         where its middle is in the map, its sides (m)
//   edge south | hour 22 | season <w> | faction <w> | look <w> | objective keycard
//   entry <x> <z>                           where an invasion may start (one line each, in order)
//   border <x z x z ...>                    a closed line: leaving it with the objective wins
//   building <Name> <x> <y> <z> <yaw> [as <group>]
//   piece <archetype> <x> <y> <z> <yaw> <hx> <hy> <hz> [paint <6 x rrggbb|->] [spot <x y z yaw Name>] [in <group>]
//   fence <kind> <height> <open|closed> <x z x z ...> [gaps <stretch along width ...>] [gates <i ...>]
//   patrol <name> <C|B|A>, then its points: point <x> <z> [wait <s>]
// A building with its own changes (pieces moved, taken, painted) is written as its pieces ("piece ... in <group>"): nothing is lost.
#pragma once
#include "patrol.h"
#include "world.h"
#include <string>
#include <vector>

inline constexpr int BASE_VERSION = 1;

struct BaseBuilding {
    std::string name;   // building{} of the level
    double x = 0, y = 0, z = 0, yaw = 0;
    std::string group;  // as the editor calls it ("Guarita 2"); "" = its name
    bool operator==(const BaseBuilding&) const = default;
};

struct BaseFile {
    BaseLot lot;
    std::vector<BaseBuilding> buildings;
    std::vector<Placement> pieces;  // without names
    std::vector<Fence> fences;      // without names
    std::vector<Patrol> patrols;
    bool operator==(const BaseFile&) const = default;
};

std::string write_base(const BaseFile& b);
// "" = read; else what is wrong, with the line's number. Older versions are brought up to BASE_VERSION.
std::string read_base(const std::string& text, BaseFile& out);

// A ready-made building's pieces where it stands (named "", group set, spot on three of them).
std::vector<Placement> building_pieces(const std::vector<Placement>& ready, const std::string& name, double x, double y, double z,
                                       double yaw, const std::string& group);
// Puts a base on the world as it loads: its pieces (named base_<n>), fences, patrols; world.base = its lot. "" = done, else why not.
std::string put_base(World& w, const BaseFile& b);
