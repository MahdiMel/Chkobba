#include "Table.h"
#include <algorithm>

void Table::remove(const std::vector<Card>& taken) {
    for (const Card& c : taken) {
        auto it = std::find(cards_.begin(), cards_.end(), c);
        if (it != cards_.end()) cards_.erase(it);
    }
}

int Table::sum() const {
    int s = 0;
    for (const Card& c : cards_) s += c.value();
    return s;
}
