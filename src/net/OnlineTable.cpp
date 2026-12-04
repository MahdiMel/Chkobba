#include "OnlineTable.h"
#include <algorithm>
#include "../Game.h"
#include "../GameSetup.h"
#include "NetObserver.h"
#include "Protocol.h"

OnlineTable::OnlineTable(Config cfg) : cfg_(std::move(cfg)), createdAt_(std::chrono::steady_clock::now()) {}

OnlineTable::~OnlineTable() { shutdown(); }

bool OnlineTable::addHuman(const std::shared_ptr<Client>& c) {
    std::lock_guard<std::mutex> lk(mu_);
    if (started_ || static_cast<int>(members_.size()) >= cfg_.numPlayers) return false;
    members_.push_back({c, nullptr});
    return true;
}

size_t OnlineTable::humanCount() const {
    std::lock_guard<std::mutex> lk(mu_);
    return members_.size();
}

bool OnlineTable::full() const {
    std::lock_guard<std::mutex> lk(mu_);
    return static_cast<int>(members_.size()) >= cfg_.numPlayers;
}

Client* OnlineTable::host() const {
    std::lock_guard<std::mutex> lk(mu_);
    return members_.empty() ? nullptr : members_.front().client.get();
}

std::vector<OnlineTable::Member> OnlineTable::members() const {
    std::lock_guard<std::mutex> lk(mu_);
    return members_;
}

void OnlineTable::broadcast(const Json& j) const {
    const std::string text = j.dump();
    for (const Member& m : members()) m.client->sendText(text);
}

void OnlineTable::sendRoster() {
    auto ms = members();
    Json names = Json::array();
    for (const Member& m : ms) names.push(m.client->name);
    for (size_t i = 0; i < ms.size(); ++i) {
        Json j = Json::object();
        j.set("t", "table").set("code", cfg_.code).set("players", cfg_.numPlayers).set("target", cfg_.target)
            .set("public", cfg_.isPublic).set("host", i == 0).set("names", names).set("fill", 15);
        ms[i].client->sendJson(j);
    }
}

void OnlineTable::start() {
    std::lock_guard<std::mutex> lk(mu_);
    if (started_ || members_.empty()) return;
    const int n = cfg_.numPlayers;
    // 4 joueurs : les deux premiers humains sont partenaires (sieges 0 et 2, face a face)
    static const int order2[] = {0, 1};
    static const int order4[] = {0, 2, 1, 3};
    const int* order = n == 2 ? order2 : order4;

    players_.assign(n, nullptr);
    for (size_t i = 0; i < members_.size(); ++i) {
        const int seat = order[i];
        auto rp = std::make_shared<RemotePlayer>(members_[i].client->name, seat, members_[i].client, &aborted_);
        members_[i].remote = rp;
        players_[seat] = rp;
    }
    int offset = static_cast<int>(cfg_.code.empty() ? 0 : cfg_.code[0]);
    for (int seat = 0; seat < n; ++seat)
        if (!players_[seat]) players_[seat] = GameSetup::makeBot(seat, cfg_.fillLevel, offset);

    started_ = true;
    thread_ = std::thread(&OnlineTable::run, this);
}

void OnlineTable::run() {
    try {
        NetObserver obs(*this);
        Game game(players_, GameSetup::makeTeams(players_), cfg_.target, obs);
        game.run();
    } catch (const GameAborted&) {
    } catch (...) {
    }
    finished_ = true;
}

bool OnlineTable::anyActiveHuman() const {
    for (const Member& m : members_)
        if (m.remote && m.remote->attached()) return true;
    return false;
}

void OnlineTable::handleCut(Client& c, bool keep) {
    for (const Member& m : members())
        if (m.client.get() == &c && m.remote) { m.remote->submitCut(keep); return; }
}

void OnlineTable::handlePlay(Client& c, const Json& msg) {
    Card card(Suit::Coeur, 1);
    std::vector<Card> take;
    const bool ok = Protocol::cardFromJson(msg.get("card"), card) &&
                    (msg.get("take").type() == Json::Type::Null || Protocol::cardsFromJson(msg.get("take"), take));
    for (const Member& m : members()) {
        if (m.client.get() != &c || !m.remote) continue;
        if (!ok || !m.remote->submitMove(card, take))
            c.sendJson(Json::object().set("t", "error").set("code", "illegal_move"));
        return;
    }
}

void OnlineTable::leave(Client& c) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = std::find_if(members_.begin(), members_.end(), [&](const Member& m) { return m.client.get() == &c; });
    if (it == members_.end()) return;
    if (it->remote) it->remote->detach();  // la partie continue : un bot joue a sa place
    members_.erase(it);
    if (started_ && !anyActiveHuman()) {  // plus aucun humain actif : on arrete la partie
        aborted_ = true;
        for (const Member& m : members_)
            if (m.remote) m.remote->wake();
    }
}

void OnlineTable::chat(Client& c, const std::string& text) {
    int seat = -1;
    for (const Member& m : members())
        if (m.client.get() == &c && m.remote) seat = m.remote->seat();
    broadcast(Json::object().set("t", "chat").set("from", c.name).set("seat", seat).set("text", text));
}

void OnlineTable::shutdown() {
    aborted_ = true;
    {
        std::lock_guard<std::mutex> lk(mu_);
        for (const Member& m : members_)
            if (m.remote) m.remote->wake();
    }
    if (thread_.joinable() && thread_.get_id() != std::this_thread::get_id()) thread_.join();
}
