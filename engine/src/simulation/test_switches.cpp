// The owner's test switches (test_switch{} in the level): turning one on or off from a key, the editor or the conversation.
#include "commands.h"

std::string toggle_switch(Game& j, const std::string& name) {
    for (const TestSwitch& s : j.world.test_switches) {
        if (s.name != name) continue;
        bool on = false;
        if (s.view) {  // picture only: at once, even with the editor open (the match is paused there)
            on = !j.world.views[name];
            j.world.views[name] = on;
        } else {  // the match: through the queue, so a replay repeats it (counts on the next step)
            int queued = 0;
            for (const InputEntry& e : j.queue) queued += e.player == -1 && e.command == "switch " + name;
            on = j.world.state.switches[name] != (queued % 2 == 0);
            j.queue.push_back({0, -1, "switch " + name});
        }
        return s.text + (on ? ": ligado" : ": desligado");
    }
    return "erro: nao ha chave de teste '" + name + "' (test_switch{} no jogo)";
}

bool switch_is_on(const World& w, const std::string& name) {
    for (const TestSwitch& s : w.test_switches)
        if (s.name == name) {
            auto it = s.view ? w.views.find(name) : w.state.switches.find(name);
            return it != (s.view ? w.views.end() : w.state.switches.end()) && it->second;
        }
    return false;
}
