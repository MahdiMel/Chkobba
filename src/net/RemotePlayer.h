#pragma once
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include "../BotPlayer.h"
#include "../Player.h"
#include "../Rules.h"
#include "Client.h"

// Un humain connecte par WebSocket. C'est un Player comme un autre : chooseMove() BLOQUE
// (dans le thread de sa table) jusqu'a ce que le client envoie son coup.
// Si le client se deconnecte, quitte la table, ou reste inactif : un bot (Moyen) joue a sa place.
class RemotePlayer : public Player {
public:
    RemotePlayer(std::string name, int seat, std::shared_ptr<Client> client, const std::atomic<bool>* tableAborted,
                 int moveSeconds = 60);

    Move chooseMove(const PlayerView& view) override;
    bool keepCutCard(const Card& cut) override;
    bool isHuman() const override { return true; }

    // Appeles depuis le thread reseau principal :
    bool submitMove(const Card& card, const std::vector<Card>& take);
    bool submitCut(bool keep);
    void detach();   // le client est parti : un bot prend le relais
    void wake();     // reveille l'attente (arret de la table)
    bool attached() const { return !detached_; }
    int moveSeconds() const { return moveSeconds_; }
    void send(const Json& j);  // no-op si detache

private:
    struct Entry { Card card; std::vector<std::vector<Card>> options; };
    enum class Wait { None, Move, Cut };

    template <class Pred>
    bool waitFor(std::unique_lock<std::mutex>& lk, int seconds, Pred done);

    std::shared_ptr<Client> client_;
    const std::atomic<bool>* aborted_;
    int moveSeconds_;
    BotPlayer fallback_;

    std::mutex mu_;
    std::condition_variable cv_;
    Wait waiting_ = Wait::None;
    std::vector<Entry> entries_;
    std::optional<Move> move_;
    std::optional<bool> cut_;
    std::atomic<bool> detached_{false};
    int timeouts_ = 0;
};
