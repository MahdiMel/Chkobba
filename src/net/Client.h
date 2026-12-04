#pragma once
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include "Json.h"
#include "Sock.h"

class OnlineTable;

// Une connexion (HTTP puis WebSocket) + la session du joueur.
// - methodes d'envoi : thread-safe (appelees depuis les threads de tables)
// - le reste : uniquement depuis le thread principal du serveur
class Client {
public:
    Client(socket_t fd, int id);
    ~Client();
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;

    // ---- thread-safe ----
    void sendJson(const Json& j) { sendText(j.dump()); }
    void sendText(const std::string& s);
    void sendFrame(int opcode, const std::string& payload);
    void sendRaw(const std::string& bytes, bool closeAfter);
    void closeWhenFlushed();
    bool isOpen() const { return open_; }
    bool isWebSocket() const { return ws_; }

    // ---- thread principal ----
    socket_t fd() const { return fd_; }
    bool readData();   // false => connexion a abandonner
    bool flush();      // false => connexion a abandonner
    bool hasPendingOutput() const;
    bool finished() const;  // ferme apres envoi complet
    void upgradeToWebSocket() { ws_ = true; }
    void closeNow();        // ferme la socket immediatement
    bool allowMessage();    // limiteur de debit

    int id;
    std::string name;                     // vide tant que "hello" n'est pas recu
    std::shared_ptr<OnlineTable> table;   // table courante (ou null)
    std::string inbuf;
    std::string fragment;                 // message WebSocket fragmente en cours

private:
    socket_t fd_;
    std::atomic<bool> open_{true};
    std::atomic<bool> ws_{false};
    mutable std::mutex outMu_;
    std::string out_;
    bool closeAfterFlush_ = false;
    long long windowStart_ = 0;
    int windowCount_ = 0;
};
