#include "WebSocket.h"
#include <cstdint>

namespace WebSocket {

DecodeResult decode(std::string& buf, Frame& out, size_t maxPayload) {
    if (buf.size() < 2) return DecodeResult::NeedMore;
    const uint8_t b0 = static_cast<uint8_t>(buf[0]), b1 = static_cast<uint8_t>(buf[1]);
    if (b0 & 0x70) return DecodeResult::Error;  // bits RSV non negocies
    const bool masked = b1 & 0x80;
    uint64_t len = b1 & 0x7F;
    size_t pos = 2;
    if (len == 126) {
        if (buf.size() < 4) return DecodeResult::NeedMore;
        len = (static_cast<uint8_t>(buf[2]) << 8) | static_cast<uint8_t>(buf[3]);
        pos = 4;
    } else if (len == 127) {
        if (buf.size() < 10) return DecodeResult::NeedMore;
        len = 0;
        for (int i = 0; i < 8; ++i) len = (len << 8) | static_cast<uint8_t>(buf[2 + i]);
        pos = 10;
    }
    if (!masked || len > maxPayload) return DecodeResult::Error;  // un client DOIT masquer
    if (buf.size() < pos + 4 + len) return DecodeResult::NeedMore;

    uint8_t mask[4];
    for (int i = 0; i < 4; ++i) mask[i] = static_cast<uint8_t>(buf[pos + i]);
    pos += 4;
    out.fin = b0 & 0x80;
    out.opcode = b0 & 0x0F;
    out.payload.resize(static_cast<size_t>(len));
    for (size_t i = 0; i < len; ++i) out.payload[i] = static_cast<char>(static_cast<uint8_t>(buf[pos + i]) ^ mask[i % 4]);
    buf.erase(0, pos + static_cast<size_t>(len));
    return DecodeResult::Ok;
}

std::string encode(int opcode, const std::string& payload) {
    std::string f;
    f += static_cast<char>(0x80 | (opcode & 0x0F));
    const size_t n = payload.size();
    if (n < 126) f += static_cast<char>(n);
    else if (n < 65536) { f += static_cast<char>(126); f += static_cast<char>(n >> 8); f += static_cast<char>(n & 0xFF); }
    else { f += static_cast<char>(127); for (int i = 7; i >= 0; --i) f += static_cast<char>((static_cast<uint64_t>(n) >> (i * 8)) & 0xFF); }
    f += payload;
    return f;
}

}  // namespace WebSocket
