#include "Client.hpp"
#include <arpa/inet.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

Client::Client() {
    sock_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_ < 0)
        throw std::runtime_error("socket() failed");

    int flags = fcntl(sock_, F_GETFL, 0);
    fcntl(sock_, F_SETFL, flags | O_NONBLOCK);
}

Client::~Client() {
    if (sock_ >= 0)
        close(sock_);
}

bool Client::connect(const std::string &host, uint16_t port, const std::string &name) {
    std::memset(&serverAddr_, 0, sizeof(serverAddr_));
    serverAddr_.sin_family = AF_INET;
    serverAddr_.sin_port = htons(port);

    if (inet_pton(AF_INET, host.c_str(), &serverAddr_.sin_addr) <= 0) {
        std::fprintf(stderr, "[Client] Bad address: %s\n", host.c_str());
        return false;
    }

    PktJoin pkt{};
    std::strncpy(pkt.name, name.c_str(), 15);
    pkt.name[15] = '\0';

    sendto(sock_, &pkt, sizeof(pkt), 0, reinterpret_cast<sockaddr *>(&serverAddr_), sizeof(serverAddr_));

    std::printf("[Clinet] join send to %s:%d as '%s'\n", host.c_str(), port, name.c_str());
    return true;
}

void Client::sendInput(uint8_t id, int8_t dx, int8_t dy) {
    if (!connected_)
        return;

    PktInput pkt{};
    pkt.id = id;
    pkt.dx = dx;
    pkt.dy = dy;

    sendto(sock_, &pkt, sizeof(pkt), 0, reinterpret_cast<sockaddr *>(&serverAddr_), sizeof(serverAddr_));
}

void Client::poll() {
    uint8_t buf[2048];
    sockaddr_in from{};
    socklen_t fromLen = sizeof(from);

    while (true) {
        ssize_t n = recvfrom(sock_, buf, sizeof(buf), 0, reinterpret_cast<sockaddr *>(&from), &fromLen);
        if (n <= 0)
            break;
        handlePacket(buf, n);
    }
}

void Client::handlePacket(const uint8_t *buf, ssize_t len) {
    if (len < 1)
        return;
    PacketType tag = static_cast<PacketType>(buf[0]);

    switch (tag) {
    case PacketType::JOIN_ACK: {
        if (len < (ssize_t)sizeof(PktJoinAck))
            break;
        myId_ = reinterpret_cast<const PktJoinAck *>(buf)->id;
        connected_ = true;
        std::printf("[Client] Connected! id=%d\n", myId_);
        if (onJoinAck)
            onJoinAck(myId_);
        break;
    }
    case PacketType::WORLD: {
        if (len < (ssize_t)sizeof(PktWorld))
            break;
        if (onWorld)
            onWorld(*reinterpret_cast<const PktWorld *>(buf));
        break;
    }
    case PacketType::DISCONNECT: {
        if (len < (ssize_t)sizeof(PktDisconnect))
            break;
        uint8_t id = reinterpret_cast<const PktDisconnect *>(buf)->id;
        std::printf("[Clinet] Player %d left\n", id);
        if (onDisconnect)
            onDisconnect(id);
        break;
    }
    default:
        break;
    }
}
