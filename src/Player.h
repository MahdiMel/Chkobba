#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Card.h"
#include "Move.h"
#include "Table.h"
#include "Team.h"

// Ce qu'un joueur a le droit de voir pour decider de son coup.
struct PlayerView {
    const Table& table;
    const std::vector<Card>& hand;
    const std::vector<Team>& teams;  // les piles capturees sont publiques (comptage de cartes)
    int seat;
    int teamIndex;
    int deckRemaining;
    bool lastCardOfRound;  // pas de chkobba possible avec cette carte
};

// Classe de base abstraite : humain, bot, et plus tard joueur reseau (RemotePlayer).
class Player {
public:
    Player(std::string name, int seat) : name_(std::move(name)), seat_(seat) {}
    virtual ~Player() = default;

    virtual Move chooseMove(const PlayerView& view) = 0;
    // Le joueur qui coupe : true = garder la carte tiree en main, false = la poser sur la table.
    virtual bool keepCutCard(const Card& cut) = 0;
    virtual bool isHuman() const { return false; }

    const std::string& name() const { return name_; }
    int seat() const { return seat_; }

    void giveCard(const Card& c) { hand_.push_back(c); }
    void clearHand() { hand_.clear(); }
    bool removeFromHand(const Card& c);
    const std::vector<Card>& hand() const { return hand_; }
    bool handEmpty() const { return hand_.empty(); }

private:
    std::string name_;
    int seat_;
    std::vector<Card> hand_;
};

using PlayerPtr = std::shared_ptr<Player>;
