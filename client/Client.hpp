#pragma once
#include "../common/protocol.hpp"
#include <cstdint>
#include <functional>
#include <netinet/in.h>
#include <string>
#include <sys/types.h>

class Client {
  public:
    std::function<void(uint8_t)> onJoinAck;
    std::function<void(const PktWorld &)> onWorld;
    std::function<void(uint8_t)> onDisconnect;

    Client();
    ~Client();

    Client(const Client &) = delete;
    Client &operator=(const Client &) = delete;

    bool connect(const std::string &host, uint16_t port, const std::string &name);
    void sendInput(uint8_t id, int8_t dx, int8_t dy);
    void poll();

    bool isConnected() const { return connected_; }
    uint8_t myId() const { return myId_; }

  private:
    void handlePacket(const uint8_t *buf, ssize_t len);

    int sock_ = -1;
    sockaddr_in serverAddr_{};
    bool connected_ = false;
    uint8_t myId_ = 255;
};
