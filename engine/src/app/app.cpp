#include "app.h"
#include "scene.h"
#include "drawer.h"
#include "eyes.h"
#include "rewind.h"
#include "conversation.h"
#include "frame_meter.h"
#include "menu.h"
#include "audio.h"
#include "file_watcher.h"
#include "editor_panel.h"
#include "editor_ui.h"
#include "editor_ui_words.h"
#include "ghost.h"
#include "creation.h"
#include "recorded_test.h"
#include "invasion_play.h"
#include <fstream>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>

static void notify(const std::string& text) { if (!text.empty()) session_log(text); }

int window(const GameConfig& cfg, bool robot, bool own_port) {  // robot: the robot{} of the level plays
    session_log_open(cfg.folder + (own_port ? "/../ultimo_teste.txt" : "/../ultima_sessao.txt"));  // a test keeps the owner's
    Video v(Video::Mode::window);
    load_engine_shaders(v);
    Drawer drawer(v, assets_folder(cfg.folder));
    std::string error;
    std::string map = cfg.map;  // the editor opens others ("Abrir mapa")
    auto j = new_match(cfg.folder, error, map);
    if (!j) throw std::runtime_error(error);
    j->world.state.robot.active = robot;
    Conversation conversation(cfg.port, own_port);  // --port (a test of Claude's): an error when it is taken
    if (!conversation.problem.empty()) notify("conversa desligada: " + conversation.problem);
    Audio sound;  // a test of Claude's (--port) is silent: the owner may be playing or listening to something else
    if (own_port) notify("teste do Claude: sem som, sem teclado, mouse e controle");
    else if (std::string e = sound.open(); !e.empty()) notify("som desligado: " + e);
    if (std::string e = sound.recipes(j->world.sound_recipes, assets_folder(cfg.folder)); !e.empty()) notify(e);
    v.open_window(1024, 640, cfg.title, own_port);
    notify("janela aberta (placa: " + v.gpu_name() + "). Jogador 1: WASD e Espaco. Jogador 2: controle "
           "(alavanca e A) ou setas e Enter. Mouse gira, roda aproxima, P/Esc/Start pausa, R recomeca, F12 foto.");
    const std::string photos_dir = cfg.folder + "/../screenshots";
    std::string here = j->world.map_folder;  // what the editor writes goes to the map's folder
    FileWatcher watcher;
    auto watch_files = [&] {  // the game's files and the open map's: changed by someone else, the match starts again
        watcher = FileWatcher{};
        for (const char* a : {"/level.lua", "/behaviors.lua", "/tuning.lua"}) watcher.watch(cfg.folder + a);
        for (const std::string& a : {std::string("/placed.lua"), std::string("/base.base"), std::string("/bases/atual.txt"), "/bases/" + j->world.base.name + ".base"}) watcher.watch(here + a);
        for (const auto& [name, text] : j->world.used) watcher.watch(used_file(j->world, name));
    };
    watch_files();
    View view;
    bool walking[2] = {false, false};  // each player, walking (not running)
    PlayerKeys keys;
    int photos = 0;  // F12 photos taken
    using Clock = std::chrono::steady_clock;
    auto last = Clock::now(), last_watch = last;
    double accumulator = 0;

    Menus menus;
    Editor editor;
    InvasionPlay invasion;  // the base being invaded (no editor then)
    std::string choice;  // last start menu choice (e.g. "players 1"): restarting reuses it
    auto start = [&](bool with_menu) {
        if (with_menu || choice.empty()) menus.show_start(j->world.start_menu);
        else menus.close(), j->queue.push_back({0, 0, choice});
    };
    auto restart = [&](const char* reason, bool with_menu) {
        std::string e;
        auto fresh = new_match(cfg.folder, e, invasion.map_or(map), invasion.base_or());
        if (!fresh) return notify("erro na fase (mantida a anterior): " + e);
        j = std::move(fresh);
        if (invasion.begin(*j); !invasion.on()) editor.player_start(j->world);  // the starting place chosen in the editor
        j->world.state.robot.active = robot;
        drawer.reset(v, j->world);
        sound.recipes(j->world.sound_recipes, assets_folder(cfg.folder));
        start(with_menu);
        notify(std::string(reason) + ": fase recomecada" + editor.player_where(j->world));
    };
    start(true);
    auto take_photo = [&](const std::string& name) {
        std::filesystem::create_directories(photos_dir);
        std::string path = photos_dir + "/" + name + ".png";
        std::vector<DrawItem> scene = drawer.scene(v, j->world);
        if (editor.on) editor.markers(j->world, drawer.meshes.cube, scene), add_ghost(editor, v, drawer.models, j->world, drawer.meshes, scene);
        save_png(path, v.photo(640, 400, view, scene, build_lighting(j->world, view.target),
                                    build_overlay(j->world, 640, 400, &view), drawer.puppets.characters));
        return path;
    };

    // Editor (Tab): pauses the match, frees the camera, draws its panels over the game.
    std::unique_ptr<FrameLayer> panels;
    Thumbnails thumbs(cfg.folder);
    std::vector<std::string> panel_commands;
    editor.assets = assets_folder(cfg.folder), editor.folder = here, editor.notebook.open(cfg.folder + "/planning"), editor.notebook.clipboard = copied_image, words::open(cfg.folder + "/planning/texts.txt");
    editor.player_start(j->world);  // kept from an earlier opening
    connect_models(editor, v, drawer.models, [&]() -> World& { return j->world; });
    editor.drawn = [&](const std::string& who, float at[3]) { return drawer.puppets.joint_at(who, "Hips", at); };
    Rewind history;  // the editor's time bar: the last seconds played (rewind.h)
    Watch watch;  // "Ver o lance"
    auto open_map = [&](const std::string& name) {  // the editor's "Abrir mapa": that map; what the editor writes goes there now
        const std::string was = std::exchange(map, name), folder_was = std::exchange(editor.folder, map_folder(cfg.folder, name));
        restart(("abrir o mapa " + name).c_str(), false);
        if (j->map != name) return map = was, editor.folder = folder_was, "erro: o mapa '" + name + "' nao abriu (ultima_sessao.txt)";
        here = editor.folder, watch_files(), editor.reload(j->world);
        return "mapa aberto: " + name + (j->world.base.on ? ", base " + j->world.base.name : "");
    };
    auto edit = [&](const std::string& command) {
        char arch[200];  // an archetype or a switch named by the command
        bool made = false;
        if (invasion.on()) return std::string("erro: na invasao o editor fica desligado");
        if (std::sscanf(command.c_str(), "recollide %199s", arch) == 1) {  // panel: "Refazer colisao"
            const std::string note = drawer.models.refresh_collisions(j->world, {arch}, true, made);
            return made ? "colisao refeita: " + std::string(arch) : "colisao nao refeita " + note;
        }
        if (std::sscanf(command.c_str(), "switch %199s", arch) == 1) return toggle_switch(*j, arch);  // panel: Testes
        if (command.rfind("map_open ", 0) == 0) return open_map(command.substr(9));
        if (command.rfind("follow ", 0) == 0) restart("seguir uma gravacao", false);  // a recorded match played again, to watch
        if (std::string said = record_test_command(*j, command, cfg.folder, editor.player_moved ? editor.player_at.data() : nullptr); !said.empty())
            return watcher.changed(), said;  // "Gravar teste", "follow": recorded_test.h
        if (std::string said = time_command(history, watch, *j, command); !said.empty()) return said;  // time bar
        std::string note;
        if (std::sscanf(command.c_str(), "place %199s", arch) == 1)  // a kit piece: its collision first
            note = drawer.models.refresh_collisions(j->world, {arch}, false, made);
        EditResult r = editor.run(command, j->world);
        if (!note.empty()) r.message += " (" + note + ")";
        if (!r.ok) return r.message;
        if (command.rfind("tune", 0) == 0 && history.back) watch.redo = true;
        std::ofstream(here + "/placed.lua", std::ios::binary) << editor.edits.to_lua();
        editor.edits.save_terrain(here), editor.edits.save_roads(here), editor.edits.save_patrols(here), editor.edits.save_base(here);
        if (editor.tuning_changed) std::ofstream(cfg.folder + "/tuning.lua", std::ios::binary) << tuning_file(j->world), editor.tuning_changed = false;
        watcher.changed();  // written by us: not a reason to start again
        if (r.restart) restart(r.message.c_str(), false);
        return r.message;
    };

    auto toggle_editor = [&] {
        if (!cfg.editor || (invasion.on() && !editor.on)) return std::string(cfg.editor ? "erro: na invasao o editor fica desligado" : "erro: este jogo saiu sem o editor");
        editor.toggle(j->world);
        if (editor.on) {  // kit pieces whose collision is missing or stale (model or box rule changed)
            std::vector<std::string> pieces;
            for (const Placement& p : j->world.placed) pieces.push_back(p.archetype);
            bool made = false;
            if (const std::string notes = drawer.models.refresh_collisions(j->world, pieces, false, made); !notes.empty())
                notify(notes);
        }
        if (!editor.on) leave(history, *j), watch.on = false;  // playing on from the frame shown
        if (editor.on && !panels) panels = make_editor_layer(v, [&] { editor_ui(editor, j->world, thumbs, panel_commands); });
        v.set_layer(editor.on ? panels.get() : nullptr);
        return editor.on ? std::string("editor ligado (Tab desliga)") : "editor desligado" + editor.player_where(j->world);
    };

    // Action from the menu (keys, pad or conversation). Returns false to close the game.
    auto act = [&](const std::string& a) {
        if (a == "quit") return false;
        if (bool again = false; invasion.act(a, menus, cfg.folder, again)) {
            if (again && editor.on) toggle_editor();
            if (again) restart(invasion.on() ? "invasao" : "fim da invasao", false);
            return true;
        }
        if (a == "restart") restart("menu", false);
        if (a == "start_menu") restart("play de novo", true);
        if (a.rfind("play ", 0) == 0) choice = a.substr(5),  // "play <command>"
            j->queue.push_back({0, 0, choice});
        return true;
    };
    CameraRig rig;
    std::optional<Look> look;  // Claude's held camera (look.h), over the rig until "look off"
    Smoothing smooth;
    double last_scene_ms = 0;  // time to put the scene together (terrain uploads included), for the measurements
    FrameMeter meter;
    bool show_stats = false, captured = false;
    const auto began = Clock::now();
    for (;;) {
        Controls c = v.controls();
        if (own_port) c = Controls{.close = c.close};  // Claude's test: the owner's keys, mouse and pad stay his
        read_sticks(c, j->world);
        if (c.close) return 0;
        auto now = Clock::now();
        double dt = std::chrono::duration<double>(now - last).count();
        last = now;
        if (!c.notice.empty()) std::printf("%s", c.notice.c_str()), std::fflush(stdout);
        strip_creation(c, cfg.editor);  // the shipped game: no making-the-game keys
        if (c.stats) show_stats = !show_stats;
        if (c.edit_toggle && !menus.is_open()) notify(toggle_editor());
        int jl = 0, ja = 0;
        if (v.window_size(jl, ja); editor.on) {
            std::vector<std::string> todo = editor.input(j->world, view, c, float(dt), jl, ja);
            todo.insert(todo.end(), panel_commands.begin(), panel_commands.end());
            panel_commands.clear();
            for (const std::string& command : todo) notify("editor: " + (command == "play" ? toggle_editor() : edit(command)));
            watch_frame(history, watch, *j, dt);
            c = Controls{.close = c.close};  // the game sees nothing while editing
        }
        const bool following = !j->world.camera.follow.empty() && !editor.on;  // third person: the rig moves the view
        if (!following && !editor.on) {
            view.yaw += float(dt) * 1.5f * (float(c.turn_right) - float(c.turn_left) + c.turn);
            view.distance = std::fmax(3.0f, std::fmin(80.0f, view.distance * std::pow(0.9f, c.wheel)));
        }
        if (bool want = following && !menus.is_open() && !own_port; want != captured) v.capture_mouse(captured = want);
        if (menus.is_open()) {
            if (!act(menus.handle(c))) return 0;
        } else if (c.toggle_pause) {
            menus.show_pause(invasion.on());
        } else if ((c.restart && !j->world.aim_controls) || c.restart_dev) {
            restart(c.restart_dev ? "F9" : "R", false);
        }
        if (c.photo) notify("foto salva: " + take_photo("foto_" + std::to_string(++photos)));
        for (const TestSwitch& s : j->world.test_switches)  // F5..F8: the game's test switches
            if (c.test_key && !invasion.on() && s.key == "F" + std::to_string(c.test_key)) notify(toggle_switch(*j, s.name));
        const std::array<std::string, 2> aims = keys.gather(c, j->world.aim_controls);
        std::string commands[2];
        for (int k = 0; k < 2; k++) commands[k] = keys.due(k, player_command(c.player[k], view, walking[k], j->world.key_walk));
        accumulator = std::fmin(accumulator + dt, 0.25);  // don't try to catch up long stalls
        const auto sim_began = Clock::now();
        while (accumulator >= STEP_SECONDS) {
            accumulator -= STEP_SECONDS;
            keys.stepped();
            if (j->paused || menus.is_open() || editor.on) {
                smooth.before.clear();  // standing still: draw where things are
                continue;
            }
            smooth.remember(j->world);
            for (int k = 0; k < 2; k++) {
                if (!aims[k].empty()) j->queue.push_back({0, k + 1, aims[k]});
                if (commands[k].empty()) continue;
                j->queue.push_back({0, k + 1, commands[k]}), keys.taken(k);
                if (c.player[k].pressed()) commands[k].clear();  // a press counts for one step only
            }
            try {
                step_once(*j);
                if (cfg.editor) remember(history, *j);  // only the editor goes back in time
            } catch (const std::exception& e) {
                j->paused = true;
                notify(std::string("erro no script, jogo pausado: ") + e.what());
            }
        }
        const double sim_ms = std::chrono::duration<double, std::milli>(Clock::now() - sim_began).count();
        smooth.alpha = accumulator / STEP_SECONDS;  // how far into the next step the clock is
        meter.frame(std::chrono::duration<double>(now - began).count(), dt * 1000, sim_ms, last_scene_ms);
        if (!j->world.state.finish.empty() && !menus.is_open())  // the end; an invasion keeps its recording
            menus.show_finish(j->world.state.finish, j->world.state.finish_detail, invasion.on()), notify(invasion.keep(*j, cfg.folder));
        if (robot && j->world.state.robot.done) {  // --robot: the walk is over; summary for the owner, and close
            notify("robo terminou o roteiro: " + meter.summary());
            return 0;
        }
        float ear[3];  // the camera hears
        view.eye(ear), play_sounds(sound, j->world, ear, view.yaw, editor.on);
        if (cfg.editor) j->stepped = [&](const Game& g) { remember(history, g); };
        conversation.serve(0, [&](const std::string& line) {
            if (line.rfind("photo", 0) == 0)  // "photo <name>"
                return photo_name(line).empty() ? std::string("erro: nome so com letras, numeros, _ e -") : "foto salva: " + take_photo(photo_name(line));
            if (line == "screen") return menus.describe(j->world.strings);
            if (std::string said = eyes_answer(line, {*j, view, rig, drawer, keys, look}, jl, ja); !said.empty()) return said;
            if (std::string said = photo_command(*j, drawer, v, line, photos_dir); !said.empty()) return said;  // frames, plan, room
            if (line == "meter") return meter_answer(meter, v, drawer, j->world, view.target);  // what F3 shows
            if (line == "edit focus") return editor.frame_selected = true, std::string("camera vai ao objeto escolhido (F)");
            if (std::string said = view_command(line, view, j->world); !said.empty()) return said;  // edit look, edit go
            if (line == "edit paste") return "imagem: " + editor.notebook.paste_image();  // keeps the copied picture, as Ctrl+V in the notes
            if (line == "edit on" || line == "edit off")  // the same as Tab
                return editor.on == (line == "edit on") ? std::string("ja estava assim") : toggle_editor();
            if (line.rfind("edit ", 0) == 0) return edit(line.substr(5));  // edit <command of the editor>
            if (line.rfind("menu ", 0) == 0)
                return menus.conversation(line, invasion.on(), j->world.strings, [&](const std::string& a) { j->quit = !act(a) || j->quit; });
            return respond(*j, line);
        });
        if (j->quit) return 0;
        if (now - last_watch > std::chrono::milliseconds(500)) {
            if (last_watch = now; !watcher.changed().empty()) restart("arquivo da fase mudou", false);
        }
        Overlay overlay = menus.is_open() ? menus.draw(j->world.strings, v.font(), jl, ja) : editor.on ? Overlay{} : build_overlay(j->world, jl, ja, &view);
        editor.time = {history.first(), history.last(), j->world.state.step, history.back, watch.on, watch.slow};
        drawer.cut.clear();
        if (following) {
            float hips[3];
            const bool drawn = drawer.puppets.joint_at(j->world.camera.follow, "Hips", hips);
            rig.update(view, j->world, c, float(dt), &smooth, drawn ? hips : nullptr);
            drawer.cut = rig.through();
        }
        if (!look) keys.seen = view;  // the player keeps aiming through its own camera
        if (look && !aim(*look, j->world, view)) look.reset();
        if (look || !following) view.solid = 1;
        drawer.ghost = view.solid < 1 ? j->world.camera.follow : "";
        drawer.terrain.around = editor.on, drawer.terrain.contours = editor.on && editor.contours, drawer.terrain.around_x = view.target[0], drawer.terrain.around_z = view.target[2];
        const auto scene_began = Clock::now();
        std::vector<DrawItem> scene = drawer.scene(v, j->world, &smooth);
        if (editor.on) editor.markers(j->world, drawer.meshes.cube, scene), add_ghost(editor, v, drawer.models, j->world, drawer.meshes, scene);
        last_scene_ms = std::chrono::duration<double, std::milli>(Clock::now() - scene_began).count();
        if (show_stats && !menus.is_open()) overlay.add(meter.draw(v.font(), jl, ja, v.stats(), drawer.terrain.loaded(), &c));
        if (editor.on) thumbs.work(v, drawer.models, j->world);  // pictures of the pieces, a few per frame
        v.frame(view, scene, build_lighting(j->world, view.target), overlay, drawer.puppets.characters);
        for (std::string* n : {&drawer.models.notes, &drawer.puppets.notes})
            if (!n->empty()) notify(*n), n->clear();
    }
}
