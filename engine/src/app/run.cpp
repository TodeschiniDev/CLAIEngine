// How a game starts: reads the command line (app.h) and opens the window or takes the test photo.
#include "app.h"
#include "commands.h"
#include "video.h"
#include <cstdio>
#include <stdexcept>

int run(const GameConfig& cfg, int argc, char** argv) {
    bool own_port = false;
    GameConfig mine = cfg;
    for (int a = 1; a + 1 < argc; a++)  // --map NAME, anywhere: taken out of the line
        if (std::string(argv[a]) == "--map") {
            mine.map = argv[a + 1], argc -= 2;
            for (int b = a--; b < argc; b++) argv[b] = argv[b + 2];
        }
    try {
        std::string mode = argc > 1 ? argv[1] : "";
        if (mode == "--photo")
            return test_photo(mine, argc > 2 ? argv[2] : "photo.png", argc > 3 ? std::stol(argv[3]) : 0,
                              argc > 4 ? std::stoi(argv[4]) : 320, argc > 5 ? std::stoi(argv[5]) : 200,
                              argc > 6 ? std::stof(argv[6]) : View{}.yaw);
        bool robot = false;
        for (int a = 1; a < argc; a++)
            if (std::string(argv[a]) == "--robot") robot = true;
            else if (std::string(argv[a]) == "--port" && a + 1 < argc) mine.port = std::stoi(argv[++a]), own_port = true;
        return window(mine, robot, own_port);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erro: %s\n", e.what());
        if (own_port || (argc > 1 && std::string(argv[1]) == "--photo")) return 1;  // Claude's: nobody to press OK
        session_log(std::string("erro, jogo fechado: ") + e.what());
        error_box(cfg.title, std::string("O jogo não abriu ou precisou fechar:\n\n") + e.what());
        return 1;
    }
}
