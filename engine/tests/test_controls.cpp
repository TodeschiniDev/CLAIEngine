// Controles: teclas, alavanca e botoes viram comandos de texto (relativos a camera).
#include "support.h"
#include "scene.h"

void tests_controls() {
    test("teclas viram comando relativo a camera", [] {
        View v;
        v.yaw = 0;
        bool walking = false;
        PlayerInput c;
        c.forward = true;
        check(player_command(c, v, walking) == "move 0.000 -1.000", player_command(c, v, walking));
        c.forward = false;
        check(player_command(c, v, walking) == "move 0 0", "soltar a tecla para o heroi");
        check(player_command(c, v, walking).empty(), "parado nao manda nada");
        c.jump = c.right = true;
        check(player_command(c, v, walking) == "jump", "pular tem prioridade");
    });
    test("alavanca pela metade: comando pela metade (andar em vez de correr)", [] {
        View v;
        v.yaw = 0;
        bool walking = false;
        PlayerInput c;
        c.forward = true, c.stick[1] = 0.25f;
        check(player_command(c, v, walking) == "move 0.000 -0.250", player_command(c, v, walking));
    });
    test("Shift anda devagar; agachar e atacar viram comandos", [] {
        View v;
        v.yaw = 0;
        bool walking = false;
        PlayerInput c;
        c.forward = c.slow = true;
        check(player_command(c, v, walking) == "move 0.000 -0.350", player_command(c, v, walking));
        c.crouch = true;
        check(player_command(c, v, walking) == "crouch", "agachar");
        c.crouch = false, c.attack = true;
        check(player_command(c, v, walking) == "attack", "atacar");
    });
    test("botao de acao vira comando", [] {
        View v;
        bool walking = false;
        PlayerInput c;
        c.action = c.forward = true;
        check(player_command(c, v, walking) == "action", player_command(c, v, walking));
    });
}
