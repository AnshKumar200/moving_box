#pragma once
#include "../common/protocol.hpp"
#include "Client.hpp"
#include <array>
#include <cstdint>
#include <string>

struct LocalPlayer {
    bool active = false;
    uint8_t id = 0;
    float x = 0, y = 0;
    uint8_t r = 255, g = 255, b = 255;
    char name[16] = {};
};

class Game {
  public:
    Game(const std::string &host, uint16_t port, const std::string &name);
    ~Game();

    void run();

  private:
    void processInput();
    void render();
    void drawPlayer(const LocalPlayer &p, bool isLocal);
    void drawHUD();
    void onWorldSnapshot(const PktWorld &pkt);

    Client net_;
    uint8_t myId_ = 255;
    bool joined_ = false;

    std::array<LocalPlayer, MAX_PLAYERS> players_{};
    int8_t inputDx_ = 0, inputDy_ = 0;

    std::string playerName_;

    float sendTimer_ = 0.0f;
    float sendInterval_ = 1.0f / 60.0f;
};
