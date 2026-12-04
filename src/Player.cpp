#include "Player.h"
#include <algorithm>

bool Player::removeFromHand(const Card& c) {
    auto it = std::find(hand_.begin(), hand_.end(), c);
    if (it == hand_.end()) return false;
    hand_.erase(it);
    return true;
}
