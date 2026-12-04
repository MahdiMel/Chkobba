#pragma once
#include "Console.h"
#include "GameObserver.h"

class ConsoleObserver : public GameObserver {
public:
    ConsoleObserver(Console& ui, bool pauseBetweenRounds) : ui_(ui), pause_(pauseBetweenRounds) {}

    void onGameStart(const std::vector<PlayerPtr>& players, const std::vector<Team>& teams, int target) override;
    void onRoundStart(int roundNo, int dealer) override;
    void onCutDrawn(const Player& cutter, const Card& card) override;
    void onCutDecision(const Player& cutter, bool keep) override;
    void onVoidDeal() override;
    void onDeal(const Table& table, int deckRemaining, bool initial) override;
    void onMove(const Player& p, const Move& m, bool chkobba, const Table& after) override;
    void onLastTrick(int teamIndex, const std::vector<Card>& cards) override;
    void onRoundEnd(const std::vector<Team>& teams, const std::array<RoundScore, 2>& rs) override;
    void onGameEnd(int winnerTeam) override;
    void waitBeforeNextRound() override;

private:
    Console& ui_;
    bool pause_;
    const std::vector<PlayerPtr>* players_ = nullptr;
    const std::vector<Team>* teams_ = nullptr;
    int target_ = 21;
};
