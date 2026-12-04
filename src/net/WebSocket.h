#pragma once
#include <string>

// Trames WebSocket (RFC 6455).
namespace WebSocket {
enum Opcode { Continuation = 0, Text = 1, Binary = 2, Close = 8, Ping = 9, Pong = 10 };

struct Frame {
    bool fin = true;
    int opcode = Text;
    std::string payload;
};

enum class DecodeResult { NeedMore, Ok, Error };

// Decode UNE trame client (masquee) au debut de 'buf' ; consomme les octets si Ok.
DecodeResult decode(std::string& buf, Frame& out, size_t maxPayload = 1 << 16);
// Encode une trame serveur (non masquee).
std::string encode(int opcode, const std::string& payload);
}
