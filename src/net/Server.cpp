#include "Server.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include "../Deck.h"
#include "WebSocket.h"
#include "WsCrypto.h"

namespace {

Json msg(const char* type) { return Json::object().set("t", type); }
Json err(const char* code) { return msg("error").set("code", code); }

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

// Texte saisi par un joueur : sans caracteres de controle, tronque a 'maxChars' caracteres UTF-8.
std::string sanitize(const std::string& in, size_t maxChars) {
    std::string out;
    size_t chars = 0;
    for (size_t i = 0; i < in.size() && chars < maxChars;) {
        unsigned char c = static_cast<unsigned char>(in[i]);
        size_t len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
        if (len == 0 || i + len > in.size()) { ++i; continue; }
        if (c >= 0x20 && c != 0x7F) out.append(in, i, len);
        i += len;
        ++chars;
    }
    return trim(out);
}

const char* mimeOf(const std::string& path) {
    auto ends = [&](const char* e) { size_t n = std::strlen(e); return path.size() >= n && path.compare(path.size() - n, n, e) == 0; };
    if (ends(".html")) return "text/html; charset=utf-8";
    if (ends(".js")) return "application/javascript; charset=utf-8";
    if (ends(".css")) return "text/css; charset=utf-8";
    if (ends(".json") || ends(".webmanifest")) return "application/json; charset=utf-8";
    if (ends(".svg")) return "image/svg+xml";
    if (ends(".png")) return "image/png";
    if (ends(".ico")) return "image/x-icon";
    if (ends(".txt")) return "text/plain; charset=utf-8";
    return "application/octet-stream";
}

std::string httpResponse(int code, const char* status, const char* mime, const std::string& body, bool headOnly) {
    std::ostringstream o;
    o << "HTTP/1.1 " << code << ' ' << status << "\r\nContent-Type: " << mime << "\r\nContent-Length: " << body.size()
      << "\r\nCache-Control: no-cache\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n";
    if (!headOnly) o << body;
    return o.str();
}

bool validTarget(int t) { return t == 11 || t == 21 || t == 31; }
bool validPlayers(int p) { return p == 2 || p == 4; }

}  // namespace

// ---------------------------------------------------------------- boucle principale

bool Server::run() {
    NetInit netInit;
    listen_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_ == kInvalidSocket) return false;
    int yes = 1;
    setsockopt(listen_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof yes);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(opt_.port));
    if (inet_pton(AF_INET, opt_.bind.c_str(), &addr.sin_addr) != 1) return false;
    if (bind(listen_, reinterpret_cast<sockaddr*>(&addr), sizeof addr) != 0 || listen(listen_, 128) != 0) {
        closeSocket(listen_);
        return false;
    }
    setNonBlocking(listen_);
    lastActive_ = std::chrono::steady_clock::now();
    if (opt_.onListening) opt_.onListening();

    while (!stop_) {
        std::vector<PollFd> fds;
        PollFd lp{};
        lp.fd = listen_;
        lp.events = POLLIN;
        fds.push_back(lp);
        // Liste EXACTE des clients interroges : fds[i + 1] <-> polled[i] (les nouveaux clients acceptes
        // plus bas ne sont traites qu'au tour suivant).
        const std::vector<std::shared_ptr<Client>> polled = clients_;
        for (const auto& c : polled) {
            PollFd p{};
            p.fd = c->fd();
            p.events = POLLIN | (c->hasPendingOutput() ? POLLOUT : 0);
            fds.push_back(p);
        }
        pollSockets(fds.data(), static_cast<unsigned>(fds.size()), 50);

        if (fds[0].revents & POLLIN) {
            while (true) {
                socket_t fd = accept(listen_, nullptr, nullptr);
                if (fd == kInvalidSocket) break;
                if (clients_.size() >= 1000) { closeSocket(fd); continue; }
                setNonBlocking(fd);
                int one = 1;
                setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one), sizeof one);
                clients_.push_back(std::make_shared<Client>(fd, nextId_++));
            }
        }

        std::vector<std::shared_ptr<Client>> toDrop;
        for (size_t i = 0; i < polled.size(); ++i) {
            const auto& c = polled[i];
            const short rev = fds[i + 1].revents;
            bool ok = true;
            if (rev & (POLLERR | POLLNVAL)) ok = false;
            if (ok && (rev & (POLLIN | POLLHUP))) ok = c->readData() && processInput(c);
            if (ok) ok = c->flush();
            if (!ok || c->finished()) toDrop.push_back(c);
        }
        for (const auto& c : toDrop) dropClient(c);

        tick();
        broadcastOnline();
    }

    for (auto& kv : tables_) kv.second->shutdown();
    tables_.clear();
    for (auto& c : clients_) c->closeNow();
    clients_.clear();
    closeSocket(listen_);
    return true;
}

void Server::dropClient(const std::shared_ptr<Client>& c) {
    leaveTable(c);
    c->closeNow();
    clients_.erase(std::remove(clients_.begin(), clients_.end(), c), clients_.end());
}

int Server::onlineCount() const {
    int n = 0;
    for (const auto& c : clients_)
        if (!c->name.empty() && c->isOpen()) ++n;
    return n;
}

void Server::broadcastOnline() {
    const int n = onlineCount();
    if (n == lastOnline_) return;
    lastOnline_ = n;
    const std::string text = msg("online").set("n", n).dump();
    for (const auto& c : clients_)
        if (!c->name.empty()) c->sendText(text);
}

void Server::tick() {
    const auto now = std::chrono::steady_clock::now();

    // Mode "application" : on s'arrete tout seul quand la fenetre du jeu est fermee (plus aucun WebSocket ouvert).
    // Delai de grace de 60 s au demarrage pour laisser au navigateur le temps de s'ouvrir.
    if (opt_.autoExitSeconds > 0) {
        int open = 0;
        for (const auto& c : clients_)
            if (c->isWebSocket() && c->isOpen()) ++open;
        if (open > 0) {
            everConnected_ = true;
            lastActive_ = now;
        } else {
            const int limit = everConnected_ ? opt_.autoExitSeconds : std::max(opt_.autoExitSeconds, 60);
            if (now - lastActive_ > std::chrono::seconds(limit)) stop_ = true;
        }
    }
    for (auto& kv : tables_) {
        auto& t = kv.second;
        if (!t->started() && t->config().isPublic && t->humanCount() >= 1 &&
            now - t->createdAt() >= std::chrono::seconds(opt_.quickFillSeconds))
            t->start();  // la partie rapide se complete avec des bots
    }
    for (auto it = tables_.begin(); it != tables_.end();) {
        auto& t = it->second;
        const bool dead = t->finished() || (t->started() && t->aborted()) || (!t->started() && t->humanCount() == 0);
        if (!dead) { ++it; continue; }
        t->shutdown();
        for (const auto& m : t->members())
            if (m.client->table == t) m.client->table.reset();
        it = tables_.erase(it);
    }
}

// ---------------------------------------------------------------- HTTP / WebSocket

bool Server::processInput(const std::shared_ptr<Client>& c) {
    while (true) {
        if (!c->isWebSocket()) {
            const size_t end = c->inbuf.find("\r\n\r\n");
            if (end == std::string::npos) return c->inbuf.size() < 16384;
            const std::string head = c->inbuf.substr(0, end);
            c->inbuf.erase(0, end + 4);
            handleHttp(c, head);
            if (!c->isWebSocket()) return true;  // reponse HTTP envoyee, fermeture apres envoi
            continue;
        }
        WebSocket::Frame f;
        const auto r = WebSocket::decode(c->inbuf, f);
        if (r == WebSocket::DecodeResult::NeedMore) return true;
        if (r == WebSocket::DecodeResult::Error) return false;
        switch (f.opcode) {
            case WebSocket::Close:
                c->sendFrame(WebSocket::Close, "");
                c->closeWhenFlushed();
                return true;
            case WebSocket::Ping: c->sendFrame(WebSocket::Pong, f.payload); break;
            case WebSocket::Pong: break;
            case WebSocket::Text:
            case WebSocket::Continuation:
                c->fragment += f.payload;
                if (c->fragment.size() > 16384) return false;
                if (f.fin) {
                    std::string text;
                    text.swap(c->fragment);
                    if (!handleMessage(c, text)) return false;
                }
                break;
            default: return false;  // binaire non gere
        }
    }
}

void Server::handleHttp(const std::shared_ptr<Client>& c, const std::string& head) {
    std::istringstream in(head);
    std::string line, method, path, version;
    std::getline(in, line);
    std::istringstream rl(line);
    rl >> method >> path >> version;

    std::map<std::string, std::string> h;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const size_t colon = line.find(':');
        if (colon != std::string::npos) h[lower(trim(line.substr(0, colon)))] = trim(line.substr(colon + 1));
    }

    if (method == "GET" && lower(h["upgrade"]) == "websocket" && lower(h["connection"]).find("upgrade") != std::string::npos &&
        !h["sec-websocket-key"].empty()) {
        std::string resp = "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " +
                           WsCrypto::acceptKey(h["sec-websocket-key"]) + "\r\n\r\n";
        c->sendRaw(resp, false);
        c->upgradeToWebSocket();
        return;
    }
    if (method != "GET" && method != "HEAD") {
        c->sendRaw(httpResponse(405, "Method Not Allowed", "text/plain", "405", false), true);
        return;
    }
    serveFile(c, path, method == "HEAD");
}

void Server::serveFile(const std::shared_ptr<Client>& c, std::string path, bool headOnly) {
    const size_t q = path.find_first_of("?#");
    if (q != std::string::npos) path.erase(q);
    if (path == "/healthz") {
        c->sendRaw(httpResponse(200, "OK", "text/plain", "ok", headOnly), true);
        return;
    }
    if (path == "/") path = "/index.html";
    const bool bad = path.empty() || path[0] != '/' || path.find("..") != std::string::npos ||
                     path.find('\\') != std::string::npos || path.find('\0') != std::string::npos;
    std::ifstream f(opt_.webDir + path, std::ios::binary);
    if (bad || !f) {
        c->sendRaw(httpResponse(404, "Not Found", "text/plain", "404 not found", headOnly), true);
        return;
    }
    std::ostringstream body;
    body << f.rdbuf();
    c->sendRaw(httpResponse(200, "OK", mimeOf(path), body.str(), headOnly), true);
}

// ---------------------------------------------------------------- protocole du jeu

bool Server::handleMessage(const std::shared_ptr<Client>& c, const std::string& text) {
    if (!c->allowMessage()) return false;  // flood : on coupe
    if (text.size() > 4096) return true;
    Json m;
    if (!Json::parse(text, m) || !m.isObject()) return true;
    dispatch(c, m);
    return true;
}

std::string Server::newCode() const {
    static const char* letters = "ABCDEFGHJKLMNPQRSTUVWXYZ";
    std::uniform_int_distribution<int> d(0, 23);
    while (true) {
        std::string code;
        for (int i = 0; i < 4; ++i) code += letters[d(Deck::rng())];
        if (!tables_.count(code)) return code;
    }
}

void Server::joinTable(const std::shared_ptr<Client>& c, const std::shared_ptr<OnlineTable>& t) {
    if (!t->addHuman(c)) { c->sendJson(err("table_full")); return; }
    c->table = t;
    t->sendRoster();
    if (t->full()) t->start();
}

void Server::createTable(const std::shared_ptr<Client>& c, int players, int target, bool isPublic, BotLevel level, bool startNow) {
    leaveTable(c);
    if (tables_.size() >= 200) { c->sendJson(err("server_full")); return; }
    OnlineTable::Config cfg;
    cfg.code = newCode();
    cfg.numPlayers = players;
    cfg.target = target;
    cfg.isPublic = isPublic;
    cfg.fillLevel = level;
    auto t = std::make_shared<OnlineTable>(cfg);
    tables_[cfg.code] = t;
    if (startNow) {  // entrainement : pas de salle d'attente
        t->addHuman(c);
        c->table = t;
        t->start();
    } else {
        joinTable(c, t);
    }
}

void Server::leaveTable(const std::shared_ptr<Client>& c) {
    auto t = c->table;
    if (!t) return;
    c->table.reset();
    t->leave(*c);
    if (!t->started()) t->sendRoster();
}

void Server::dispatch(const std::shared_ptr<Client>& c, const Json& m) {
    const std::string t = m.get("t").str();
    if (t == "ping") { c->sendJson(msg("pong")); return; }

    if (t == "hello") {
        std::string name = sanitize(m.get("name").str(), 16);
        if (name.empty()) name = "Guest" + std::to_string(c->id % 1000);
        c->name = name;
        c->sendJson(msg("welcome").set("name", name).set("online", onlineCount()));
        return;
    }
    if (c->name.empty()) { c->sendJson(err("hello_required")); return; }

    const int players = m.get("players").integer(2);
    const int target = m.get("target").integer(21);
    const int level = std::max(1, std::min(4, m.get("level").integer(3)));

    if (t == "practice" || t == "quick" || t == "create") {
        if (!validPlayers(players) || !validTarget(target)) { c->sendJson(err("bad_request")); return; }
        if (t == "practice") {
            createTable(c, players, target, false, static_cast<BotLevel>(level), true);
        } else if (t == "create") {
            createTable(c, players, target, false, static_cast<BotLevel>(level), false);
        } else {  // partie rapide : on rejoint une table publique compatible, sinon on en ouvre une
            leaveTable(c);
            for (auto& kv : tables_) {
                const auto& tb = kv.second;
                if (tb->config().isPublic && !tb->started() && !tb->full() && tb->config().numPlayers == players &&
                    tb->config().target == target) {
                    joinTable(c, tb);
                    return;
                }
            }
            createTable(c, players, target, true, BotLevel::Hard, false);
        }
        return;
    }
    if (t == "join") {
        std::string code = m.get("code").str();
        for (char& ch : code) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        auto it = tables_.find(code);
        if (it == tables_.end() || it->second->config().isPublic) { c->sendJson(err("table_not_found")); return; }
        if (it->second->started()) { c->sendJson(err("table_started")); return; }
        leaveTable(c);
        joinTable(c, it->second);
        return;
    }
    if (t == "leave") { leaveTable(c); return; }

    auto tb = c->table;
    if (!tb) return;
    if (t == "start") {
        if (!tb->started() && tb->host() == c.get()) tb->start();
    } else if (t == "cut") {
        tb->handleCut(*c, m.get("keep").boolean());
    } else if (t == "play") {
        tb->handlePlay(*c, m);
    } else if (t == "chat") {
        const std::string text = sanitize(m.get("text").str(), 140);
        if (!text.empty()) tb->chat(*c, text);
    }
}
