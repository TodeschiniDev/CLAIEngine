#include "menu.h"
#include <cstdlib>
#include <sstream>

void Menus::open(Mode m, std::string t, std::vector<std::pair<std::string, std::string>> o) {
    state = m, title = std::move(t), detail.clear(), options = std::move(o), selected = 0;
}

void Menus::show_start(const StartMenu& m) {
    if (!m.exists) return close();
    std::vector<std::pair<std::string, std::string>> o;
    for (const auto& [text, command] : m.options) o.push_back({text, "play " + command});
    o.push_back({"quit", "quit"});
    open(Mode::initial, m.title, o);
}

void Menus::show_pause(bool invading) {
    open(Mode::pause, "paused", {{"resume", "resume"}, {"restart", "restart"}, invading ? std::pair{"leave_invasion", "invade_off"} : std::pair{"invade", "invade_pick"}, {"quit", "quit"}});
}

void Menus::show_finish(const std::string& key, const std::string& lines, bool invading) {
    if (invading) open(Mode::finish, key, {{"play_again", "start_menu"}, {"leave_invasion", "invade_off"}, {"quit", "quit"}});
    else open(Mode::finish, key, {{"play_again", "start_menu"}, {"quit", "quit"}});
    detail = lines;
}

void Menus::show_list(const std::string& t, std::vector<std::pair<std::string, std::string>> o) {
    o.push_back({"back", "resume"});
    open(Mode::list, t, std::move(o));
}

std::string Menus::handle(const Controls& c) {
    if (!is_open() || options.empty()) return "";
    if (c.toggle_pause && (state == Mode::pause || state == Mode::list)) return close(), "resume";
    if (c.menu_up) selected = (selected + options.size() - 1) % options.size();
    if (c.menu_down) selected = (selected + 1) % options.size();
    if (!c.confirm) return "";
    std::string action = options[selected].second;
    if (action != "quit") close();
    return action;
}

Overlay Menus::draw(const Strings& t, const Font& f, int width, int height) const {
    Overlay overlay;
    if (!is_open()) return overlay;
    const float L = float(width), A = float(height), large = A * 0.08f, text_size = A * 0.045f;
    overlay.rects.push_back({0, 0, L, A, {0.01f, 0.015f, 0.03f, state == Mode::initial ? 0.75f : 0.6f}});
    auto centered = [&](const std::string& s, float y, float len, const float color[4]) {
        Overlay::Text x;
        x.text = s, x.size = len, x.x = (L - f.width(s, len)) / 2, x.y = y;
        for (int i = 0; i < 4; i++) x.color[i] = color[i];
        overlay.texts.push_back(x);
    };
    const float bright[4] = {0.95f, 0.88f, 0.7f, 1}, dim[4] = {0.6f, 0.62f, 0.7f, 0.9f}, lit[4] = {1, 0.8f, 0.4f, 1};
    if (!title.empty()) centered(t(title), A * 0.3f, large, bright);
    float top = A * 0.5f;
    std::istringstream lines(detail);
    for (std::string line; std::getline(lines, line); top += text_size * 1.3f) {
        const size_t gap = line.find(' ');
        centered(t(line.substr(0, gap)) + (gap == std::string::npos ? "" : line.substr(gap)), top - text_size, text_size * 0.8f, dim);
    }
    if (!detail.empty()) top += text_size * 0.6f;
    for (size_t i = 0; i < options.size(); i++) {
        std::string s = t(options[i].first);
        centered(i == selected ? "> " + s + " <" : s, top + float(i) * text_size * 1.6f, text_size,
                     i == selected ? lit : dim);
    }
    return overlay;
}

std::string Menus::describe(const Strings& t) const {
    if (!is_open()) return "jogando (sem menu)";
    std::string r = t(title) + ":";
    for (char c : detail.empty() ? detail : " " + detail + ";") r += c == '\n' ? ',' : c;
    for (size_t i = 0; i < options.size(); i++) r += i == selected ? " [" + t(options[i].first) + "]" : " " + t(options[i].first);
    return r;
}

std::string Menus::choose(size_t n) {
    if (!is_open() || n < 1 || n > options.size()) return "";
    selected = n - 1;
    Controls c;
    c.confirm = true;
    return handle(c);
}

std::string Menus::conversation(const std::string& line, bool invading, const Strings& t, const std::function<void(const std::string&)>& act) {
    std::string a = line == "menu pause" ? (show_pause(invading), std::string("resume")) : choose(size_t(std::atoi(line.c_str() + 5)));
    if (a.empty()) return "erro: nao ha menu aberto ou opcao " + line.substr(5);
    act(a);
    return "escolhido: " + a + ". " + describe(t);
}
