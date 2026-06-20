#include "Server.hpp"
#include <arpa/inet.h>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdexcept>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

Server::Server(uint16_t port) {
    sock_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_ < 0)
        throw std::runtime_error("socket() failed");

    int flags = fcntl(sock_, F_GETFL, 0);
    fcntl(sock_, F_SETFL, flags | O_NONBLOCK);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock_, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0)
        throw std::runtime_error("bind() failed");

    std::printf("[Server] listening on UDP port %d\n", port);
}

Server::~Server() {
    if (sock_ >= 0)
        close(sock_);
}

void Server::run() {
    using Clock = std::chrono::steady_clock;
    auto lastTick = Clock::now();

    while (true) {
        poll();
        auto now = Clock::now();
        float elapsed = std::chrono::duration<float>(now - lastTick).count();

        if (elapsed >= tickRate_) {
            state_.update(elapsed);

            if (state_.playerCount() > 0) {
                PktWorld snap = state_.buildSnapshot();
                broadcast(&snap, sizeof(snap));
            }

            lastTick = now;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void Server::poll() {
    uint8_t buf[512];
    sockaddr_in from{};
    socklen_t fromLen = sizeof(from);

    while (true) {
        ssize_t n = recvfrom(sock_, buf, sizeof(buf), 0, reinterpret_cast<sockaddr *>(&from), &fromLen);
        if (n <= 0)
            break;

        PacketType tag = static_cast<PacketType>(buf[0]);
        switch (tag) {
        case PacketType::JOIN:
            if (n >= (ssize_t)sizeof(PktJoin))
                handleJoin(*reinterpret_cast<PktJoin *>(buf), from);
            break;
        case PacketType::INPUT:
            if (n >= (ssize_t)sizeof(PktInput))
                handleInput(*reinterpret_cast<PktInput *>(buf), from);
            break;
        default:
            break;
        }
    }
}

void Server::sendTo(const void *data, size_t len, const sockaddr_in &addr) {
    sendto(sock_, data, len, 0, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr));
}

void Server::broadcast(const void *data, size_t len) {
    for (auto &c : clients_) {
        if (c.active)
            sendTo(data, len, c.addr);
    }
}

void Server::handleJoin(const PktJoin &pkt, const sockaddr_in &from) {
    if (findClient(from))
        return;

    ClientRecord *slot = freeSlot();
    if (!slot) {
        std::printf("[Server] Full, rejecting\n");
        return;
    }

    uint8_t id = state_.addPlayer(pkt.name);
    if (id == 255)
        return;

    slot->active = true;
    slot->addr = from;
    slot->id = id;

    PktJoinAck ack;
    ack.id = id;
    sendTo(&ack, sizeof(ack), from);

    std::printf("[Server] '%s' joined as player %d (%d online)\n", pkt.name, id, state_.playerCount());
}

void Server::handleInput(const PktInput &pkt, const sockaddr_in &from) {
    ClientRecord *c = findClient(from);
    if (!c || c->id != pkt.id)
        return;
    state_.setInput(pkt.id, pkt.dx, pkt.dy);
}

static bool addrEqual(const sockaddr_in &a, const sockaddr_in &b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

ClientRecord *Server::findClient(const sockaddr_in &addr) {
    for (auto &c : clients_) {
        if (c.active && addrEqual(c.addr, addr))
            return &c;
    }
    return nullptr;
}

ClientRecord *Server::freeSlot() {
    for (auto &c : clients_) {
        if (!c.active)
            return &c;
    }
    return nullptr;
}
