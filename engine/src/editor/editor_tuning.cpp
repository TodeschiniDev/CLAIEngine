// The game numbers (tunable{}) from the Ajustes do jogo panel or the conversation:
// tune NAME value | tune_reset NAME | tune_reset_all. Valid at once; the app then writes game/tuning.lua.
#include "editor.h"
#include <cstdio>

EditResult Editor::tune_command(const std::string& command, World& w) {
    EditResult t;
    char name[128] = "";
    double value = 0;
    if (command == "tune_reset_all") {
        reset_tuning(w);
    } else if (std::sscanf(command.c_str(), "tune_reset %127s", name) == 1) {
        bool found = false;
        for (const Tunable& k : w.tunables)
            if (k.name == name) value = k.value, found = true;
        t.message = found ? set_tuning(w, name, value) : std::string("ajuste '") + name + "' nao existe";
    } else if (std::sscanf(command.c_str(), "tune %127s %lf", name, &value) == 2) {
        t.message = set_tuning(w, name, value);
    } else {
        t.message = "erro: tune NOME valor, tune_reset NOME ou tune_reset_all. Exemplo: tune RUN_SPEED 7";
    }
    t.ok = t.message.empty();
    if (t.ok) tuning_changed = true, t.message = "ajuste mudado (vale na hora; salvo em game/tuning.lua)";
    return message = t.message, t;
}
