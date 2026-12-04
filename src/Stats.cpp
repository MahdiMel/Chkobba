#include "Stats.h"
#include <fstream>

void Stats::load() {
    std::ifstream f(path_);
    if (!f) return;
    f >> games_ >> wins_ >> chkobbas_ >> points_;
}

void Stats::save() const {
    std::ofstream f(path_);
    if (f) f << games_ << ' ' << wins_ << ' ' << chkobbas_ << ' ' << points_ << '\n';
}

void Stats::record(bool won, int chkobbas, int points) {
    ++games_;
    if (won) ++wins_;
    chkobbas_ += chkobbas;
    points_ += points;
}
