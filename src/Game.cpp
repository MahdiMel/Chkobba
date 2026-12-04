#include "Game.h"
#include <algorithm>
#include <random>
#include "Deck.h"
#include "Round.h"
#include "Scoring.h"

Game::Game(std::vector<PlayerPtr> players, std::vector<Team> teams, int target, GameObserver& obs)
    : players_(std::move(players)), teams_(std::move(teams)), target_(target), obs_(obs) {}

int Game::run() {
    const int n = static_cast<int>(players_.size());
    obs_.onGameStart(players_, teams_, target_);
    int dealer = std::uniform_int_distribution<int>(0, n - 1)(Deck::rng());
    int roundNo = 0;

    while (true) {
        obs_.onRoundStart(++roundNo, dealer);
        Round round(players_, teams_, dealer, obs_);
        round.play();

        auto rs = Scoring::compute(teams_[0], teams_[1]);
        for (int i = 0; i < 2; ++i) {
            teams_[i].addScore(rs[i].total());
            chkobbas_[i] += teams_[i].chkobbas();
            points_[i] += rs[i].total();
        }
        obs_.onRoundEnd(teams_, rs);

        const int a = teams_[0].score(), b = teams_[1].score();
        // Fin si l'objectif est atteint ET pas d'egalite exacte (sinon on rejoue une manche).
        if (std::max(a, b) >= target_ && a != b) break;

        dealer = (dealer + 1) % n;
        obs_.waitBeforeNextRound();
    }

    const int winner = teams_[0].score() > teams_[1].score() ? 0 : 1;
    obs_.onGameEnd(winner);
    return winner;
}
