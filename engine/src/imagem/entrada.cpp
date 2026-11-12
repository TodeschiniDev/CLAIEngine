// Teclado, mouse e controle (parte do Video que le o jogador). So apresentacao: nao entra na simulacao.
#include "video.h"
#include <SDL3/SDL.h>
#include <string>

namespace {
SDL_Gamepad* controle = nullptr;  // o SDL fecha ao encerrar (SDL_Quit)
}

Controles Video::controles() {
    Controles c;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) c.fechar = true;
        if (e.type == SDL_EVENT_MOUSE_WHEEL) c.roda += e.wheel.y;
        if (e.type == SDL_EVENT_GAMEPAD_ADDED && !controle) {
            controle = SDL_OpenGamepad(e.gdevice.which);
            c.aviso += std::string("controle conectado: ") + (controle ? SDL_GetGamepadName(controle) : SDL_GetError()) + "\n";
        }
        // Aparelho que o SDL ve como joystick, mas nao sabe usar como controle (falta "mapeamento").
        if (e.type == SDL_EVENT_JOYSTICK_ADDED && !SDL_IsGamepad(e.jdevice.which)) {
            const char* nome = SDL_GetJoystickNameForID(e.jdevice.which);
            char guid[64];
            SDL_GUIDToString(SDL_GetJoystickGUIDForID(e.jdevice.which), guid, sizeof guid);
            c.aviso += std::string("aparelho sem mapeamento (nao funciona como controle): ") + (nome ? nome : "?") +
                       " [" + guid + "]\n";
        }
        if (e.type == SDL_EVENT_GAMEPAD_REMOVED && controle && SDL_GetGamepadID(controle) == e.gdevice.which) {
            SDL_CloseGamepad(controle), controle = nullptr;
            c.aviso += "controle desconectado\n";
        }
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) c.jogador[1].pular = true;
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_WEST) c.jogador[1].acao = true;
        if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat) continue;
        switch (e.key.key) {
            case SDLK_ESCAPE: c.fechar = true; break;
            case SDLK_SPACE: c.jogador[0].pular = true; break;
            case SDLK_RETURN: c.jogador[1].pular = true; break;
            case SDLK_F: c.jogador[0].acao = true; break;
            case SDLK_RSHIFT: c.jogador[1].acao = true; break;
            case SDLK_P: c.pausar = true; break;
            case SDLK_R: c.recomecar = true; break;
            case SDLK_F12: c.foto = true; break;
            default: break;
        }
    }
    const bool* t = SDL_GetKeyboardState(nullptr);
    ControleJogador& j1 = c.jogador[0];
    j1.frente = t[SDL_SCANCODE_W], j1.tras = t[SDL_SCANCODE_S], j1.esquerda = t[SDL_SCANCODE_A], j1.direita = t[SDL_SCANCODE_D];
    ControleJogador& j2 = c.jogador[1];
    c.controle_ligado = controle != nullptr;
    if (controle) {
        const Sint16 zona_morta = 11000;  // alavanca quase no centro conta como parada
        Sint16 x = SDL_GetGamepadAxis(controle, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(controle, SDL_GAMEPAD_AXIS_LEFTY);
        j2.esquerda = x < -zona_morta, j2.direita = x > zona_morta, j2.frente = y < -zona_morta, j2.tras = y > zona_morta;
        Sint16 rx = SDL_GetGamepadAxis(controle, SDL_GAMEPAD_AXIS_RIGHTX);  // camera
        if (rx > zona_morta || rx < -zona_morta) c.girar = float(rx) / 32767.0f;
    } else {
        j2.frente = t[SDL_SCANCODE_UP], j2.tras = t[SDL_SCANCODE_DOWN], j2.esquerda = t[SDL_SCANCODE_LEFT], j2.direita = t[SDL_SCANCODE_RIGHT];
    }
    c.girar_esq = t[SDL_SCANCODE_Q], c.girar_dir = t[SDL_SCANCODE_E];
    return c;
}
