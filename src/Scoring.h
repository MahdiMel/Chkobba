#pragma once
#include <array>
#include "Team.h"

// Points d'une equipe pour une manche.
struct RoundScore {
    int karta = 0;    // le plus de cartes (rien si 20-20)
    int dineri = 0;   // le plus de carreaux (rien si 5-5)
    int bermila = 0;  // le plus de 7, departage par les 6
    int hayya = 0;    // a pris le 7 de carreau
    int chkobba = 0;  // 1 point par chkobba
    int total() const { return karta + dineri + bermila + hayya + chkobba; }
};

class Scoring {
public:
    static std::array<RoundScore, 2> compute(const Team& a, const Team& b);
};
