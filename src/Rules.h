#pragma once
#include <vector>
#include "Card.h"
#include "Table.h"

// Regles du jeu (methodes statiques, sans etat).
class Rules {
public:
    static constexpr int kHandSize = 3;
    static constexpr int kTableSize = 4;

    // Toutes les captures legales pour 'played' sur 'table'.
    //  - si une carte de meme valeur est sur la table : on DOIT prendre une
    //    seule carte (la prise simple est obligatoire) ;
    //  - sinon : tout groupe de cartes dont la somme egale la valeur jouee.
    // Liste vide => aucune prise possible, la carte est posee.
    static std::vector<std::vector<Card>> captureOptions(const Card& played, const Table& table);

    // Donne annulee : 3 ou 4 cartes de meme valeur sur la table.
    static bool isVoidDeal(const Table& table);

    // Deux ensembles de cartes identiques (ordre ignore) ?
    static bool sameCards(const std::vector<Card>& a, const std::vector<Card>& b);
};
