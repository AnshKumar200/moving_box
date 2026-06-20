#include "Game.hpp"
#include <cstdint>
#include <cstring>
#include <raylib.h>
#include <string>

static constexpr int WINDOW_W = 800;
static constexpr int WINDOW_H = 600;

Game::Game(const std::string &host, uint16_t port, const std::string &name) : playerName_(name) {
    net_.onJoinAck = [this](uint8_t id) {
        myId_ = id;
        joined_ = true;
    };
    net_.onWorld = [this](const PktWorld &p) { onWorldSnapshot(p); };
    net_.onDisconnect = [this](uint8_t id) {
        if (id < MAX_PLAYERS)
            players_[id].active = false;
    };
    net_.connect(host, port, name);
}

Game::~Game() {
    if (IsWindowReady())
        CloseWindow();
}

void Game::run() {
    InitWindow(WINDOW_W, WINDOW_H, "SQUARES");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        net_.poll();
        processInput();

        if (joined_) {
            sendTimer_ += dt;
            if (sendTimer_ >= sendInterval_) {
                net_.sendInput(myId_, inputDx_, inputDy_);
                sendTimer_ = 0.0f;
            }
        }

        BeginDrawing();
        ClearBackground({15, 15, 20, 255});
        render();
        EndDrawing();
    }
}

void Game::processInput() {
    inputDx_ = 0, inputDy_ = 0;
    ;
    if (IsKeyDown(KEY_D))
        inputDx_ = 1;
    if (IsKeyDown(KEY_A))
        inputDx_ = -1;
    if (IsKeyDown(KEY_S))
        inputDy_ = 1;
    if (IsKeyDown(KEY_W))
        inputDy_ = -1;
}

void Game::render() {
    if (!joined_) {
        DrawText("Connecting to sever..", WINDOW_W / 2 - 120, WINDOW_H / 2, 20, GRAY);
        return;
    }
    for (const auto &p : players_) {
        if (p.active)
            drawPlayer(p, p.id == myId_);
    }
    drawHUD();
}

void Game::drawPlayer(const LocalPlayer &p, bool isLocal) {
    Color col = {p.r, p.g, p.b, 255};
    Color outline = isLocal ? WHITE : Color{(uint8_t)(p.r / 2), (uint8_t)(p.g / 2), (uint8_t)(p.b / 2), 255};

    DrawRectangle((int)p.x + 3, (int)p.y + 3, (int)PLAYER_SIZE, (int)PLAYER_SIZE, {0, 0, 0, 80});
    // Fill
    DrawRectangle((int)p.x, (int)p.y, (int)PLAYER_SIZE, (int)PLAYER_SIZE, col);
    DrawRectangleLines((int)p.x, (int)p.y, (int)PLAYER_SIZE, (int)PLAYER_SIZE, outline);
    if (isLocal)
        DrawRectangleLines((int)p.x - 1, (int)p.y - 1, (int)PLAYER_SIZE + 2, (int)PLAYER_SIZE + 2, outline);

    int nw = MeasureText(p.name, 12);
    int nx = (int)p.x + ((int)PLAYER_SIZE - nw) / 2;
    int ny = (int)p.y - 16;
    DrawText(p.name, nx + 1, ny + 1, 12, BLACK);
    DrawText(p.name, nx, ny, 12, isLocal ? WHITE : LIGHTGRAY);
    if (isLocal)
        DrawText("(you)", nx - 4, ny - 14, 10, {200, 200, 200, 180});
}

void Game::drawHUD() {
    int count = 0;
    for (const auto &p : players_)
        count += p.active ? 1 : 0;

    char buf[64];
    std::snprintf(buf, sizeof(buf), "Players online: %d", count);
    DrawText(buf, 10, 10, 16, LIGHTGRAY);
    std::snprintf(buf, sizeof(buf), "ID: %d  Name: %s", myId_, playerName_.c_str());
    DrawText(buf, 10, 30, 14, GRAY);
    DrawText("WASD / Arrow keys to move", 10, WINDOW_H - 24, 14, {80, 80, 80, 255});
}

void Game::onWorldSnapshot(const PktWorld &pkt) {
    for (auto &p : players_)
        p.active = false;
    for (uint8_t i = 0; i < pkt.playerCount && i < MAX_PLAYERS; ++i) {
        const auto &s = pkt.players[i];
        if (s.id >= MAX_PLAYERS)
            continue;
        auto &p = players_[s.id];
        p.active = true;
        p.id = s.id;
        p.x = s.x;
        p.y = s.y;
        p.r = s.r;
        p.g = s.g;
        p.b = s.b;
        std::strncpy(p.name, s.name, 15);
        p.name[15] = '\0';
    }
}
