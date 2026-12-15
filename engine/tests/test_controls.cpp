// Controles: teclas, alavanca e botoes viram comandos de texto (relativos a camera).
#include "support.h"
#include "steering.h"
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
    test("o risco do tiro sai da ponta da arma desenhada; sem arma, do ponto dado", [] {
        World m;
        Trace t;
        t.from = {0, 0, 0}, t.to = {0, 0, 10}, t.until = 5, t.holder = "p";
        m.traces = {t};
        std::vector<DrawItem> s;
        add_traces(m, SceneMeshes{}, [](const std::string& who, float out[3]) { return out[0] = 0, out[1] = 2, out[2] = 4, who == "p"; }, s);
        check(s.size() == 1 && std::fabs(s[0].model.m[14] - 7) < 0.01f && std::fabs(s[0].model.m[13] - 1) < 0.01f, "nao saiu da ponta");
        s.clear();
        add_traces(m, SceneMeshes{}, [](const std::string&, float*) { return false; }, s);
        check(s.size() == 1 && std::fabs(s[0].model.m[14] - 5) < 0.01f, "sem arma");
    });
    test("alavanca: parada na zona morta, depois cresce do zero; mouse e controle com ajustes separados", [] {
        float out[2];
        const float still[2] = {0.07f, 0.07f}, bit[2] = {0.12f, 0}, most[2] = {0.97f, 0}, half[2] = {0, 0.53f};
        shape_stick(still, 0.1f, 1, out);
        check(out[0] == 0 && out[1] == 0, "a folga do meio mexeu");
        shape_stick(bit, 0.1f, 1, out);
        check(out[0] > 0 && out[0] < 0.05f, "pulou ao sair da zona morta: " + num(out[0]));
        shape_stick(most, 0.1f, 2, out);
        check(out[0] == 1, "nao chega ao fim");
        shape_stick(half, 0.1f, 2, out);
        check(std::fabs(out[1] - 0.25f) < 0.01f, "curva: " + num(out[1]));
        Game j;
        j.scripts.run_text("ground {}\nbox { name = 'p', y = 1 }\ntunable { group = 'a', name = 'M', value = 2, min = 0, max = 5, text = 'x' }\n"
                           "camera { follow = 'p', aim_turn = 0.5 }\ncontrols { mouse = { turn = 'M' }, pad = { turn = 90, aim = 0.25 } }", "f.lua", j.world);
        Controls m, p;
        m.mouse_dx = 10, p.turn = 1;
        check(std::fabs(turned(m, j.world, 1, 0).right - 0.08f) < 1e-4f && std::fabs(turned(m, j.world, 1, 1).right - 0.04f) < 1e-4f, "mouse");
        check(std::fabs(turned(p, j.world, 1, 0).right - 1.5708f) < 1e-3f && std::fabs(turned(p, j.world, 1, 1).right - 0.3927f) < 1e-3f, "controle");
    });
    test("marca de bala: deitada na face, some com a peca; chao tambem; o clarao ilumina", [] {
        Game j;
        j.scripts.run_text("ground {}\nbox { name = 'wall', y = 1, size = 1, fixed = true }\n"
                           "behavior('g', function(me) game.mark(0, 1, 1, 0, 0, -1) game.mark(5, 0, 5, 0, -1, 0) game.mark(9, 9, 9, 1, 0, 0)\n"
                           "game.trace(0, 1, 3, 0, 1, 3, 0.05, 0.1, 1, 1, 1, nil, 6) end)\n"
                           "box { name = 'gun', x = 30, y = 1, behavior = 'g', fixed = true }", "f.lua", j.world);
        j.world.loading = false;
        step_once(j);
        check(j.world.marks.size() == 2, "parede e chao, nada no ar: " + num(double(j.world.marks.size())));
        check(j.world.marks[0].object == "wall" && j.world.marks[0].normal[2] > 0.99f && j.world.marks[1].normal[1] > 0.99f, "lado da face");
        check(build_lighting(j.world).point_count == 1, "luz do clarao");
        std::vector<DrawItem> s;
        add_marks(j.world, SceneMeshes{}, s);
        const size_t both = s.size();
        j.world.marks[0].archetype = "other", s.clear();
        add_marks(j.world, SceneMeshes{}, s);
        check(both == 16 && s.size() == 8, "peca trocada leva a marca: " + num(double(both)) + " " + num(double(s.size())));
    });
    test("marca do tiro levado aparece do lado de onde ele veio, conforme a camera", [] {
        World m;
        Scripts sc;
        m.loading = true;
        sc.run_text("character { name = 'p', position = {0, 5, 0} }", "level.lua", m);
        m.hurt = {"p", "hurt", "x", "z"};
        auto& v = m.state.objects[0].values;
        v["hurt"].number = 1, v["x"].number = 10, v["z"].number = 0;  // shot from +x
        auto mark = [&](float yaw) {  // the middle square of the arc, from the middle of the screen
            View view;
            view.yaw = yaw;
            Overlay o;
            add_hurt(m, 200, 100, view, o);
            check(o.rects.size() == 73, "retangulos: " + num(double(o.rects.size())));
            const auto& r = o.rects[o.rects.size() - 13];
            return std::pair{r.x + r.l / 2 - 100, r.y + r.a / 2 - 50};
        };
        check(mark(0).first > 15, "camera para -z: devia ser a direita");
        check(mark(3.14159f).first < -15, "camera para +z: devia ser a esquerda");
        check(mark(-1.5708f).second < -15, "camera para +x: devia ser em cima");
    });
    test("game.first acha pelo arquetipo; game.finish leva o resumo; gizmo sem chave aparece no centro dado", [] {
        World m;
        Scripts sc;
        m.loading = true;
        sc.run_text("behavior('p', function(self) local o = game.first('item') game.set(self, 'found', o and game.name(o) or '')"
                    " game.finish('won', 'time 0:01') end)", "behaviors.lua", m);
        sc.run_text("archetype { name = 'item', visual = 'x.glb' } character { name = 'p', position = {0, 5, 0}, behavior = 'p' }"
                    " character { name = 'c', position = {3, 5, 0}, archetype = 'item' }"
                    " gizmo { shape = 'circle', behavior = 'p', range = 'area', x = 'ax', z = 'az' }", "level.lua", m);
        m.loading = false;
        step(sc, m);
        check(m.state.objects[0].values["found"].str == "c", "achou '" + m.state.objects[0].values["found"].str + "'");
        check(m.state.finish == "won" && m.state.finish_detail == "time 0:01", "resumo: " + m.state.finish_detail);
        std::vector<VeilVertex> s;
        const float eye[3] = {0, 10, -10};
        add_gizmos(m, eye, s);
        check(s.empty(), "circulo sem tamanho");
        auto& v = m.state.objects[0].values;
        v["area"].number = 2, v["ax"].number = 50, v["az"].number = 0;
        add_gizmos(m, eye, s);
        bool inside = s.size() > 60 && s.size() % 3 == 0;
        for (const VeilVertex& p : s) inside = inside && std::hypot(p.pos[0] - 50, p.pos[2]) < 2.01f;
        check(inside, "circulo cheio fora do lugar (" + std::to_string(s.size()) + " cantos)");
        m.gizmos[0].shape = "ring", s.clear(), add_gizmos(m, eye, s);
        bool edge = !s.empty();
        for (const VeilVertex& p : s) edge = edge && std::hypot(p.pos[0] - 50, p.pos[2]) > 1.8f;
        check(edge, "ring: so a borda");
    });
    test("gizmo arc: o caminho de uma coisa jogada termina onde a conta diz", [] {
        World m;
        Scripts sc;
        m.loading = true;
        sc.run_text("behavior('p', function(self) end)", "behaviors.lua", m);
        sc.run_text("character { name = 'p', position = {0, 5, 0}, behavior = 'p' }"
                    " gizmo { shape = 'arc', behavior = 'p', range = 't', x = 'sx', y = 'sy', z = 'sz', speed = { 'vx', 'vy', 'vz' } }", "level.lua", m);
        m.loading = false;
        auto& v = m.state.objects[0].values;
        v["t"].number = 1, v["sx"].number = 0, v["sy"].number = 2, v["sz"].number = 0, v["vx"].number = 0, v["vy"].number = 4.905, v["vz"].number = 10;
        std::vector<VeilVertex> s;
        const float eye[3] = {0, 4, -6};
        add_gizmos(m, eye, s);
        double far = 0, high = 0;  // after 1 s: 10 m ahead, back at 2 m high; highest 1.23 m over the start
        for (const VeilVertex& p : s) far = std::max(far, double(p.pos[2])), high = std::max(high, double(p.pos[1]));
        check(std::fabs(far - 10.4) < 0.1 && std::fabs(high - 3.25) < 0.1, "longe " + std::to_string(far) + " alto " + std::to_string(high));
    });
}
