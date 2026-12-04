#include "ProfileManager.h"
#include <fstream>
#include <iostream>
#include <sstream>

namespace {
std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    std::istringstream in(line);
    while (std::getline(in, cur, '\t')) out.push_back(cur);
    if (!line.empty() && line.back() == '\t') out.emplace_back();
    return out;
}
}  // namespace

ProfileManager::ProfileManager(std::string path) : path_(std::move(path)) { load(); }

int ProfileManager::indexOf(const std::string& name) const {
    const std::string key = lowerAscii(trim(name));
    for (size_t i = 0; i < profiles_.size(); ++i)
        if (lowerAscii(profiles_[i].name()) == key) return static_cast<int>(i);
    return -1;
}

// ------------------------------------------------------------------ persistance

bool ProfileManager::load() {
    profiles_.clear();
    std::ifstream f(path_);
    if (!f) return false;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        const auto fields = splitTabs(line);
        if (fields.size() != 7) continue;  // ligne corrompue : ignoree
        try {
            const std::string name = trim(fields[0]);
            std::string nick = trim(fields[1]);
            if (name.empty() || !PlayerProfile::isValidText(name) || !PlayerProfile::isValidText(nick)) continue;
            if (nick.empty()) nick = name;
            if (indexOf(name) >= 0) continue;  // doublon : on garde le premier
            profiles_.emplace_back(name, nick, std::stoi(fields[2]), std::stoi(fields[3]), std::stoi(fields[4]),
                                   std::stoi(fields[5]), std::stoi(fields[6]));
        } catch (...) {
            continue;  // nombre illisible ou trop grand : ligne ignoree
        }
    }
    return true;
}

bool ProfileManager::save() const {
    std::ofstream f(path_, std::ios::trunc);
    if (!f) return false;
    f << "# chkobba profiles v1 : nom<TAB>pseudo<TAB>niveau<TAB>parties<TAB>victoires<TAB>chkobbas<TAB>points\n";
    for (const PlayerProfile& p : profiles_)
        f << p.name() << '\t' << p.nickname() << '\t' << p.preferredLevel() << '\t' << p.gamesPlayed() << '\t' << p.wins()
          << '\t' << p.chkobbas() << '\t' << p.points() << '\n';
    f.flush();
    return f.good();
}

// ------------------------------------------------------------------ CRUD

bool ProfileManager::addProfile(const std::string& name, const std::string& nickname, int preferredLevel) {
    const std::string n = trim(name);
    std::string nick = trim(nickname);
    if (n.empty() || !PlayerProfile::isValidText(n) || !PlayerProfile::isValidText(nick)) return false;
    if (preferredLevel < PlayerProfile::kMinLevel || preferredLevel > PlayerProfile::kMaxLevel) return false;
    if (indexOf(n) >= 0) return false;  // le nom est unique
    if (nick.empty()) nick = n;
    profiles_.emplace_back(n, nick, preferredLevel);
    persist();
    return true;
}

void ProfileManager::listProfiles(std::ostream& out, const std::string& activeName) const {
    const int active = activeName.empty() ? -1 : indexOf(activeName);
    for (size_t i = 0; i < profiles_.size(); ++i)
        out << (static_cast<int>(i) == active ? " * " : "   ") << (i + 1) << ". " << profiles_[i] << '\n';
}

void ProfileManager::listProfiles() const { listProfiles(std::cout); }

PlayerProfile* ProfileManager::findProfile(const std::string& name) {
    const int i = indexOf(name);
    return i < 0 ? nullptr : &profiles_[static_cast<size_t>(i)];
}

const PlayerProfile* ProfileManager::findProfile(const std::string& name) const {
    const int i = indexOf(name);
    return i < 0 ? nullptr : &profiles_[static_cast<size_t>(i)];
}

bool ProfileManager::updateProfile(const std::string& name, const std::string& newNickname, int newPreferredLevel) {
    PlayerProfile* p = findProfile(name);
    if (!p) return false;
    const std::string nick = trim(newNickname);
    // On valide TOUT avant de modifier quoi que ce soit : pas de mise a jour a moitie appliquee.
    if (!nick.empty() && !PlayerProfile::isValidText(nick)) return false;
    if (newPreferredLevel != 0 &&
        (newPreferredLevel < PlayerProfile::kMinLevel || newPreferredLevel > PlayerProfile::kMaxLevel))
        return false;
    if (!nick.empty()) p->setNickname(nick);
    if (newPreferredLevel != 0) p->setPreferredLevel(newPreferredLevel);
    persist();
    return true;
}

bool ProfileManager::deleteProfile(const std::string& name) {
    const int i = indexOf(name);
    if (i < 0) return false;
    profiles_.erase(profiles_.begin() + i);
    persist();
    return true;
}

bool ProfileManager::recordGame(const std::string& name, bool won, int chkobbas, int points) {
    PlayerProfile* p = findProfile(name);
    if (!p) return false;
    p->recordGame(won, chkobbas, points);
    persist();
    return true;
}
