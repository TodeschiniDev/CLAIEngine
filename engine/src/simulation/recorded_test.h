#pragma once
#include "commands.h"
#include <string>
#include <vector>

// Tests the owner records by playing (owner, 17/12/2026: he does in seconds what Claude does blind in minutes).
// "Gravar teste": his match since it began (R or loading) + what he says should happen + the facts that settled
// at the end: the objects' values (game.set) that changed since the start and held still the last second, and the
// objects gone or come. The game's tests replay his inputs on the map as it is now and check the facts: the level
// may change (it is not a replay check), but a moved thing or other numbers may break one: he records it again.
// File: game/recorded_tests/<name>.txt, text.

// Writes it; the reply says what was kept (or why not: the map changed during the match, too short...).
std::string record_test(const Game& j, const std::string& name, const std::string& says, const std::string& path);

// "record_test <name> <what should happen>" (the editor's button): writes folder/recorded_tests/<name>.txt. "" = not it.
std::string record_test_command(const Game& j, const std::string& command, const std::string& folder);
// Plays one file again: "" = every fact as recorded, else what differs (Portuguese, one line).
std::string run_recorded_test(const std::string& text, const std::string& folder);
// "says" of a file (for the test's name).
std::string recorded_test_says(const std::string& text);
// The files in folder/recorded_tests, by name.
std::vector<std::string> recorded_tests(const std::string& folder);
