#pragma once
#include "replay.h"
#include "script.h"
#include <functional>
#include <optional>
#include <string>
#include <vector>

// A loaded game: world, scripts, match recording and what the conversation needs.
struct Game {
    World world;
    Scripts scripts;
    std::string folder, map;  // map: which of the game's maps ("" = a game with only one, in the folder itself)
    std::vector<InputEntry> queue;  // entradas que valem no proximo passo
    Recording recording;          // sempre gravando desde o carregamento
    std::optional<Snapshot> saved;
    bool paused = false;
    bool quit = false;
    std::optional<Recording> follow;  // a recorded match whose inputs it plays (recorded_test.h: "follow")
    size_t follow_next = 0;
    std::function<void(const Game&)> stepped;  // after each step of the command "step" (the app keeps it: rewind.h)
};

// Loads behaviors.lua and level.lua from the folder (loading.cpp). The place itself comes from folder/maps/<map>/
// (placed.lua, terrain/, roads/, patrols/ and the Lua files only that map has); without map, from the folder.
// base: which of the map's bases (base_slots.h); "" = the one it opens with.
void load(Game& j, const std::string& folder, const std::string& map = "", const std::string& base = "");
std::string map_folder(const std::string& folder, const std::string& map);
std::string read_text_file(const std::string& path);  // throws when it is missing; line ends become \n

// Um passo: aplica a fila de entradas, grava, roda comportamentos e fisica, poe marcas.
void step_once(Game& j);

// Replays a recording in a new game and says if it matched (or where it diverged). One line.
std::string verify(const Recording& g, const std::string& folder, const std::string& map = "");

// Answers one command line with a short one-line reply.
std::string respond(Game& j, const std::string& line);
// A test switch on or off (test_switches.cpp); the message says which and how it is now.
std::string toggle_switch(Game& j, const std::string& name);
