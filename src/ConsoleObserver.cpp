#include "ConsoleObserver.h"
#include "Lang.h"

void ConsoleObserver::onGameStart(const std::vector<PlayerPtr>& players, const std::vector<Team>& teams, int target) {
    players_ = &players;
    teams_ = &teams;
    target_ = target;
}

void ConsoleObserver::onRoundStart(int roundNo, int dealer) {
    ui_.title(tr(Text::NewRound) + " " + std::to_string(roundNo));
    ui_.println(tr(Text::Dealer) + ": " + (*players_)[dealer]->name());
}

void ConsoleObserver::onCutDrawn(const Player& cutter, const Card& card) {
    ui_.println(cutter.name() + " " + tr(Text::CutDraws) + " " + ui_.card(card));
}

void ConsoleObserver::onCutDecision(const Player& cutter, bool keep) {
    ui_.println(cutter.name() + " " + tr(keep ? Text::KeepsCut : Text::LaysCut));
}

void ConsoleObserver::onVoidDeal() { ui_.println(ui_.paint(tr(Text::VoidDeal), "33")); }

void ConsoleObserver::onDeal(const Table& table, int deckRemaining, bool initial) {
    if (!initial) {
        ui_.println();
        ui_.println(tr(Text::DealingHands) + " " + std::to_string(deckRemaining));
    }
    ui_.showTable(table);
}

void ConsoleObserver::onMove(const Player& p, const Move& m, bool chkobba, const Table& after) {
    if (m.isCapture())
        ui_.println(p.name() + " " + tr(Text::Plays) + " " + ui_.card(m.played) + "  ->  " + tr(Text::Takes) + " " +
                    ui_.cards(m.captured));
    else
        ui_.println(p.name() + " " + tr(Text::Lays) + " " + ui_.card(m.played));
    if (chkobba) ui_.println(ui_.paint(tr(Text::ChkobbaBang), "1;33"));
    ui_.showTable(after);
    if (!p.isHuman()) ui_.delay();
}

void ConsoleObserver::onLastTrick(int teamIndex, const std::vector<Card>& cards) {
    ui_.println(tr(Text::LastTrick) + " " + (*teams_)[teamIndex].name() + " : " + ui_.cards(cards, " "));
}

void ConsoleObserver::onRoundEnd(const std::vector<Team>& teams, const std::array<RoundScore, 2>& rs) {
    ui_.showRoundSummary(teams, rs);
    ui_.println();
    ui_.showScoreBoard(teams, target_);
}

void ConsoleObserver::onGameEnd(int winner) {
    ui_.println();
    int humanTeam = -1;
    for (const auto& p : *players_)
        if (p->isHuman())
            for (size_t i = 0; i < teams_->size(); ++i)
                if ((*teams_)[i].hasSeat(p->seat())) humanTeam = static_cast<int>(i);
    if (humanTeam < 0) {
        ui_.println(ui_.bold(tr(Text::WinnerIs) + " " + (*teams_)[winner].name()));
    } else {
        bool won = winner == humanTeam;
        ui_.println(ui_.paint(tr(won ? Text::YouWin : Text::YouLose), won ? "1;32" : "1;31"));
    }
}

void ConsoleObserver::waitBeforeNextRound() {
    if (pause_) ui_.pause();
}
