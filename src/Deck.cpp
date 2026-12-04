#include "Deck.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <stdexcept>

Deck::Deck() : cards_(fullSet()) {}

std::vector<Card> Deck::fullSet() {
    std::vector<Card> all;
    for (int s = 0; s < 4; ++s)
        for (int r = 1; r <= 10; ++r)
            all.emplace_back(static_cast<Suit>(s), r);
    return all;
}

std::mt19937& Deck::rng() {
    // std::random_device est deterministe sur d'anciens MinGW (GCC < 9.2, ex. Code::Blocks 20.03) :
    // on melange donc plusieurs sources (horloge, adresse memoire, random_device) pour que chaque partie soit differente.
    static std::mt19937 gen = [] {
        std::random_device rd;
        const auto now = static_cast<unsigned>(std::chrono::high_resolution_clock::now().time_since_epoch().count());
        int local = 0;
        std::seed_seq seq{rd(), rd(), now, static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(&local))};
        return std::mt19937(seq);
    }();
    return gen;
}

void Deck::seed(unsigned s) { rng().seed(s); }

void Deck::shuffle() { std::shuffle(cards_.begin(), cards_.end(), rng()); }

Card Deck::draw() {
    if (cards_.empty()) throw std::runtime_error("Deck::draw sur un paquet vide");
    Card c = cards_.back();
    cards_.pop_back();
    return c;
}
