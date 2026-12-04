#pragma once
#include <atomic>
#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "Client.h"
#include "Json.h"
#include "OnlineTable.h"

// Serveur : sert la page web (HTTP) et gere les joueurs (WebSocket) dans UNE boucle poll().
// Les parties, elles, tournent chacune dans leur thread (OnlineTable).
class Server {
public:
    struct Options {
        std::string bind = "0.0.0.0";
        int port = 8080;
        std::string webDir = "web";
        int quickFillSeconds = 15;  // partie rapide : apres ce delai, des bots completent la table
        int autoExitSeconds = 0;            // >0 : le serveur s'arrete quand plus aucun joueur n'est connecte depuis N s
        std::function<void()> onListening;  // appelee quand le port est ouvert
    };

    explicit Server(Options opt) : opt_(std::move(opt)) {}
    bool run();                 // false si le port est inutilisable
    void stop() { stop_ = true; }

private:
    bool processInput(const std::shared_ptr<Client>& c);
    void handleHttp(const std::shared_ptr<Client>& c, const std::string& head);
    void serveFile(const std::shared_ptr<Client>& c, std::string path, bool headOnly);
    bool handleMessage(const std::shared_ptr<Client>& c, const std::string& text);
    void dispatch(const std::shared_ptr<Client>& c, const Json& m);

    void createTable(const std::shared_ptr<Client>& c, int players, int target, bool isPublic, BotLevel level, bool startNow);
    void joinTable(const std::shared_ptr<Client>& c, const std::shared_ptr<OnlineTable>& t);
    void leaveTable(const std::shared_ptr<Client>& c);
    std::string newCode() const;
    void tick();
    void dropClient(const std::shared_ptr<Client>& c);
    void broadcastOnline();
    int onlineCount() const;

    Options opt_;
    std::atomic<bool> stop_{false};
    socket_t listen_ = kInvalidSocket;
    int nextId_ = 1;
    int lastOnline_ = -1;
    bool everConnected_ = false;
    std::chrono::steady_clock::time_point lastActive_;
    std::vector<std::shared_ptr<Client>> clients_;
    std::map<std::string, std::shared_ptr<OnlineTable>> tables_;
};
