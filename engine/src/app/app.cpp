#include "app.h"
#include "scene.h"
#include "drawer.h"
#include "camera_rig.h"
#include "conversation.h"
#include "frame_meter.h"
#include "menu.h"
#include "audio.h"
#include "file_watcher.h"
#include "editor_panel.h"
#include "editor_ui.h"
#include <fstream>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>

namespace {

const std::string VERT_SPV = CLAI_SHADERS_BIN "/scene.vert.spv", FRAG_SPV = CLAI_SHADERS_BIN "/scene.frag.spv";

void prepare(Video& v) {
    v.load_shaders(VERT_SPV, FRAG_SPV);
    v.load_overlay(CLAI_SHADERS_BIN "/overlay.vert.spv", CLAI_SHADERS_BIN "/overlay.frag.spv", CLAI_FONT);
    v.load_skinned_shaders(CLAI_SHADERS_BIN "/skinned.vert.spv", CLAI_SHADERS_BIN "/skinned.frag.spv");
}

void notify(const std::string& text) { session_log(text); }

// --photo out.png [steps] [width] [height] [yaw]: yaw = where the camera stands around what it follows (radians).
int test_photo(const GameConfig& cfg, const std::string& out, long steps, int width, int height, float yaw) {
    Video v(Video::Mode::test);
    prepare(v);
    Drawer drawer(v, assets_folder(cfg.folder));
    drawer.wait_for_terrain = true;
    std::string error;
    auto j = new_match(cfg.folder, error);
    if (!j) throw std::runtime_error(error);
    for (long i = 0; i < steps; i++) {
        step_once(*j);
        if (i >= steps - 60) drawer.scene(v, j->world);  // the last second: animations get going
    }
    View view;
    view.yaw = yaw;
    CameraRig rig;  // a level with camera{}: the photo looks at what it follows
    if (!j->world.camera.follow.empty()) rig.update(view, j->world, Controls{}, 1.0f);
    if (!save_png(out, v.photo(width, height, view, drawer.scene(v, j->world), build_lighting(j->world),
                                  build_overlay(j->world, width, height), drawer.puppets.characters)))
        throw std::runtime_error("nao consegui gravar " + out);
    notify("foto salva: " + out + " (passo " + std::to_string(steps) + ")");
    return 0;
}

int window(const GameConfig& cfg, bool robot) {  // robot: the robot{} of the level plays
    session_log_open(cfg.folder + "/../ultima_sessao.txt");
    Video v(Video::Mode::window);
    prepare(v);
    Drawer drawer(v, assets_folder(cfg.folder));
    std::string error;
    auto j = new_match(cfg.folder, error);
    if (!j) throw std::runtime_error(error);
    j->world.state.robot.active = robot;
    Conversation conversation(cfg.port);
    Audio sound;
    if (std::string e = sound.open(); !e.empty()) notify("som desligado: " + e);
    sound.recipes(j->world.sound_recipes);
    v.open_window(1024, 640, cfg.title);
    notify("janela aberta (placa: " + v.gpu_name() + "). Jogador 1: WASD e Espaco. Jogador 2: controle "
           "(alavanca e A) ou setas e Enter. Q/E gira, roda aproxima, P/Esc/Start pausa, R recomeca, F12 foto.");
    const std::string photos_dir = cfg.folder + "/../screenshots";
    FileWatcher watcher;
    for (const char* a : {"/level.lua", "/behaviors.lua", "/tuning.lua", "/placed.lua"}) watcher.watch(cfg.folder + a);
    View view;
    bool walking[2] = {false, false};
    int photos = 0;
    using Clock = std::chrono::steady_clock;
    auto last = Clock::now(), last_watch = last;
    double accumulator = 0;

    Menus menus;
    Editor editor;
    std::string choice;  // ultima opcao do menu inicial (ex.: "jogadores 1"): recomecar volta com ela
    auto start = [&](bool with_menu) {
        if (with_menu || choice.empty()) menus.show_start(j->world.start_menu);
        else menus.close(), j->queue.push_back({0, 0, choice});
    };
    auto restart = [&](const char* reason, bool with_menu) {
        std::string e;
        auto fresh = new_match(cfg.folder, e);
        if (!fresh) return notify("erro na fase (mantida a anterior): " + e);
        j = std::move(fresh);
        editor.player_start(j->world);  // "Jogador aqui" in the editor: the test start
        j->world.state.robot.active = robot;
        drawer.reset(v, j->world);
        sound.recipes(j->world.sound_recipes);
        start(with_menu);
        notify(std::string(reason) + ": fase recomecada" + editor.player_where(j->world));
    };
    // Acao vinda do menu (teclas, controle ou conversa). Devolve false para fechar o jogo.
    auto act = [&](const std::string& a) {
        if (a == "quit") return false;
        if (a == "restart") restart("menu", false);
        if (a == "start_menu") restart("play de novo", true);
        if (a.rfind("play ", 0) == 0) choice = a.substr(5),  // "play <command>"
            j->queue.push_back({0, 0, choice});
        return true;
    };
    start(true);
    auto take_photo = [&](const std::string& name) {
        std::filesystem::create_directories(photos_dir);
        std::string path = photos_dir + "/" + name + ".png";
        std::vector<DrawItem> scene = drawer.scene(v, j->world);
        if (editor.on) editor.markers(j->world, drawer.meshes.cube, scene);
        save_png(path, v.photo(640, 400, view, scene, build_lighting(j->world),
                                    build_overlay(j->world, 640, 400), drawer.puppets.characters));
        return path;
    };

    // Editor (Tab): pauses the match, frees the camera, draws its panels over the game.
    std::unique_ptr<FrameLayer> panels;
    Thumbnails thumbs(cfg.folder);
    std::vector<std::string> panel_commands;
    editor.assets = assets_folder(cfg.folder), editor.folder = cfg.folder;
    editor.player_start(j->world);  // a "Jogador aqui" kept from an earlier opening
    editor.measure = [&](const std::string& archetype, float half[3]) {
        return ensure_archetype(j->world, archetype) && drawer.models.half_size(v, j->world, archetype, half);
    };
    auto edit = [&](const std::string& command) {
        char arch[200];
        bool made = false;
        if (std::sscanf(command.c_str(), "recollide %199s", arch) == 1) {  // panel: "Refazer colisao"
            const std::string note = drawer.models.refresh_collisions(j->world, {arch}, true, made);
            return made ? "colisao refeita: " + std::string(arch) : "colisao nao refeita " + note;
        }
        std::string note;
        if (std::sscanf(command.c_str(), "place %199s", arch) == 1)  // a kit piece: its collision first
            note = drawer.models.refresh_collisions(j->world, {arch}, false, made);
        EditResult r = editor.run(command, j->world);
        if (!note.empty()) r.message += " (" + note + ")";
        if (!r.ok) return r.message;
        std::ofstream(cfg.folder + "/placed.lua", std::ios::binary) << editor.edits.to_lua();
        editor.edits.save_terrain(cfg.folder), editor.edits.save_roads(cfg.folder);
        watcher.changed();  // written by us: not a reason to start again
        if (r.restart) restart(r.message.c_str(), false);
        return r.message;
    };

    auto toggle_editor = [&] {
        if (!cfg.editor) return std::string("erro: este jogo saiu sem o editor");
        editor.toggle(j->world);
        if (editor.on) {  // kit pieces whose collision is missing or stale (model or box rule changed)
            std::vector<std::string> pieces;
            for (const Placement& p : j->world.placed) pieces.push_back(p.archetype);
            bool made = false;
            if (const std::string notes = drawer.models.refresh_collisions(j->world, pieces, false, made); !notes.empty())
                notify(notes);
        }
        if (editor.on && !panels) panels = make_editor_layer(v, [&] { editor_ui(editor, j->world, thumbs, panel_commands); });
        v.set_layer(editor.on ? panels.get() : nullptr);
        return editor.on ? std::string("editor ligado (Tab desliga)") : "editor desligado" + editor.player_where(j->world);
    };

    CameraRig rig;
    Smoothing smooth;
    double last_scene_ms = 0;  // time to put the scene together (terrain uploads included), for the measurements
    FrameMeter meter;
    bool show_stats = false, captured = false;
    const auto began = Clock::now();
    for (;;) {
        Controls c = v.controls();
        if (c.close) return 0;
        auto now = Clock::now();
        double dt = std::chrono::duration<double>(now - last).count();
        last = now;
        if (!c.notice.empty()) std::printf("%s", c.notice.c_str()), std::fflush(stdout);
        if (c.stats) show_stats = !show_stats;
        if (c.edit_toggle && !menus.is_open()) notify(toggle_editor());
        int jl = 0, ja = 0;
        v.window_size(jl, ja);
        if (editor.on) {
            std::vector<std::string> todo = editor.input(j->world, view, c, float(dt), jl, ja);
            todo.insert(todo.end(), panel_commands.begin(), panel_commands.end());
            panel_commands.clear();
            for (const std::string& command : todo) notify("editor: " + edit(command));
            c = Controls{.close = c.close};  // the game sees nothing while editing
        }
        const bool following = !j->world.camera.follow.empty() && !editor.on;  // third person: the rig moves the view
        if (!following && !editor.on) {
            view.yaw += float(dt) * 1.5f * (float(c.turn_right) - float(c.turn_left) + c.turn);
            view.distance = std::fmax(3.0f, std::fmin(80.0f, view.distance * std::pow(0.9f, c.wheel)));
        }
        if (bool want = following && !menus.is_open(); want != captured) v.capture_mouse(captured = want);
        if (menus.is_open()) {
            if (!act(menus.handle(c))) return 0;
        } else if (c.toggle_pause) {
            menus.show_pause();
        } else if (c.restart) {
            restart("R", false);
        }
        if (c.photo) notify("foto salva: " + take_photo("foto_" + std::to_string(++photos)));

        std::string commands[2] = {player_command(c.player[0], view, walking[0]),
                                   player_command(c.player[1], view, walking[1])};
        accumulator = std::fmin(accumulator + dt, 0.25);  // nao tenta recuperar travadas longas
        const auto sim_began = Clock::now();
        while (accumulator >= STEP_SECONDS) {
            accumulator -= STEP_SECONDS;
            if (j->paused || menus.is_open() || editor.on) {
                smooth.before.clear();  // standing still: draw where things are
                continue;
            }
            smooth.remember(j->world);
            for (int k = 0; k < 2; k++) {
                if (commands[k].empty()) continue;
                j->queue.push_back({0, k + 1, commands[k]});
                if (c.player[k].jump || c.player[k].action) commands[k].clear();  // vale um passo so
            }
            try {
                step_once(*j);
            } catch (const std::exception& e) {
                j->paused = true;
                notify(std::string("erro no script, jogo pausado: ") + e.what());
            }
        }
        const double sim_ms = std::chrono::duration<double, std::milli>(Clock::now() - sim_began).count();
        smooth.alpha = accumulator / STEP_SECONDS;  // how far into the next step the clock is
        meter.frame(std::chrono::duration<double>(now - began).count(), dt * 1000, sim_ms, last_scene_ms);
        if (!j->world.state.finish.empty() && !menus.is_open()) menus.show_finish(j->world.state.finish);
        if (robot && j->world.state.robot.done) {  // --robot: the walk is over; summary for the owner, and close
            notify("robo terminou o roteiro: " + meter.summary());
            return 0;
        }
        for (const std::string& s : j->world.pending_sounds) sound.play(s);
        j->world.pending_sounds.clear();
        conversation.serve(0, [&](const std::string& line) {
            if (line.rfind("photo", 0) == 0) {
                std::string name = line.size() > 6 ? line.substr(6) : "conversation";  // "photo <name>"
                for (char ch : name)
                    if (!isalnum((unsigned char)ch) && ch != '_' && ch != '-')
                        return std::string("erro: nome so com letras, numeros, _ e -");
                return "foto salva: " + take_photo(name);
            }
            if (line == "screen") return menus.describe(j->world.strings);
            if (line == "edit focus") return editor.frame_selected = true, std::string("camera vai ao objeto escolhido (F)");
            if (line.rfind("edit look ", 0) == 0)  // edit look <graus>: tilts the editor's camera (90 = from above)
                return view.tilt = std::clamp(float(std::atof(line.c_str() + 10)) * 0.0174533f, -1.45f, 1.45f), std::string("camera inclinada");
            if (line == "edit on" || line == "edit off")  // the same as Tab
                return editor.on == (line == "edit on") ? std::string("ja estava assim") : toggle_editor();
            if (line.rfind("edit ", 0) == 0) return edit(line.substr(5));  // edit <command of the editor>
            if (line.rfind("menu ", 0) == 0) {  // menu <n>: escolhe a opcao n (comeca em 1)
                std::string a = menus.choose(size_t(std::atoi(line.c_str() + 5)));
                if (a.empty()) return std::string("erro: nao ha menu aberto ou opcao ") + line.substr(5);
                if (!act(a)) j->quit = true;
                return "escolhido: " + a + ". " + menus.describe(j->world.strings);
            }
            return respond(*j, line);
        });
        if (j->quit) return 0;
        if (now - last_watch > std::chrono::milliseconds(500)) {
            if (last_watch = now; !watcher.changed().empty()) restart("arquivo da fase mudou", false);
        }
        Overlay overlay = menus.is_open() ? menus.draw(j->world.strings, v.font(), jl, ja) : build_overlay(j->world, jl, ja);
        if (following) rig.update(view, j->world, c, float(dt), &smooth);
        drawer.terrain.around = editor.on, drawer.terrain.around_x = view.target[0], drawer.terrain.around_z = view.target[2];
        const auto scene_began = Clock::now();
        std::vector<DrawItem> scene = drawer.scene(v, j->world, &smooth);
        if (editor.on) editor.markers(j->world, drawer.meshes.cube, scene);
        last_scene_ms = std::chrono::duration<double, std::milli>(Clock::now() - scene_began).count();
        if (show_stats && !menus.is_open()) {
            Overlay m = meter.draw(v.font(), jl, ja, v.stats(), drawer.terrain.loaded());
            overlay.rects.insert(overlay.rects.end(), m.rects.begin(), m.rects.end());
            overlay.texts.insert(overlay.texts.end(), m.texts.begin(), m.texts.end());
        }
        if (editor.on) thumbs.work(v, drawer.models, j->world);  // pictures of the pieces, a few per frame
        v.frame(view, scene, build_lighting(j->world), overlay, drawer.puppets.characters);
        if (!drawer.models.notes.empty()) notify(drawer.models.notes), drawer.models.notes.clear();
        if (!drawer.puppets.notes.empty()) notify(drawer.puppets.notes), drawer.puppets.notes.clear();
    }
}

}  // namespace

int run(const GameConfig& cfg, int argc, char** argv) {
    try {
        std::string mode = argc > 1 ? argv[1] : "";
        if (mode == "--photo")
            return test_photo(cfg, argc > 2 ? argv[2] : "photo.png", argc > 3 ? std::stol(argv[3]) : 0,
                              argc > 4 ? std::stoi(argv[4]) : 320, argc > 5 ? std::stoi(argv[5]) : 200,
                              argc > 6 ? std::stof(argv[6]) : View{}.yaw);
        bool robot = false;
        for (int a = 1; a < argc; a++) robot = robot || std::string(argv[a]) == "--robot";
        return window(cfg, robot);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erro: %s\n", e.what());
        return 1;
    }
}
