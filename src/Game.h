#pragma once
#include <vector>
#include "GameObserver.h"
#include "Player.h"
#include "Team.h"

// Une partie : enchaine les manches jusqu'a ce qu'une equipe atteigne l'objectif.
// Independante de l'interface : console ou reseau selon l'observateur fourni.
class Game {
public:
    Game(std::vector<PlayerPtr> players, std::vector<Team> teams, int target, GameObserver& obs);

    int run();  // renvoie l'index de l'equipe gagnante (0 ou 1)

    const std::vector<Team>& teams() const { return teams_; }
    int teamChkobbas(int t) const { return chkobbas_[t]; }
    int teamPoints(int t) const { return points_[t]; }

private:
    std::vector<PlayerPtr> players_;
    std::vector<Team> teams_;
    int target_;
    GameObserver& obs_;
    int chkobbas_[2] = {0, 0};
    int points_[2] = {0, 0};
};
