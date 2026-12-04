#pragma once
#include <array>
#include <vector>
#include "Card.h"
#include "Move.h"
#include "Player.h"
#include "Scoring.h"
#include "Table.h"
#include "Team.h"

// Levee pour interrompre proprement une partie en cours (serveur arrete, table vide).
struct GameAborted {};

// Interface d'evenements : Round/Game ne font AUCUN affichage, ils notifient un observateur.
//  - ConsoleObserver : affichage terminal
//  - NetObserver     : diffusion aux navigateurs (serveur en ligne)
class GameObserver {
public:
    virtual ~GameObserver() = default;
    virtual void onGameStart(const std::vector<PlayerPtr>&, const std::vector<Team>&, int /*target*/) {}
    virtual void onRoundStart(int /*roundNo*/, int /*dealer*/) {}
    virtual void onCutDrawn(const Player&, const Card&) {}
    virtual void onCutDecision(const Player&, bool /*keep*/) {}
    virtual void onVoidDeal() {}
    virtual void onDeal(const Table&, int /*deckRemaining*/, bool /*initial*/) {}
    virtual void onTurn(const Player&) {}
    virtual void onMove(const Player&, const Move&, bool /*chkobba*/, const Table& /*after*/) {}
    virtual void onLastTrick(int /*teamIndex*/, const std::vector<Card>&) {}
    virtual void onRoundEnd(const std::vector<Team>&, const std::array<RoundScore, 2>&) {}
    virtual void onGameEnd(int /*winnerTeam*/) {}
    virtual void waitBeforeNextRound() {}
};
