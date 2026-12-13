// Teclado, mouse e controle (parte do Video que le o jogador). So apresentacao: nao entra na simulacao.
#include "video.h"
#include "video_internal.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <string>

namespace {
SDL_Gamepad* gamepad = nullptr;  // o SDL fecha ao encerrar (SDL_Quit)
int menu_stick = 0;            // -1 cima, 0 meio, 1 baixo (para andar no menu uma vez por empurrao)
bool flying = false;           // right button held on the world: WASD fly the camera, never type into a field
}

Controls Video::controls() {
    Controls c;
    SDL_Event e;
    const bool ui_mouse = d->layer && d->layer->wants_mouse(), ui_keys = d->layer && d->layer->wants_keyboard();
    bool drop = false;
    while (SDL_PollEvent(&e)) {
        const bool press = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN, right = e.button.button == SDL_BUTTON_RIGHT;
        if (press && !ui_mouse) drop = true, flying = flying || right;
        if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && right) flying = false;
        const bool typing = e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_TEXT_INPUT;
        // Tab is always the editor's on/off, never the panels' (they would jump from field to field with it).
        const bool tab = (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP) && e.key.key == SDLK_TAB;
        if (d->layer && !(flying && typing) && !tab) d->layer->event(&e);
        if (e.type == SDL_EVENT_QUIT) c.close = true;
        if (e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && e.window.windowID == SDL_GetWindowID(d->window)) c.close = true;
        if (!ui_mouse) {
            if (e.type == SDL_EVENT_MOUSE_WHEEL) c.wheel += e.wheel.y;
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) c.mouse_left_down = true;
        }
        if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT) c.mouse_left_up = true;
        if (e.type == SDL_EVENT_MOUSE_MOTION) c.mouse_dx += e.motion.xrel, c.mouse_dy += e.motion.yrel;
        if (e.type == SDL_EVENT_GAMEPAD_ADDED && !gamepad) {
            gamepad = SDL_OpenGamepad(e.gdevice.which);
            c.notice += std::string("controle conectado: ") + (gamepad ? SDL_GetGamepadName(gamepad) : SDL_GetError()) + "\n";
        }
        // Aparelho que o SDL ve como joystick, mas nao sabe usar como controle (falta "mapeamento").
        if (e.type == SDL_EVENT_JOYSTICK_ADDED && !SDL_IsGamepad(e.jdevice.which)) {
            const char* name = SDL_GetJoystickNameForID(e.jdevice.which);
            char guid[64];
            SDL_GUIDToString(SDL_GetJoystickGUIDForID(e.jdevice.which), guid, sizeof guid);
            c.notice += std::string("aparelho sem mapeamento (nao funciona como controle): ") + (name ? name : "?") +
                       " [" + guid + "]\n";
        }
        if (e.type == SDL_EVENT_GAMEPAD_REMOVED && gamepad && SDL_GetGamepadID(gamepad) == e.gdevice.which) {
            SDL_CloseGamepad(gamepad), gamepad = nullptr;
            c.notice += "controle desconectado\n";
        }
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            switch (e.gbutton.button) {
                case SDL_GAMEPAD_BUTTON_SOUTH: c.player[1].jump = c.confirm = true; break;
                case SDL_GAMEPAD_BUTTON_START: c.toggle_pause = true; break;
                case SDL_GAMEPAD_BUTTON_DPAD_UP: c.menu_up = true; break;
                case SDL_GAMEPAD_BUTTON_DPAD_DOWN: c.menu_down = true; break;
                default: break;
            }
        }
        // Alavanca esquerda tambem anda no menu: conta quando passa do meio para cima ou para baixo.
        if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
            int now = e.gaxis.value < -20000 ? -1 : (e.gaxis.value > 20000 ? 1 : 0);
            if (now != menu_stick) c.menu_up = c.menu_up || now < 0, c.menu_down = c.menu_down || now > 0;
            menu_stick = now;
        }
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_WEST) c.player[1].reload = true;
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) c.player[1].action = true;
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST) c.player[1].crouch = true;
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) c.player[1].attack = true;
        if (tab && e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) c.edit_toggle = drop = true;  // even while typing
        if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat || (ui_keys && !flying)) continue;
        const bool ctrl = (e.key.mod & SDL_KMOD_CTRL) != 0;
        if (e.key.key == SDLK_DELETE) c.erase = true;
        if (e.key.key == SDLK_Q) c.rotate_left = true;
        if (e.key.key == SDLK_E) c.rotate_right = true;
        if (e.key.key == SDLK_G) c.grid_toggle = true;
        if (e.key.key == SDLK_PAGEUP) c.raise = true;
        if (e.key.key == SDLK_PAGEDOWN) c.lower = true;
        if (ctrl && e.key.key == SDLK_Z) c.undo = true;
        if (ctrl && e.key.key == SDLK_Y) c.redo = true;
        if (ctrl && e.key.key == SDLK_D) c.duplicate = true;
        if (ctrl) continue;  // Ctrl+key is the editor's, not the game's
        switch (e.key.key) {
            case SDLK_ESCAPE: c.toggle_pause = true; break;
            case SDLK_SPACE: c.player[0].jump = c.confirm = true; break;
            case SDLK_RETURN: c.player[1].jump = c.confirm = true; break;
            case SDLK_UP: case SDLK_W: c.menu_up = true; break;
            case SDLK_DOWN: case SDLK_S: c.menu_down = true; break;
            case SDLK_F: c.player[0].action = true; break;
            case SDLK_C: c.player[0].crouch = true; break;
            case SDLK_RSHIFT: c.player[1].action = true; break;
            case SDLK_P: c.toggle_pause = true; break;
            case SDLK_R: c.restart = c.player[0].reload = true; break;
            case SDLK_F12: c.photo = true; break;
            case SDLK_F3: c.stats = true; break;
            case SDLK_F5: case SDLK_F6: case SDLK_F7: case SDLK_F8: c.test_key = 5 + int(e.key.key - SDLK_F5); break;
            default: break;
        }
    }
    if (drop && d->layer) d->layer->drop_keyboard();
    if (d->window) {  // mouse in window pixels (the same as window_size)
        float mx = 0, my = 0;
        const SDL_MouseButtonFlags buttons = SDL_GetMouseState(&mx, &my);
        const float density = SDL_GetWindowPixelDensity(d->window);
        c.mouse_x = mx * density, c.mouse_y = my * density;
        c.mouse_left = !ui_mouse && (buttons & SDL_BUTTON_LMASK);
        c.mouse_right = !ui_mouse && (buttons & SDL_BUTTON_RMASK);
        c.mouse_away = ui_mouse || SDL_GetMouseFocus() != d->window;
        c.free = (SDL_GetModState() & SDL_KMOD_ALT) != 0;
        c.ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
    }
    const bool* t = SDL_GetKeyboardState(nullptr);
    PlayerInput& j1 = c.player[0];
    j1.forward = t[SDL_SCANCODE_W], j1.backward = t[SDL_SCANCODE_S], j1.left = t[SDL_SCANCODE_A], j1.right = t[SDL_SCANCODE_D];
    j1.run = t[SDL_SCANCODE_LSHIFT], j1.attack = c.mouse_left_down;
    j1.aim = c.mouse_right, j1.fire = c.mouse_left || c.mouse_left_down;
    PlayerInput& j2 = c.player[1];
    c.gamepad_connected = gamepad != nullptr;
    if (gamepad) {
        const Sint16 deadzone = 11000;  // alavanca quase no centro conta como parada
        Sint16 x = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
        j2.left = x < -deadzone, j2.right = x > deadzone, j2.forward = y < -deadzone, j2.backward = y > deadzone;
        // Analog: how far the stick goes sets the speed (a little = walk). Round dead zone around the center.
        const float sx = float(x) / 32767.0f, sy = float(y) / 32767.0f, len = std::sqrt(sx * sx + sy * sy);
        const float dz = float(deadzone) / 32767.0f, amount = std::clamp((len - dz) / (1 - dz), 0.0f, 1.0f);
        j2.stick[0] = len > dz ? sx / len * amount : 0, j2.stick[1] = len > dz ? -sy / len * amount : 0;
        Sint16 rx = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX);  // camera
        if (rx > deadzone || rx < -deadzone) c.turn = float(rx) / 32767.0f;
        j2.aim = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 8000;
        j2.fire = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 8000;
        const Sint16 ry = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY);  // look up / down
        if (ry > deadzone || ry < -deadzone) c.look = float(ry) / 32767.0f;
    } else {
        j2.forward = t[SDL_SCANCODE_UP], j2.backward = t[SDL_SCANCODE_DOWN], j2.left = t[SDL_SCANCODE_LEFT], j2.right = t[SDL_SCANCODE_RIGHT];
    }
    c.turn_left = t[SDL_SCANCODE_Q], c.turn_right = t[SDL_SCANCODE_E];
    c.fast = t[SDL_SCANCODE_LSHIFT] || t[SDL_SCANCODE_RSHIFT];
    if (ui_keys && !flying)  // typing in a field: the letters are the field's, the camera stays put
        j1 = PlayerInput{}, c.turn_left = c.turn_right = false, j2.forward = j2.backward = j2.left = j2.right = false;
    return c;
}
