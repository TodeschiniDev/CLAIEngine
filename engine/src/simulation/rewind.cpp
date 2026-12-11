// The editor's time bar (rewind.h).
#include "rewind.h"
#include <algorithm>

void remember(Rewind& r, const Game& j) {
    const uint64_t step = j.world.state.step;
    if (!r.past.empty() && step <= r.past.back().first) r.past.clear(), r.inputs.clear(), r.back = false;
    r.past.emplace_back(step, snapshot(j.world));
    while (r.past.size() > r.keep) r.past.pop_front();
}

std::string go_to(Rewind& r, Game& j, uint64_t step) {
    if (r.past.empty()) return "erro: nada guardado ainda (jogue um pouco)";
    step = std::clamp(step, r.first(), r.last());
    if (!r.back) {  // the inputs of the kept steps, before anything is cut
        r.inputs.clear();
        for (const InputEntry& e : j.recording.inputs)
            if (e.step + 1 >= r.first()) r.inputs.push_back(e);
        r.back = true;
    }
    restore(j.world, r.past[size_t(step - r.first())].second);
    j.queue.clear();
    return "passo " + std::to_string(step) + " (" + std::to_string(step - r.first()) + " de " +
           std::to_string(r.last() - r.first()) + ")";
}

std::string play_again(Rewind& r, Game& j) {
    if (!r.back) return "erro: volte no tempo primeiro";
    const uint64_t from = j.world.state.step, to = r.last();
    while (!r.past.empty() && r.past.back().first > from) r.past.pop_back();
    j.recording.truncate(from);
    j.queue.clear();
    while (j.world.state.step < to) {
        for (const InputEntry& e : r.inputs)
            if (e.step == j.world.state.step) j.queue.push_back({0, e.player, e.command});
        step_once(j);
        r.past.emplace_back(j.world.state.step, snapshot(j.world));
    }
    return "refeito do passo " + std::to_string(from) + " ao " + std::to_string(to) + " com os numeros de agora";
}

void leave(Rewind& r, Game& j) {
    if (!r.back) return;
    const uint64_t now = j.world.state.step;
    while (!r.past.empty() && r.past.back().first > now) r.past.pop_back();
    j.recording.truncate(now);
    r.inputs.clear();
    r.back = false;
}
