// The game numbers (tunable{}) from the Ajustes do jogo panel or the conversation:
// tune NAME value | tune_reset NAME | tune_reset_all. Valid at once; the app then writes game/tuning.lua.
// inspect NAME [point]: opens the clicked character's window (as a click on it, or on its patrol point).
#include "editor.h"
#include <cstdio>

EditResult Editor::tune_command(const std::string& command, World& w) {
    EditResult t;
    char name[128] = "";
    double value = 0;
    int point = -1;
    if (std::sscanf(command.c_str(), "inspect %127s %d", name, &point) >= 1) {  // as a click on it (or its point)
        t.ok = find_object(w, name) != nullptr;
        if (t.ok) inspected = name, inspected_point = point;
        t.message = t.ok ? std::string("janela de ") + name + " aberta" : std::string("erro: nao ha personagem ") + name;
        return message = t.message, t;
    }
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

std::string Editor::pick_character(const World& w, const float from[3], const float dir[3], float& along) const {
    std::string best;
    for (const Object& o : w.state.objects) {
        if (o.behavior.empty() || o.shape != ShapeKind::capsule) continue;
        const Vector3 p = w.physics.position(o.body);
        const float to[3] = {float(p.x) - from[0], float(p.y) - from[1], float(p.z) - from[2]};
        const float a = to[0] * dir[0] + to[1] * dir[1] + to[2] * dir[2];
        const float away2 = to[0] * to[0] + to[1] * to[1] + to[2] * to[2] - a * a;
        const float r = float(o.half_height);
        if (a > 0 && away2 < r * r && a < along) along = a, best = o.name;
    }
    return best;
}
