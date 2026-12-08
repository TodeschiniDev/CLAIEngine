// Prototype 5 (open world). All the game logic is in game/*.lua; here we only say where it is.
// --robot: the robot{} of the level walks across the island by itself (to measure the frames).
#include "app.h"

int main(int argc, char** argv) {
    GameConfig cfg;
    cfg.folder = P5_GAME;
    cfg.title = "Mundo aberto (prototipo 5)";
    return run(cfg, argc, argv);
}
