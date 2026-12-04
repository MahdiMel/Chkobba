#include "Round.h"
#include "Rules.h"

Round::Round(std::vector<PlayerPtr>& players, std::vector<Team>& teams, int dealer, GameObserver& obs)
    : players_(players), teams_(teams), dealer_(dealer), obs_(obs) {}

int Round::teamOf(int seat) const {
    for (size_t i = 0; i < teams_.size(); ++i)
        if (teams_[i].hasSeat(seat)) return static_cast<int>(i);
    return 0;
}

bool Round::allHandsEmpty() const {
    for (const auto& p : players_)
        if (!p->handEmpty()) return false;
    return true;
}

void Round::dealInitial() {
    const int n = static_cast<int>(players_.size());
    Player& cutter = *players_[(dealer_ + 1) % n];  // le joueur a droite du donneur

    while (true) {
        for (auto& p : players_) p->clearHand();
        table_.clear();
        deck_ = Deck();
        deck_.shuffle();

        Card cut = deck_.draw();
        obs_.onCutDrawn(cutter, cut);
        bool keep = cutter.keepCutCard(cut);
        obs_.onCutDecision(cutter, keep);
        if (keep) cutter.giveCard(cut);
        else table_.add(cut);

        for (auto& p : players_)
            while (static_cast<int>(p->hand().size()) < Rules::kHandSize) p->giveCard(deck_.draw());
        while (static_cast<int>(table_.size()) < Rules::kTableSize) table_.add(deck_.draw());

        if (!Rules::isVoidDeal(table_)) break;
        obs_.onVoidDeal();
    }
    obs_.onDeal(table_, static_cast<int>(deck_.size()), true);
}

void Round::dealHands() {
    for (auto& p : players_)
        for (int i = 0; i < Rules::kHandSize && !deck_.empty(); ++i) p->giveCard(deck_.draw());
}

// Securite : un coup invalide est remplace par un coup legal.
Move Round::validated(const Move& m, const Player& p) const {
    const auto& hand = p.hand();
    const Card* found = nullptr;
    for (const Card& c : hand)
        if (c == m.played) { found = &c; break; }
    Card played = found ? *found : hand.front();

    auto options = Rules::captureOptions(played, table_);
    if (options.empty()) return Move{played, {}};
    if (found)
        for (const auto& o : options)
            if (Rules::sameCards(o, m.captured)) return Move{played, o};
    return Move{played, options[0]};
}

void Round::play() {
    for (auto& t : teams_) t.resetRound();
    dealInitial();

    const int n = static_cast<int>(players_.size());
    int current = (dealer_ + 1) % n;  // sens inverse des aiguilles : on avance dans l'ordre des sieges
    int lastCapturer = -1;

    while (true) {
        if (allHandsEmpty()) {
            if (deck_.empty()) break;
            dealHands();
            obs_.onDeal(table_, static_cast<int>(deck_.size()), false);
        }

        Player& p = *players_[current];
        const int team = teamOf(p.seat());
        const bool last = deck_.empty() && p.hand().size() == 1 && current == dealer_;
        PlayerView view{table_, p.hand(), teams_, p.seat(), team, static_cast<int>(deck_.size()), last};

        obs_.onTurn(p);
        Move m = validated(p.chooseMove(view), p);
        p.removeFromHand(m.played);
        const bool lastCard = deck_.empty() && allHandsEmpty();

        bool chkobba = false;
        if (m.isCapture()) {
            table_.remove(m.captured);
            teams_[team].capture(m.captured);
            teams_[team].capture(m.played);
            lastCapturer = team;
            if (table_.empty() && !lastCard) {  // pas de chkobba avec la derniere carte
                teams_[team].addChkobba();
                chkobba = true;
            }
        } else {
            table_.add(m.played);
        }
        obs_.onMove(p, m, chkobba, table_);

        current = (current + 1) % n;
    }

    // Derniere prise : le reste de la table va au dernier qui a capture (sans point de chkobba).
    if (!table_.empty() && lastCapturer >= 0) {
        obs_.onLastTrick(lastCapturer, table_.cards());
        teams_[lastCapturer].capture(table_.cards());
        table_.clear();
    }
}
