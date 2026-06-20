#pragma once
#include <cstdint>

constexpr uint16_t SERVER_PORT = 9000;
constexpr uint32_t MAX_PLAYERS = 16;
constexpr float PLAYER_SPEED = 200.0f;
constexpr float PLAYER_SIZE = 32.0f;

enum class PacketType : uint8_t {
    // C -> S
    JOIN = 0x01,  // 1
    INPUT = 0x02, // 2
    // S -> C
    JOIN_ACK = 0x10,   // 16
    WORLD = 0x11,      // 17
    DISCONNECT = 0x12, // 18
};

#pragma pack(push, 1)

struct PktJoin {
    PacketType type = PacketType::JOIN;
    char name[16] = {};
};

struct PktInput {
    PacketType type = PacketType::INPUT;
    uint8_t id = 0;
    int8_t dx = 0;
    int8_t dy = 0;
};

struct PktJoinAck {
    PacketType type = PacketType::JOIN_ACK;
    uint8_t id = 0;
};

struct PlayerState {
    uint8_t id = 0;
    float x = 0.0f;
    float y = 0.0f;
    uint8_t r, g, b = 0;
    char name[16] = {};
};

struct PktWorld {
    PacketType type = PacketType::WORLD;
    uint8_t playerCount = 0;
    PlayerState players[MAX_PLAYERS] = {};
};

struct PktDisconnect {
    PacketType type = PacketType::DISCONNECT;
    uint8_t id = 0;
};

#pragma pack(pop)
