#pragma once
#include "../common/protocol.hpp"
#include "GameState.hpp"
#include <array>
#include <cstddef>
#include <netinet/in.h>

struct ClientRecord {
    bool active = false;
    sockaddr_in addr = {};
    uint8_t id = 0;
};

class Server {
  public:
    explicit Server(uint16_t port = SERVER_PORT);
    ~Server();

    Server(const Server &) = delete;
    Server &operator=(const Server &) = delete;

    void run();

  private:
    void poll();
    void sendTo(const void *data, size_t len, const sockaddr_in &addr);
    void broadcast(const void *data, size_t len);

    void handleJoin(const PktJoin &, const sockaddr_in &);
    void handleInput(const PktInput &, const sockaddr_in &);

    ClientRecord *findClient(const sockaddr_in &);
    ClientRecord *freeSlot();

    int sock_ = -1;
    std::array<ClientRecord, MAX_PLAYERS> clients_{};
    GameState state_;

    float tickRate_ = 1.0f / 60.0f;
};
