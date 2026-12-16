// Holding G / LB: "toss ..." each step with the arc's height; letting go sends "throw" once; cancelling sends nothing.
#include "support.h"
#include "player_keys.h"
#include "scene.h"

void tests_toss() {
    test("segurar G mostra o arco, a roda muda a altura, soltar joga, botao direito desiste", [] {
        PlayerKeys keys;
        Controls c;
        c.player[0].toss = true, c.player[0].lift = 2;  // two wheel clicks up
        std::string held = keys.gather(c, true)[0];
        check(held.rfind("toss ", 0) == 0 && held.substr(held.size() - 4) == "0.60", "segurando: " + held);
        Controls up;
        bool walking = false;
        keys.gather(up, true);
        check(up.player[0].thrown && player_command(up.player[0], View{}, walking, 0.5) == "throw", "soltar devia jogar");
        keys.stepped();
        Controls again;
        keys.gather(again, true);
        check(!again.player[0].thrown, "jogou duas vezes");
        Controls hold;
        hold.player[0].toss = true;
        keys.gather(hold, true);
        Controls give_up;
        give_up.player[0].toss = true, give_up.player[0].aim = true;
        check(keys.gather(give_up, true)[0].empty() && !give_up.player[0].aim, "botao direito devia desistir sem mirar");
        Controls let_go;
        keys.gather(let_go, true);
        check(!let_go.player[0].thrown, "desistiu mas jogou");
    });
    test("soltar a tecla num quadro sem passo: o aviso de parar espera o passo, uma vez so", [] {
        PlayerKeys keys;
        check(keys.due(0, "move 1 0") == "move 1 0" && keys.due(0, "").empty(), "andar nao se guarda");
        check(keys.due(0, "move 0 0") == "move 0 0" && keys.due(0, "") == "move 0 0" && keys.due(1, "").empty(), "perdeu o parar");
        keys.taken(0);
        check(keys.due(0, "").empty(), "parou duas vezes");
        keys.due(0, "move 0 0");
        check(keys.due(0, "move 0 1") == "move 0 1" && keys.due(0, "").empty(), "voltou a andar: o parar velho nao vale");
    });
}
