#pragma once
#include "world.h"
#include "video.h"
#include <functional>
#include <string>
#include <vector>

// Window menus: start (level's start_menu{}), pause, match end. Presentation only: a choice that changes
// the match becomes a queued input (player 0 command). Testable without a screen.
class Menus {
public:
    enum class Mode { playing, initial, pause, finish, list };
    Mode mode() const { return state; }
    bool is_open() const { return state != Mode::playing; }

    void show_start(const StartMenu& m);  // sem menu_inicial: comeca jogando
    // invading (invasion_play.h): its own options (leave it), else "invade" (choose a base).
    void show_pause(bool invading = false);
    // detail: lines "key value" under the title (game.finish).
    void show_finish(const std::string& key, const std::string& detail = "", bool invading = false);
    // A list to choose from (text key or plain text, action); Esc goes back to the game.
    void show_list(const std::string& title, std::vector<std::pair<std::string, std::string>> options);
    void close() { state = Mode::playing; }

    // Reads controls with the menu open. Returns what to do: "" (nothing), "continuar", "recomecar",
    // "sair", "inicio" (partida nova pelo menu inicial) ou "play <comando>".
    std::string handle(const Controls& c);
    std::string choose(size_t n);  // option n (1 = first) as if confirmed; "" if none

    Overlay draw(const Strings& t, const Font& f, int width, int height) const;
    std::string describe(const Strings& t) const;  // para a conversa: "Pausado: [Continuar] Recomeçar Sair"
    // The conversation's "menu <n>" (picks option n, from 1) and "menu pause" (as Esc): act does the choice; the answer.
    std::string conversation(const std::string& line, bool invading, const Strings& t, const std::function<void(const std::string&)>& act);

private:
    Mode state = Mode::playing;
    std::string title, detail;
    std::vector<std::pair<std::string, std::string>> options;  // chave de texto, acao
    size_t selected = 0;
    void open(Mode m, std::string t, std::vector<std::pair<std::string, std::string>> o);
};
