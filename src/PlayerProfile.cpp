#include "PlayerProfile.h"
#include <algorithm>
#include <ostream>

PlayerProfile::PlayerProfile(std::string name, std::string nickname, int preferredLevel, int gamesPlayed, int wins,
                             int chkobbas, int points)
    : name_(std::move(name)),
      nickname_(std::move(nickname)),
      preferredLevel_((preferredLevel >= kMinLevel && preferredLevel <= kMaxLevel) ? preferredLevel : 2),
      gamesPlayed_(std::max(0, gamesPlayed)),
      wins_(std::max(0, wins)),
      chkobbas_(std::max(0, chkobbas)),
      points_(std::max(0, points)) {}

PlayerProfile::PlayerProfile(const PlayerProfile& other)
    : name_(other.name_),
      nickname_(other.nickname_),
      preferredLevel_(other.preferredLevel_),
      gamesPlayed_(other.gamesPlayed_),
      wins_(other.wins_),
      chkobbas_(other.chkobbas_),
      points_(other.points_) {}

PlayerProfile& PlayerProfile::operator=(const PlayerProfile& other) {
    if (this != &other) {
        name_ = other.name_;
        nickname_ = other.nickname_;
        preferredLevel_ = other.preferredLevel_;
        gamesPlayed_ = other.gamesPlayed_;
        wins_ = other.wins_;
        chkobbas_ = other.chkobbas_;
        points_ = other.points_;
    }
    return *this;
}

PlayerProfile::~PlayerProfile() {}  // aucune ressource a liberer (std::string gere sa memoire) : destructeur explicite par conformite

bool PlayerProfile::isValidText(const std::string& text) {
    if (text.size() > kMaxTextBytes) return false;
    for (unsigned char c : text)
        if (c < 0x20 || c == 0x7F) return false;
    return true;
}

bool PlayerProfile::setNickname(const std::string& nickname) {
    if (nickname.empty() || !isValidText(nickname)) return false;
    nickname_ = nickname;
    return true;
}

bool PlayerProfile::setPreferredLevel(int level) {
    if (level < kMinLevel || level > kMaxLevel) return false;
    preferredLevel_ = level;
    return true;
}

void PlayerProfile::recordGame(bool won, int chkobbas, int points) {
    ++gamesPlayed_;
    if (won) ++wins_;
    chkobbas_ += std::max(0, chkobbas);
    points_ += std::max(0, points);
}

bool PlayerProfile::operator==(const PlayerProfile& o) const {
    return name_ == o.name_ && nickname_ == o.nickname_ && preferredLevel_ == o.preferredLevel_ &&
           gamesPlayed_ == o.gamesPlayed_ && wins_ == o.wins_ && chkobbas_ == o.chkobbas_ && points_ == o.points_;
}

std::ostream& operator<<(std::ostream& os, const PlayerProfile& p) {
    return os << p.name() << " (" << p.nickname() << ") | level " << p.preferredLevel() << " | games " << p.gamesPlayed()
              << " | wins " << p.wins() << " | chkobbas " << p.chkobbas() << " | points " << p.points();
}
