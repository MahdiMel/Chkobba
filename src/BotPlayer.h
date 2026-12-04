#pragma once
#include "Player.h"

enum class BotLevel { Easy = 1, Medium = 2, Hard = 3, Expert = 4 };

// Ordinateur a 4 niveaux :
//  Easy   : coup legal au hasard
//  Medium : glouton (maximise la valeur des cartes capturees)
//  Hard   : + evite de laisser le 7ayya / les 7 et anticipe grossierement la chkobba adverse
//  Expert : + comptage de cartes (probabilite que l'adversaire fasse chkobba)
class BotPlayer : public Player {
public:
    BotPlayer(std::string name, int seat, BotLevel level) : Player(std::move(name), seat), level_(level) {}

    Move chooseMove(const PlayerView& view) override;
    bool keepCutCard(const Card& cut) override;

private:
    double evaluate(const Card& played, const std::vector<Card>& cap, const PlayerView& v,
                    const std::vector<Card>& unseen, size_t opponents) const;
    double sweepRisk(const std::vector<Card>& tableAfter, const std::vector<Card>& unseen,
                     size_t opponents) const;
    std::vector<Card> unseenCards(const PlayerView& v) const;

    BotLevel level_;
};
