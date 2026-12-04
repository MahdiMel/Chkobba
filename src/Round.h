#pragma once
#include <vector>
#include "Deck.h"
#include "GameObserver.h"
#include "Player.h"
#include "Table.h"
#include "Team.h"

// Une manche complete : coupe, donnes successives, tours de jeu, derniere prise.
// Aucun affichage : tout passe par le GameObserver.
class Round {
public:
    Round(std::vector<PlayerPtr>& players, std::vector<Team>& teams, int dealer, GameObserver& obs);
    void play();

private:
    void dealInitial();
    void dealHands();
    bool allHandsEmpty() const;
    int teamOf(int seat) const;
    Move validated(const Move& m, const Player& p) const;

    std::vector<PlayerPtr>& players_;
    std::vector<Team>& teams_;
    int dealer_;
    GameObserver& obs_;
    Deck deck_;
    Table table_;
};
