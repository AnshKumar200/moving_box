#include "Server.hpp"
#include <cstdio>
#include <exception>

int main() {
    try {
        Server server(SERVER_PORT);
        server.run();
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[Server] Fatal: %s\n", e.what());
        return 1;
    }
}
