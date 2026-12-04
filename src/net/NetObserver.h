#pragma once
#include "../GameObserver.h"
#include "OnlineTable.h"

// Traduit les evenements de la partie en messages JSON envoyes aux navigateurs.
class NetObserver : public GameObserver {
public:
    explicit NetObserver(OnlineTable& table) : table_(table) {}

    void onGameStart(const std::vector<PlayerPtr>& players, const std::vector<Team>& teams, int target) override;
    void onRoundStart(int roundNo, int dealer) override;
    void onCutDrawn(const Player& cutter, const Card& card) override;
    void onCutDecision(const Player& cutter, bool keep) override;
    void onVoidDeal() override;
    void onDeal(const Table& table, int deckRemaining, bool initial) override;
    void onTurn(const Player& p) override;
    void onMove(const Player& p, const Move& m, bool chkobba, const Table& after) override;
    void onLastTrick(int teamIndex, const std::vector<Card>& cards) override;
    void onRoundEnd(const std::vector<Team>& teams, const std::array<RoundScore, 2>& rs) override;
    void onGameEnd(int winnerTeam) override;
    void waitBeforeNextRound() override;

private:
    void sleepMs(int ms) const;  // interruptible : leve GameAborted si la table est arretee
    Json handCounts() const;

    OnlineTable& table_;
    const std::vector<PlayerPtr>* players_ = nullptr;
    const std::vector<Team>* teams_ = nullptr;
    int target_ = 21;
    int lastScores_[2] = {0, 0};
};
