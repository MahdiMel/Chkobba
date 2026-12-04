#include <cassert>
#include <iostream>
#include "net/Json.h"
#include "net/WebSocket.h"
#include "net/WsCrypto.h"

int main() {
    // Vecteur officiel RFC 6455 pour la poignee de main WebSocket
    assert(WsCrypto::acceptKey("dGhlIHNhbXBsZSBub25jZQ==") == "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");
    // Vecteurs SHA-1 / Base64 classiques
    assert(WsCrypto::base64(WsCrypto::sha1("abc")) == "qZk+NkcGgWq6PiVxeFDCbJzQ2J0=");
    assert(WsCrypto::base64("Man") == "TWFu" && WsCrypto::base64("Ma") == "TWE=" && WsCrypto::base64("M") == "TQ==");

    Json j;
    assert(Json::parse(R"({"t":"play","card":{"s":1,"r":7},"take":[{"s":0,"r":3},{"s":2,"r":4}],"ok":true,"n":null,"x":"a\"b\n\u00e9"})", j));
    assert(j.get("t").str() == "play");
    assert(j.get("card").get("r").integer() == 7);
    assert(j.get("take").size() == 2 && j.get("take").at(1).get("s").integer() == 2);
    assert(j.get("ok").boolean() && j.get("missing").type() == Json::Type::Null);
    assert(j.get("x").str() == "a\"b\n\xC3\xA9");

    Json o = Json::object();
    o.set("t", "hi").set("n", 3).set("a", Json::array().push(1).push("x").push(true));
    assert(o.dump() == R"({"t":"hi","n":3,"a":[1,"x",true]})");
    Json back; assert(Json::parse(o.dump(), back) && back.dump() == o.dump());

    Json bad;
    assert(!Json::parse("{\"a\":", bad));
    assert(!Json::parse("{\"a\":1} trailing", bad));
    assert(!Json::parse("[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[1]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]", bad));
    // Trame client masquee de la RFC 6455 : "Hello"
    std::string raw("\x81\x85\x37\xfa\x21\x3d\x7f\x9f\x4d\x51\x58", 11);
    WebSocket::Frame f;
    assert(WebSocket::decode(raw, f) == WebSocket::DecodeResult::Ok && f.payload == "Hello" && f.fin && raw.empty());
    std::string partial("\x81\x85\x37", 3);
    assert(WebSocket::decode(partial, f) == WebSocket::DecodeResult::NeedMore);
    std::string unmasked("\x81\x05Hello", 7);  // un client non masque est refuse
    assert(WebSocket::decode(unmasked, f) == WebSocket::DecodeResult::Error);
    assert(WebSocket::encode(WebSocket::Text, "Hi") == std::string("\x81\x02Hi", 4));
    assert(WebSocket::encode(WebSocket::Text, std::string(300, 'x')).size() == 304);
    std::cout << "Tests reseau OK.\n";
}
