#include "player_keys.h"

std::array<std::string, 2> PlayerKeys::gather(Controls& c, bool aims) {
    std::array<std::string, 2> commands;
    for (size_t k = 0; k < 2; k++) {
        PlayerInput& p = c.player[k];
        PlayerInput& q = pressed[k];
        if (k == 0) p.aim = p.aim || aim, p.fire = p.fire || fire;
        if (!aims) p.aim = false, p.action = p.action || (k == 1 && p.reload), p.reload = false;
        if (p.aim) p.attack = false;  // the trigger, not the blow
        p.jump = q.jump = p.jump || q.jump, p.action = q.action = p.action || q.action;
        p.crouch = q.crouch = p.crouch || q.crouch, p.reload = q.reload = p.reload || q.reload;
        p.attack = q.attack = p.attack || q.attack, p.toss = q.toss = p.toss || q.toss;
        p.fire = p.fire || q.fire, q.fire = p.aim && p.fire;
        commands[k] = aim_command(p, seen);
    }
    return commands;
}

std::string PlayerKeys::hold(const std::string& line) {
    const bool on = line.size() > 3 && line.rfind(" on") == line.size() - 3;
    if (line.rfind("hold aim ", 0) == 0) return aim = on, line;
    if (line.rfind("hold fire ", 0) == 0) return fire = on, line;
    return "erro: hold aim|fire on|off";
}
