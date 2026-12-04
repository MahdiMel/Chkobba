#include "Scoring.h"

std::array<RoundScore, 2> Scoring::compute(const Team& a, const Team& b) {
    std::array<RoundScore, 2> r;

    if (a.countCards() > b.countCards()) r[0].karta = 1;
    else if (b.countCards() > a.countCards()) r[1].karta = 1;

    if (a.countDiamonds() > b.countDiamonds()) r[0].dineri = 1;
    else if (b.countDiamonds() > a.countDiamonds()) r[1].dineri = 1;

    if (a.countSevens() != b.countSevens()) {
        (a.countSevens() > b.countSevens() ? r[0] : r[1]).bermila = 1;
    } else if (a.countSixes() != b.countSixes()) {
        (a.countSixes() > b.countSixes() ? r[0] : r[1]).bermila = 1;
    }

    if (a.hasHayya()) r[0].hayya = 1;
    if (b.hasHayya()) r[1].hayya = 1;

    r[0].chkobba = a.chkobbas();
    r[1].chkobba = b.chkobbas();
    return r;
}
