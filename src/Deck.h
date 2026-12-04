#pragma once
#include <random>
#include <vector>
#include "Card.h"

// Paquet de 40 cartes (As..7, Dame, Valet, Roi dans les 4 couleurs).
class Deck {
public:
    Deck();

    void shuffle();
    Card draw();                       // retire et renvoie la carte du dessus
    bool empty() const { return cards_.empty(); }
    size_t size() const { return cards_.size(); }

    static std::vector<Card> fullSet();  // les 40 cartes, dans l'ordre
    static std::mt19937& rng();          // generateur aleatoire partage
    static void seed(unsigned s);

private:
    std::vector<Card> cards_;
};
