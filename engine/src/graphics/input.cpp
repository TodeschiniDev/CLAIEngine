// Teclado, mouse e controle (parte do Video que le o jogador). So apresentacao: nao entra na simulacao.
#include "video.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <string>

namespace {
SDL_Gamepad* gamepad = nullptr;  // o SDL fecha ao encerrar (SDL_Quit)
int menu_stick = 0;            // -1 cima, 0 meio, 1 baixo (para andar no menu uma vez por empurrao)
}

Controls Video::controls() {
    Controls c;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) c.close = true;
        if (e.type == SDL_EVENT_MOUSE_WHEEL) c.wheel += e.wheel.y;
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
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_WEST) c.player[1].action = true;
        if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat) continue;
        switch (e.key.key) {
            case SDLK_ESCAPE: c.toggle_pause = true; break;
            case SDLK_SPACE: c.player[0].jump = c.confirm = true; break;
            case SDLK_RETURN: c.player[1].jump = c.confirm = true; break;
            case SDLK_UP: case SDLK_W: c.menu_up = true; break;
            case SDLK_DOWN: case SDLK_S: c.menu_down = true; break;
            case SDLK_F: c.player[0].action = true; break;
            case SDLK_RSHIFT: c.player[1].action = true; break;
            case SDLK_P: c.toggle_pause = true; break;
            case SDLK_R: c.restart = true; break;
            case SDLK_F12: c.photo = true; break;
            case SDLK_F3: c.stats = true; break;
            default: break;
        }
    }
    const bool* t = SDL_GetKeyboardState(nullptr);
    PlayerInput& j1 = c.player[0];
    j1.forward = t[SDL_SCANCODE_W], j1.backward = t[SDL_SCANCODE_S], j1.left = t[SDL_SCANCODE_A], j1.right = t[SDL_SCANCODE_D];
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
        const Sint16 ry = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY);  // look up / down
        if (ry > deadzone || ry < -deadzone) c.look = float(ry) / 32767.0f;
    } else {
        j2.forward = t[SDL_SCANCODE_UP], j2.backward = t[SDL_SCANCODE_DOWN], j2.left = t[SDL_SCANCODE_LEFT], j2.right = t[SDL_SCANCODE_RIGHT];
    }
    c.turn_left = t[SDL_SCANCODE_Q], c.turn_right = t[SDL_SCANCODE_E];
    return c;
}
