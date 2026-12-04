#pragma once
#include <vector>
#include "Card.h"

// Les cartes posees face visible au milieu.
class Table {
public:
    void add(const Card& c) { cards_.push_back(c); }
    void remove(const std::vector<Card>& taken);
    void clear() { cards_.clear(); }

    bool empty() const { return cards_.empty(); }
    size_t size() const { return cards_.size(); }
    const std::vector<Card>& cards() const { return cards_; }
    int sum() const;

private:
    std::vector<Card> cards_;
};
