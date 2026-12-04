#pragma once
#include <vector>
#include "Card.h"

// Un coup : la carte jouee + les cartes de la table qu'elle capture
// (liste vide = la carte est simplement posee sur la table).
struct Move {
    Card played;
    std::vector<Card> captured;
    bool isCapture() const { return !captured.empty(); }
};
