#include "Rules.h"
#include <algorithm>

std::vector<std::vector<Card>> Rules::captureOptions(const Card& played, const Table& table) {
    std::vector<std::vector<Card>> options;
    const auto& cards = table.cards();

    for (const Card& c : cards)
        if (c.value() == played.value()) options.push_back({c});
    if (!options.empty()) return options;  // prise simple obligatoire

    const size_t n = std::min<size_t>(cards.size(), 20);
    for (unsigned mask = 1; mask < (1u << n); ++mask) {
        int sum = 0;
        for (size_t i = 0; i < n; ++i)
            if (mask & (1u << i)) sum += cards[i].value();
        if (sum != played.value()) continue;
        std::vector<Card> group;
        for (size_t i = 0; i < n; ++i)
            if (mask & (1u << i)) group.push_back(cards[i]);
        options.push_back(std::move(group));
    }
    return options;
}

bool Rules::isVoidDeal(const Table& table) {
    int count[11] = {0};
    for (const Card& c : table.cards())
        if (++count[c.rank()] >= 3) return true;
    return false;
}

bool Rules::sameCards(const std::vector<Card>& a, const std::vector<Card>& b) {
    if (a.size() != b.size()) return false;
    std::vector<Card> rest = b;
    for (const Card& c : a) {
        auto it = std::find(rest.begin(), rest.end(), c);
        if (it == rest.end()) return false;
        rest.erase(it);
    }
    return true;
}
