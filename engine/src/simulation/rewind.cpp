// The editor's time bar (rewind.h).
#include "rewind.h"
#include <algorithm>
#include <cstdio>

void remember(Rewind& r, const Game& j) {
    const uint64_t step = j.world.state.step;
    if (!r.past.empty() && step != r.past.back().first + 1)  // a new match, or steps nobody kept: never with gaps
        r.past.clear(), r.inputs.clear(), r.back = false;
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

namespace {
std::string pose_of(const State& s, const std::string& name) {
    for (const Object& o : s.objects)
        if (o.name == name)
            if (auto v = o.values.find("pose"); v != o.values.end() && v->second.text) return v->second.str;
    return "";
}
}  // namespace

bool pose_span(const Rewind& r, uint64_t step, uint64_t& from, uint64_t& to) {
    if (r.past.empty() || step < r.first() || step > r.last()) return false;
    const State& here = r.past[size_t(step - r.first())].second.state;
    for (const Object& o : here.objects) {
        const std::string pose = pose_of(here, o.name);
        if (pose.empty()) continue;
        size_t a = size_t(step - r.first()), b = a;
        while (a > 0 && pose_of(r.past[a - 1].second.state, o.name) == pose) a--;
        while (b + 1 < r.past.size() && pose_of(r.past[b + 1].second.state, o.name) == pose) b++;
        from = r.first() + (a > 0 ? a - 1 : 0), to = r.first() + std::min(b + 1, r.past.size() - 1);
        return true;
    }
    return false;
}

std::string redo_from(Rewind& r, Game& j, uint64_t from) {
    if (!r.back) return "";
    const uint64_t shown = j.world.state.step;
    go_to(r, j, from);
    play_again(r, j);
    go_to(r, j, shown);
    return " (refeito do passo " + std::to_string(from) + ")";
}

std::string time_command(Rewind& r, Watch& w, Game& j, const std::string& command) {
    if (unsigned long long at = 0; std::sscanf(command.c_str(), "rewind %llu", &at) == 1) return go_to(r, j, at);
    if (command == "redo") return play_again(r, j);
    if (command != "watch" && command != "watch_slow") return "";
    if (command == "watch_slow") return (w.slow = !w.slow) ? "camera lenta" : "velocidade normal";
    if (w.on) return w.on = false, "parado";
    if (!r.back || !pose_span(r, j.world.state.step, w.from, w.to)) return "erro: pare a barra num quadro de uma animacao";
    w.on = true, w.frames = 0;
    return "vendo o lance: passos " + std::to_string(w.from) + " a " + std::to_string(w.to);
}

void watch_frame(Rewind& r, Watch& w, Game& j, double seconds) {
    if (w.redo) {  // live: the pose shown played again with the new number
        w.redo = false;
        uint64_t from = 0, to = 0;
        if (w.on) redo_from(r, j, w.from);
        else if (pose_span(r, j.world.state.step, from, to)) redo_from(r, j, from);
    }
    if (w.on && r.back)  // through the kept frames, round and round
        for (w.frames += seconds * 60 * (w.slow ? 0.25 : 1); w.frames >= 1; w.frames -= 1) {
            const uint64_t at = j.world.state.step;
            go_to(r, j, at >= w.to || at < w.from ? w.from : at + 1);
        }
    if (!r.back) w.on = false;
}
