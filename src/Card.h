#pragma once
#include <iosfwd>
#include <string>

// Couleurs du jeu de 40 cartes. Carreau = "dineri".
enum class Suit { Coeur = 0, Carreau = 1, Pique = 2, Trefle = 3 };

// Une carte de Chkobba. Le rang (1..10) est aussi la valeur de la carte :
// 1 = As, 2..7 = valeur faciale, 8 = Dame, 9 = Valet, 10 = Roi
// (attention : Dame = 8 et Valet = 9, l'inverse du jeu habituel).
class Card {
public:
    Card(Suit suit, int rank);

    // Constructeur par copie EXPLICITE (ecrit a la main) + affectation coherente (regle des trois).
    // Sans operator=, GCC (-Wextra) signalerait un "deprecated-copy" a chaque affectation de carte.
    Card(const Card& other);
    Card& operator=(const Card& other);

    Suit suit() const { return suit_; }
    int rank() const { return rank_; }
    int value() const { return rank_; }

    bool isDiamond() const { return suit_ == Suit::Carreau; }
    bool isSeven() const { return rank_ == 7; }
    bool isSix() const { return rank_ == 6; }
    bool isHayya() const { return isSeven() && isDiamond(); }  // le 7 de carreau

    std::string toString(bool color = true) const;

    bool operator==(const Card& o) const { return suit_ == o.suit_ && rank_ == o.rank_; }
    bool operator!=(const Card& o) const { return !(*this == o); }

private:
    Suit suit_;
    int rank_;
};

// Affichage lisible d'une carte : "7♦", "R10♠"... (sans couleurs ANSI)
std::ostream& operator<<(std::ostream& os, const Card& c);
