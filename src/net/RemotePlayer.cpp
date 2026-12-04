#include "RemotePlayer.h"
#include <chrono>
#include "../GameObserver.h"
#include "Protocol.h"

RemotePlayer::RemotePlayer(std::string name, int seat, std::shared_ptr<Client> client,
                           const std::atomic<bool>* tableAborted, int moveSeconds)
    : Player(name, seat), client_(std::move(client)), aborted_(tableAborted), moveSeconds_(moveSeconds),
      fallback_(name, seat, BotLevel::Medium) {}

void RemotePlayer::send(const Json& j) {
    if (!detached_ && client_) client_->sendJson(j);
}

template <class Pred>
bool RemotePlayer::waitFor(std::unique_lock<std::mutex>& lk, int seconds, Pred done) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    while (!done()) {
        if (aborted_ && *aborted_) throw GameAborted{};
        if (std::chrono::steady_clock::now() >= deadline) return false;
        cv_.wait_for(lk, std::chrono::milliseconds(200));
    }
    return true;
}

Move RemotePlayer::chooseMove(const PlayerView& v) {
    if (detached_) return fallback_.chooseMove(v);

    Json opts = Json::array();
    std::vector<Entry> entries;
    for (const Card& c : v.hand) {
        Entry e{c, Rules::captureOptions(c, v.table)};
        Json caps = Json::array();
        for (const auto& o : e.options) caps.push(Protocol::cardsJson(o));
        opts.push(Json::object().set("card", Protocol::cardJson(c)).set("captures", std::move(caps)));
        entries.push_back(std::move(e));
    }
    {
        std::lock_guard<std::mutex> lk(mu_);
        entries_ = std::move(entries);
        move_.reset();
        waiting_ = Wait::Move;
    }
    send(Json::object().set("t", "your_turn").set("options", std::move(opts)).set("timeout", moveSeconds_));

    std::unique_lock<std::mutex> lk(mu_);
    const bool got = waitFor(lk, moveSeconds_, [&] { return move_.has_value() || detached_; });
    waiting_ = Wait::None;
    if (move_) { timeouts_ = 0; return *move_; }
    lk.unlock();

    if (!detached_ && !got) {  // inactif : coup automatique ; apres 2 oublis le bot reprend la place
        send(Json::object().set("t", "timeout"));
        if (++timeouts_ >= 2) {
            send(Json::object().set("t", "afk"));
            detached_ = true;
        }
    }
    return fallback_.chooseMove(v);
}

bool RemotePlayer::keepCutCard(const Card& cut) {
    if (detached_) return fallback_.keepCutCard(cut);
    {
        std::lock_guard<std::mutex> lk(mu_);
        cut_.reset();
        waiting_ = Wait::Cut;
    }
    send(Json::object().set("t", "cut_ask").set("card", Protocol::cardJson(cut)).set("timeout", 20));

    std::unique_lock<std::mutex> lk(mu_);
    waitFor(lk, 20, [&] { return cut_.has_value() || detached_; });
    waiting_ = Wait::None;
    if (cut_) return *cut_;
    return fallback_.keepCutCard(cut);
}

bool RemotePlayer::submitMove(const Card& card, const std::vector<Card>& take) {
    std::lock_guard<std::mutex> lk(mu_);
    if (waiting_ != Wait::Move) return false;
    for (const Entry& e : entries_) {
        if (e.card != card) continue;
        if (e.options.empty()) { move_ = Move{card, {}}; cv_.notify_all(); return true; }
        for (const auto& o : e.options)
            if (Rules::sameCards(o, take)) { move_ = Move{card, o}; cv_.notify_all(); return true; }
        return false;  // prise illegale
    }
    return false;  // carte absente de la main
}

bool RemotePlayer::submitCut(bool keep) {
    std::lock_guard<std::mutex> lk(mu_);
    if (waiting_ != Wait::Cut) return false;
    cut_ = keep;
    cv_.notify_all();
    return true;
}

void RemotePlayer::detach() {
    detached_ = true;
    std::lock_guard<std::mutex> lk(mu_);
    cv_.notify_all();
}

void RemotePlayer::wake() {
    std::lock_guard<std::mutex> lk(mu_);
    cv_.notify_all();
}
