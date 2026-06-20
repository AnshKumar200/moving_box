#pragma once
#include "../common/protocol.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

static constexpr uint8_t PLAYER_COLORS[][3] = {
    {220, 80, 80},  {80, 180, 220}, {80, 220, 120}, {220, 200, 80},
    {180, 80, 220}, {220, 140, 80}, {80, 220, 210}, {220, 80, 160},
};

static constexpr uint8_t NUM_COLORS = sizeof(PLAYER_COLORS) / sizeof(PLAYER_COLORS[0]);

struct ServerPlayer {
    bool active = false;
    uint8_t id = 0;
    float x = 400.0f;
    float y = 300.0f;
    int8_t dx = 0;
    int8_t dy = 0;
    uint8_t r = 255, g = 255, b = 155;
    char name[16] = {};
};

class GameState {
  public:
    uint8_t addPlayer(const char *name) {
        for (uint8_t i = 0; i < MAX_PLAYERS; i++) {
            if (!players_[i].active) {
                auto &p = players_[i];
                p.active = true;
                p.id = i;
                p.x = 100.0f + (i % 8) * 80.0f;
                p.y = 100.0f + (i / 8) * 80.0f;
                p.dx = p.dy = 0;
                const auto *col = PLAYER_COLORS[i % NUM_COLORS];
                p.r = col[0];
                p.g = col[1];
                p.b = col[2];
                std::strncpy(p.name, name, 15);
                p.name[15] = '\0';
                std::printf("[GameState] Player %d (%s) added\n", i, p.name);
                return i;
            }
        }
        return 255;
    }

    void removePlayer(uint8_t id) {
        if (id < MAX_PLAYERS) {
            players_[id].active = false;
            std::printf("[GameState] Player %d removed\n", id);
        }
    }

    void setInput(uint8_t id, uint8_t dx, uint8_t dy) {
        if (id < MAX_PLAYERS && players_[id].active) {
            players_[id].dx = dx;
            players_[id].dy = dy;
        }
    }

    void update(float dt) {
        for (auto &p : players_) {
            if (!p.active)
                continue;
            p.x += p.dx * PLAYER_SPEED * dt;
            p.y += p.dy * PLAYER_SPEED * dt;
            p.x = std::max(0.0f, std::min(p.x, 800.0f - PLAYER_SIZE));
            p.y = std::max(0.0f, std::min(p.y, 600.0f - PLAYER_SIZE));
        }
    }

    PktWorld buildSnapshot() const {
        PktWorld pkt;
        pkt.playerCount = 0;
        for (const auto &p : players_) {
            if (!p.active)
                continue;
            auto &s = pkt.players[pkt.playerCount++];
            s.id = p.id;
            s.x = p.x;
            s.y = p.y;

            s.r = p.r;
            s.g = p.g;
            s.b = p.g;

            std::strncpy(s.name, p.name, 15);
            s.name[15] = '\0';
        }
        return pkt;
    }

    uint8_t playerCount() const {
        uint8_t n = 0;
        for (const auto &p : players_)
            n += p.active ? 1 : 0;
        return n;
    }

  private:
    std::array<ServerPlayer, MAX_PLAYERS> players_{};
};
