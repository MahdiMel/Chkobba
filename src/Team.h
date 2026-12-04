#pragma once
#include <iosfwd>
#include <string>
#include <vector>
#include "Card.h"

// Une equipe : 1 joueur (partie a 2) ou 2 partenaires assis face a face (partie a 4).
class Team {
public:
    Team(std::string name, std::vector<int> seats);

    // Constructeur par copie EXPLICITE : copie profonde de la pile capturee, des chkobbas et du score.
    Team(const Team& other);
    Team& operator=(const Team& other);

    const std::string& name() const { return name_; }
    bool hasSeat(int seat) const;
    size_t seatCount() const { return seats_.size(); }

    void capture(const Card& c) { pile_.push_back(c); }
    void capture(const std::vector<Card>& cs) { pile_.insert(pile_.end(), cs.begin(), cs.end()); }
    void addChkobba() { ++chkobbas_; }
    void resetRound() { pile_.clear(); chkobbas_ = 0; }

    const std::vector<Card>& pile() const { return pile_; }
    int chkobbas() const { return chkobbas_; }
    int countCards() const { return static_cast<int>(pile_.size()); }
    int countDiamonds() const;
    int countSevens() const;
    int countSixes() const;
    bool hasHayya() const;

    int score() const { return score_; }
    void addScore(int pts) { score_ += pts; }

private:
    std::string name_;
    std::vector<int> seats_;
    std::vector<Card> pile_;
    int chkobbas_ = 0;
    int score_ = 0;
};

// Affichage lisible : Team{Ali + Mongi | score=7 cartes=12 chkobbas=1}
std::ostream& operator<<(std::ostream& os, const Team& t);
