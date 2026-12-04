#pragma once
#include "Console.h"
#include "Player.h"

class HumanPlayer : public Player {
public:
    HumanPlayer(std::string name, int seat, Console& ui) : Player(std::move(name), seat), ui_(ui) {}

    Move chooseMove(const PlayerView& view) override;
    bool keepCutCard(const Card& cut) override;
    bool isHuman() const override { return true; }

private:
    Console& ui_;
};
