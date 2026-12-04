#include "Client.h"
#include <chrono>
#include "WebSocket.h"

Client::Client(socket_t fd, int id_) : id(id_), fd_(fd) {}

Client::~Client() {
    if (fd_ != kInvalidSocket) closeSocket(fd_);
}

void Client::sendFrame(int opcode, const std::string& payload) {
    if (!open_ || !ws_) return;
    std::lock_guard<std::mutex> lk(outMu_);
    out_ += WebSocket::encode(opcode, payload);
    if (out_.size() > (4u << 20)) open_ = false;  // client trop lent : on coupe
}

void Client::sendText(const std::string& s) { sendFrame(WebSocket::Text, s); }

void Client::sendRaw(const std::string& bytes, bool closeAfter) {
    std::lock_guard<std::mutex> lk(outMu_);
    out_ += bytes;
    if (closeAfter) closeAfterFlush_ = true;
}

void Client::closeWhenFlushed() {
    std::lock_guard<std::mutex> lk(outMu_);
    closeAfterFlush_ = true;
}

bool Client::readData() {
    char buf[8192];
    while (true) {
        int n = static_cast<int>(recv(fd_, buf, sizeof buf, 0));
        if (n > 0) {
            inbuf.append(buf, static_cast<size_t>(n));
            if (inbuf.size() > (1u << 20)) return false;
            continue;
        }
        if (n == 0) return false;
        return wouldBlock();
    }
}

bool Client::flush() {
    std::lock_guard<std::mutex> lk(outMu_);
    while (!out_.empty()) {
        int n = static_cast<int>(send(fd_, out_.data(), out_.size(), kSendFlags));
        if (n > 0) { out_.erase(0, static_cast<size_t>(n)); continue; }
        return n < 0 && wouldBlock();
    }
    return true;
}

bool Client::hasPendingOutput() const {
    std::lock_guard<std::mutex> lk(outMu_);
    return !out_.empty();
}

bool Client::finished() const {
    std::lock_guard<std::mutex> lk(outMu_);
    return !open_ || (closeAfterFlush_ && out_.empty());
}

bool Client::allowMessage() {
    using namespace std::chrono;
    const long long now = duration_cast<seconds>(steady_clock::now().time_since_epoch()).count();
    if (now != windowStart_) { windowStart_ = now; windowCount_ = 0; }
    return ++windowCount_ <= 60;  // max 60 messages / seconde
}

void Client::closeNow() {
    open_ = false;
    if (fd_ != kInvalidSocket) { closeSocket(fd_); fd_ = kInvalidSocket; }
}
