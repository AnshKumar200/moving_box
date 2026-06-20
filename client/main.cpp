#include "Game.hpp"
#include <cstdint>
#include <cstdio>
#include <exception>
#include <string>

int main(int argc, char **argv) {
    if (argc < 4) {
        std::fprintf(stderr, "Usage: %s <host> <port> <name>\n", argv[0]);
        return 1;
    }
    std::string name = argv[3];
    if (name.size() > 15)
        name = name.substr(0, 15);

    try {
        Game game(argv[1], (uint16_t)std::atoi(argv[2]), name);
        game.run();
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[Client] Fatal: %s\n", e.what());
        return 1;
    }
}
