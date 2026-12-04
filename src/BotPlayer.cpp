#include "BotPlayer.h"
#include <algorithm>
#include <cmath>
#include <random>
#include "Deck.h"
#include "Rules.h"

namespace {
struct Candidate {
    Card card;
    std::vector<Card> cap;
    double score;
};

// Valeur strategique d'une carte une fois dans notre pile.
double worth(const Card& c) {
    double w = 1.0;                 // karta
    if (c.isDiamond()) w += 1.0;    // dineri
    if (c.isSeven()) w += 2.0;      // bermila
    if (c.isSix()) w += 0.7;        // departage de la bermila
    if (c.isHayya()) w += 6.0;      // 7ayya
    return w;
}
}  // namespace

bool BotPlayer::keepCutCard(const Card& cut) {
    if (level_ == BotLevel::Easy) return std::uniform_int_distribution<int>(0, 1)(Deck::rng()) == 0;
    return cut.isSeven();
}

std::vector<Card> BotPlayer::unseenCards(const PlayerView& v) const {
    std::vector<Card> unseen;
    for (const Card& c : Deck::fullSet()) {
        bool known = std::find(v.hand.begin(), v.hand.end(), c) != v.hand.end() ||
                     std::find(v.table.cards().begin(), v.table.cards().end(), c) != v.table.cards().end();
        for (const Team& t : v.teams)
            if (!known && std::find(t.pile().begin(), t.pile().end(), c) != t.pile().end()) known = true;
        if (!known) unseen.push_back(c);
    }
    return unseen;
}

// Probabilite qu'un adversaire puisse vider la table restante au prochain coup.
double BotPlayer::sweepRisk(const std::vector<Card>& tableAfter, const std::vector<Card>& unseen,
                            size_t opponents) const {
    if (tableAfter.empty()) return 0.0;
    int sum = 0;
    for (const Card& c : tableAfter) sum += c.value();
    if (sum > 10) return 0.0;
    if (tableAfter.size() > 1)
        for (const Card& c : tableAfter)
            if (c.value() == sum) return 0.0;  // prise simple obligatoire : pas de balayage

    const int U = static_cast<int>(unseen.size());
    const int k = static_cast<int>(std::count_if(unseen.begin(), unseen.end(),
                                                 [&](const Card& c) { return c.value() == sum; }));
    if (k == 0 || U == 0) return 0.0;

    double pNone = 1.0;
    for (int i = 0; i < 3 && U - i > 0; ++i) pNone *= std::max(0, U - k - i) / static_cast<double>(U - i);
    double p = 1.0 - pNone;
    return 1.0 - std::pow(1.0 - p, static_cast<double>(opponents));
}

double BotPlayer::evaluate(const Card& played, const std::vector<Card>& cap, const PlayerView& v,
                           const std::vector<Card>& unseen, size_t opponents) const {
    std::vector<Card> remaining = v.table.cards();
    for (const Card& c : cap) {
        auto it = std::find(remaining.begin(), remaining.end(), c);
        if (it != remaining.end()) remaining.erase(it);
    }

    double s = 0.0;
    if (!cap.empty()) {
        s += worth(played);
        for (const Card& c : cap) s += worth(c);
        if (remaining.empty() && !v.lastCardOfRound) s += 8.0;  // chkobba
    } else {
        s -= worth(played) * 1.2;  // on donne une carte a l'adversaire
        remaining.push_back(played);
    }

    if (!remaining.empty() && level_ >= BotLevel::Hard) {
        int sum = 0;
        for (const Card& c : remaining) sum += c.value();
        double risk = (level_ == BotLevel::Expert) ? sweepRisk(remaining, unseen, opponents)
                                                   : (sum <= 10 ? 0.35 : 0.0);
        s -= risk * 8.0;
        for (const Card& c : remaining) {
            if (c.isHayya()) s -= 3.0;
            else if (c.isSeven()) s -= 0.8;
        }
    }
    return s;
}

Move BotPlayer::chooseMove(const PlayerView& v) {
    std::vector<Candidate> cands;
    for (const Card& c : v.hand) {
        auto opts = Rules::captureOptions(c, v.table);
        if (opts.empty()) cands.push_back({c, {}, 0.0});
        else for (auto& o : opts) cands.push_back({c, o, 0.0});
    }

    auto& rng = Deck::rng();
    if (level_ == BotLevel::Easy) {
        const Candidate& pick = cands[std::uniform_int_distribution<size_t>(0, cands.size() - 1)(rng)];
        return Move{pick.card, pick.cap};
    }

    const size_t opponents = v.teams[1 - v.teamIndex].seatCount();
    std::vector<Card> unseen = (level_ == BotLevel::Expert) ? unseenCards(v) : std::vector<Card>{};
    std::uniform_real_distribution<double> noise(0.0, 0.05);
    for (auto& c : cands) c.score = evaluate(c.card, c.cap, v, unseen, opponents) + noise(rng);

    const Candidate& best = *std::max_element(cands.begin(), cands.end(),
                                              [](const Candidate& a, const Candidate& b) { return a.score < b.score; });
    return Move{best.card, best.cap};
}
