#include "Card.h"
#include <ostream>

Card::Card(Suit suit, int rank) : suit_(suit), rank_(rank) {}

Card::Card(const Card& other) : suit_(other.suit_), rank_(other.rank_) {}

Card& Card::operator=(const Card& other) {
    if (this != &other) {  // protection contre l'auto-affectation
        suit_ = other.suit_;
        rank_ = other.rank_;
    }
    return *this;
}

std::ostream& operator<<(std::ostream& os, const Card& c) { return os << c.toString(false); }

static const char* suitSymbol(Suit s) {
    switch (s) {
        case Suit::Coeur:   return "\xE2\x99\xA5";  // ♥
        case Suit::Carreau: return "\xE2\x99\xA6";  // ♦
        case Suit::Pique:   return "\xE2\x99\xA0";  // ♠
        case Suit::Trefle:  return "\xE2\x99\xA3";  // ♣
    }
    return "?";
}

std::string Card::toString(bool color) const {
    std::string label;
    switch (rank_) {
        case 1:  label = "A";   break;
        case 8:  label = "D8";  break;  // Dame
        case 9:  label = "V9";  break;  // Valet
        case 10: label = "R10"; break;  // Roi
        default: label = std::to_string(rank_);
    }
    std::string s = label + suitSymbol(suit_);
    if (color && (suit_ == Suit::Coeur || suit_ == Suit::Carreau))
        return "\033[31m" + s + "\033[0m";
    return s;
}
