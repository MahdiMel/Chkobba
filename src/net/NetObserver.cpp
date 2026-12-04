#include "NetObserver.h"
#include <chrono>
#include <cstdlib>
#include <thread>
#include "Protocol.h"

namespace {
constexpr int kBotThinkMs = 900;
constexpr int kChkobbaPauseMs = 1300;
constexpr int kRoundPauseSeconds = 9;
constexpr int kEndPauseMs = 7000;
}  // namespace

// CHK_FAST=1 (tests) : pauses divisees par 20. Sans effet en production.
static int scaled(int ms) { static const bool fast = std::getenv("CHK_FAST") != nullptr; return fast ? ms / 20 : ms; }

void NetObserver::sleepMs(int ms) const {
    ms = scaled(ms);
    for (int waited = 0; waited < ms; waited += 100) {
        if (table_.aborted()) throw GameAborted{};
        std::this_thread::sleep_for(std::chrono::milliseconds(ms >= 100 ? 100 : ms > 0 ? ms : 1));
    }
    if (table_.aborted()) throw GameAborted{};
}

Json NetObserver::handCounts() const {
    Json a = Json::array();
    for (const auto& p : *players_) a.push(static_cast<int>(p->hand().size()));
    return a;
}

void NetObserver::onGameStart(const std::vector<PlayerPtr>& players, const std::vector<Team>& teams, int target) {
    players_ = &players;
    teams_ = &teams;
    target_ = target;

    Json ps = Json::array();
    for (const auto& p : players)
        ps.push(Json::object().set("name", p->name()).set("seat", p->seat()).set("bot", !p->isHuman()));
    Json ts = Json::array();
    for (const Team& t : teams) {
        Json seats = Json::array();
        for (const auto& p : players)
            if (t.hasSeat(p->seat())) seats.push(p->seat());
        ts.push(Json::object().set("name", t.name()).set("seats", seats));
    }
    for (const auto& m : table_.members()) {
        Json j = Json::object();
        j.set("t", "game_start").set("seat", m.remote->seat()).set("target", target).set("players", ps).set("teams", ts);
        m.client->sendJson(j);
    }
}

void NetObserver::onRoundStart(int roundNo, int dealer) {
    table_.broadcast(Json::object().set("t", "round_start").set("round", roundNo).set("dealer", dealer));
}

void NetObserver::onCutDrawn(const Player& cutter, const Card& card) {
    table_.broadcast(Json::object().set("t", "cut").set("seat", cutter.seat()).set("card", Protocol::cardJson(card)));
}

void NetObserver::onCutDecision(const Player& cutter, bool keep) {
    table_.broadcast(Json::object().set("t", "cut_result").set("seat", cutter.seat()).set("keep", keep));
    sleepMs(700);
}

void NetObserver::onVoidDeal() {
    table_.broadcast(Json::object().set("t", "void_deal"));
    sleepMs(1500);
}

void NetObserver::onDeal(const Table& table, int deckRemaining, bool initial) {
    Json base = Json::object();
    base.set("t", "deal").set("initial", initial).set("table", Protocol::cardsJson(table.cards()))
        .set("deck", deckRemaining).set("counts", handCounts());
    for (const auto& m : table_.members()) {
        Json j = base;
        j.set("hand", Protocol::cardsJson(m.remote->hand()));
        m.client->sendJson(j);
    }
    sleepMs(initial ? 900 : 600);
}

void NetObserver::onTurn(const Player& p) {
    table_.broadcast(Json::object().set("t", "turn").set("seat", p.seat())
                         .set("timeout", p.isHuman() ? 60 : 0));
    if (!p.isHuman()) sleepMs(kBotThinkMs);
}

void NetObserver::onMove(const Player& p, const Move& m, bool chkobba, const Table& after) {
    Json j = Json::object();
    j.set("t", "move").set("seat", p.seat()).set("card", Protocol::cardJson(m.played))
        .set("captured", Protocol::cardsJson(m.captured)).set("chkobba", chkobba)
        .set("table", Protocol::cardsJson(after.cards())).set("counts", handCounts());
    table_.broadcast(j);
    sleepMs(chkobba ? kChkobbaPauseMs : 350);
}

void NetObserver::onLastTrick(int teamIndex, const std::vector<Card>& cards) {
    table_.broadcast(Json::object().set("t", "last_trick").set("team", teamIndex).set("cards", Protocol::cardsJson(cards)));
    sleepMs(1500);
}

void NetObserver::onRoundEnd(const std::vector<Team>& teams, const std::array<RoundScore, 2>& rs) {
    Json ts = Json::array();
    for (int i = 0; i < 2; ++i) {
        const Team& t = teams[i];
        ts.push(Json::object().set("name", t.name()).set("cards", t.countCards()).set("diamonds", t.countDiamonds())
                    .set("sevens", t.countSevens()).set("sixes", t.countSixes()).set("hayya", t.hasHayya())
                    .set("chkobbas", t.chkobbas()).set("karta", rs[i].karta).set("dineri", rs[i].dineri)
                    .set("bermila", rs[i].bermila).set("hayyaPt", rs[i].hayya).set("chkobbaPt", rs[i].chkobba)
                    .set("total", rs[i].total()).set("score", t.score()));
        lastScores_[i] = t.score();
    }
    const int a = teams[0].score(), b = teams[1].score();
    const bool finalRound = std::max(a, b) >= target_ && a != b;
    table_.broadcast(Json::object().set("t", "round_end").set("teams", ts).set("next", finalRound ? 0 : kRoundPauseSeconds));
}

void NetObserver::waitBeforeNextRound() { sleepMs(kRoundPauseSeconds * 1000); }

void NetObserver::onGameEnd(int winnerTeam) {
    sleepMs(kEndPauseMs);  // laisse lire le decompte de la derniere manche
    table_.broadcast(Json::object().set("t", "game_end").set("winner", winnerTeam)
                         .set("scores", Json::array().push(lastScores_[0]).push(lastScores_[1])));
}
