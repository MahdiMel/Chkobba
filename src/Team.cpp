#include "Team.h"
#include <algorithm>
#include <ostream>

Team::Team(std::string name, std::vector<int> seats) : name_(std::move(name)), seats_(std::move(seats)) {}

Team::Team(const Team& other)
    : name_(other.name_), seats_(other.seats_), pile_(other.pile_), chkobbas_(other.chkobbas_), score_(other.score_) {}

Team& Team::operator=(const Team& other) {
    if (this != &other) {
        name_ = other.name_;
        seats_ = other.seats_;
        pile_ = other.pile_;
        chkobbas_ = other.chkobbas_;
        score_ = other.score_;
    }
    return *this;
}

std::ostream& operator<<(std::ostream& os, const Team& t) {
    return os << "Team{" << t.name() << " | score=" << t.score() << " cartes=" << t.countCards()
              << " chkobbas=" << t.chkobbas() << "}";
}

bool Team::hasSeat(int seat) const {
    return std::find(seats_.begin(), seats_.end(), seat) != seats_.end();
}

int Team::countDiamonds() const {
    return static_cast<int>(std::count_if(pile_.begin(), pile_.end(), [](const Card& c) { return c.isDiamond(); }));
}
int Team::countSevens() const {
    return static_cast<int>(std::count_if(pile_.begin(), pile_.end(), [](const Card& c) { return c.isSeven(); }));
}
int Team::countSixes() const {
    return static_cast<int>(std::count_if(pile_.begin(), pile_.end(), [](const Card& c) { return c.isSix(); }));
}
bool Team::hasHayya() const {
    return std::any_of(pile_.begin(), pile_.end(), [](const Card& c) { return c.isHayya(); });
}
