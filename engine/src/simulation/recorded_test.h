#pragma once
#include "commands.h"
#include <string>
#include <vector>

// Tests the owner records by playing (owner, 17/12/2026: he does in seconds what Claude does blind in minutes).
// "Gravar teste": his match since it began (R or loading) + what he says should happen + the facts that settled
// at the end: the objects' values (game.set) that changed since the start and held still the last second, and the
// objects gone or come. The game's tests replay his inputs on the map as it is now and check the facts: the level
// may change (it is not a replay check), but a moved thing or other numbers may break one: he records it again.
// File: game/recorded_tests/<name>.txt, text. It ends at the frame shown: the Linha do tempo stopped back in time
// cuts it there (owner's idea); it begins where the match did (F9 starts again). 'start': the player's starting place
// chosen in the editor (nullptr: the level's), played again the same. The owner's button "Gravar para o Claude"
// (17/12/2026) writes game/recordings/gravacao_<ddmm_hhmmss>.txt: to show Claude something, not a test; Claude plays it
// ("follow") and looks, and alone decides whether it becomes one (moves it to recorded_tests, trims the facts).

// Writes it; the reply says what was kept (or why not: the map changed during the match, too short...).
std::string record_test(const Game& j, const std::string& name, const std::string& says, const std::string& path,
                        const float* start = nullptr, bool problem = false);
// Plays the inputs of a recorded file in j from now (j just started again) and puts the player where it began.
std::string follow_recorded(Game& j, const std::string& text);

// "record_test <name> <what should happen>" (the editor's button): writes folder/recorded_tests/<name>.txt;
// "record <what happened>" (his button): folder/recordings/, named by the clock; "follow <name>": follow_recorded. "" = not it.
std::string record_test_command(Game& j, const std::string& command, const std::string& folder, const float* start);
// Plays one file again: "" = every fact as recorded, else what differs (Portuguese, one line).
std::string run_recorded_test(const std::string& text, const std::string& folder);
// "says" of a file (for the test's name).
std::string recorded_test_says(const std::string& text);
// The files in folder/recorded_tests, by name.
std::vector<std::string> recorded_tests(const std::string& folder);
