#pragma once
#include <vector>
#include "../Card.h"
#include "Json.h"

// Representation JSON des cartes : {"s":couleur 0..3,"r":rang 1..10}
namespace Protocol {
inline Json cardJson(const Card& c) {
    return Json::object().set("s", static_cast<int>(c.suit())).set("r", c.rank());
}
inline Json cardsJson(const std::vector<Card>& cs) {
    Json a = Json::array();
    for (const Card& c : cs) a.push(cardJson(c));
    return a;
}
inline bool cardFromJson(const Json& j, Card& out) {
    if (!j.isObject() || !j.get("s").isNumber() || !j.get("r").isNumber()) return false;
    int s = j.get("s").integer(-1), r = j.get("r").integer(-1);
    if (s < 0 || s > 3 || r < 1 || r > 10) return false;
    out = Card(static_cast<Suit>(s), r);
    return true;
}
inline bool cardsFromJson(const Json& j, std::vector<Card>& out) {
    out.clear();
    if (!j.isArray() || j.size() > 20) return false;
    for (size_t i = 0; i < j.size(); ++i) {
        Card c(Suit::Coeur, 1);
        if (!cardFromJson(j.at(i), c)) return false;
        out.push_back(c);
    }
    return true;
}
}  // namespace Protocol
