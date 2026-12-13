// Controles: teclas, alavanca e botoes viram comandos de texto (relativos a camera).
#include "support.h"
#include "scene.h"
#include "script.h"
#include <cmath>
#include <cstdio>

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
    test("com controls{ walk }, as teclas andam e Shift corre; agachar e atacar viram comandos", [] {
        View v;
        v.yaw = 0;
        bool walking = false;
        PlayerInput c;
        c.forward = true;
        check(player_command(c, v, walking, 0.45) == "move 0.000 -0.450", player_command(c, v, walking, 0.45));
        c.run = true;
        check(player_command(c, v, walking, 0.45) == "move 0.000 -1.000", "Shift corre");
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
    test("mirar vira um comando a parte, com a linha do meio da tela e o gatilho", [] {
        View v;
        v.yaw = 0, v.tilt = 0, v.distance = 2;
        v.target[0] = 1, v.target[1] = 1.5f, v.target[2] = 3;
        PlayerInput c;
        check(aim_command(c, v).empty(), "sem mirar");
        c.aim = c.fire = true;
        double e[3], d[3];
        int trigger = 0;
        check(std::sscanf(aim_command(c, v).c_str(), "aim %lf %lf %lf %lf %lf %lf %d", e, e + 1, e + 2, d, d + 1, d + 2, &trigger) == 7 && trigger == 1, aim_command(c, v));
        for (int i = 0; i < 3; i++) check(std::fabs(e[i] + d[i] * 2 - v.target[i]) < 0.01, "a linha nao passa no meio da tela");
    });
    test("game.aim le a mira; game.command nao a confunde com os outros comandos", [] {
        World m;
        Scripts s;
        s.run_text("behavior('p', function(self) local x,y,z,dx,dy,dz,t = game.aim(1) game.set(self, 'x', x) game.set(self, 't', t and 1 or 0)"
                   " game.set(self, 'c', game.command(1)) end)", "behaviors.lua", m);
        m.loading = true;
        s.run_text("character { name = 'p', position = {0, 5, 0}, behavior = 'p' }", "level.lua", m);
        m.loading = false;
        m.state.inputs = {{0, 1, "aim 7 1 2 0 0 1 1"}, {0, 1, "reload"}};
        step(s, m);
        auto& v = m.state.objects[0].values;
        check(v["x"].number == 7 && v["t"].number == 1 && v["c"].str == "reload", "x " + num(v["x"].number) + " comando " + v["c"].str);
    });
}
