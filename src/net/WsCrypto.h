#pragma once
#include <string>

// SHA-1 + Base64 : necessaires uniquement pour la poignee de main WebSocket (RFC 6455).
namespace WsCrypto {
std::string sha1(const std::string& data);          // 20 octets bruts
std::string base64(const std::string& data);
std::string acceptKey(const std::string& clientKey); // valeur de Sec-WebSocket-Accept
}
