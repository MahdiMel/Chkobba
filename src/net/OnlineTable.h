#pragma once
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "../BotPlayer.h"
#include "Client.h"
#include "RemotePlayer.h"

// Une table en ligne : phase d'attente (joueurs qui rejoignent) puis partie.
// La partie tourne dans SON thread avec les memes classes Game/Round que la version console.
class OnlineTable {
public:
    struct Config {
        std::string code;
        int numPlayers = 2;   // 2 ou 4
        int target = 21;      // 11, 21 ou 31
        bool isPublic = false;  // true : partie rapide (matchmaking)
        BotLevel fillLevel = BotLevel::Hard;  // niveau des bots qui completent la table
    };
    struct Member {
        std::shared_ptr<Client> client;
        std::shared_ptr<RemotePlayer> remote;  // non nul une fois la partie lancee
    };

    explicit OnlineTable(Config cfg);
    ~OnlineTable();
    OnlineTable(const OnlineTable&) = delete;
    OnlineTable& operator=(const OnlineTable&) = delete;

    const Config& config() const { return cfg_; }
    const std::string& code() const { return cfg_.code; }
    bool started() const { return started_; }
    bool finished() const { return finished_; }
    bool aborted() const { return aborted_; }
    std::chrono::steady_clock::time_point createdAt() const { return createdAt_; }

    // ---- salle d'attente (thread principal) ----
    bool addHuman(const std::shared_ptr<Client>& c);
    size_t humanCount() const;
    bool full() const;
    Client* host() const;
    void sendRoster();
    void start();  // complete avec des bots et lance le thread de partie

    // ---- pendant la partie (thread principal) ----
    void handleCut(Client& c, bool keep);
    void handlePlay(Client& c, const Json& msg);
    void leave(Client& c);  // attente : retire ; partie : un bot prend la place
    void chat(Client& c, const std::string& text);

    // ---- thread-safe ----
    void broadcast(const Json& j) const;
    std::vector<Member> members() const;
    void shutdown();  // arrete la partie et attend la fin du thread

private:
    void run();
    bool anyActiveHuman() const;

    Config cfg_;
    mutable std::mutex mu_;
    std::vector<Member> members_;
    std::vector<PlayerPtr> players_;
    std::thread thread_;
    std::atomic<bool> started_{false}, finished_{false}, aborted_{false};
    std::chrono::steady_clock::time_point createdAt_;
};
