#include "GameSetup.h"

std::string GameSetup::botName(int index) {
    static const char* kNames[] = {"Hamma", "Slouma", "Mongi", "Chedly", "Ons", "Jed", "Fedi", "Rim"};
    return kNames[((index % 8) + 8) % 8];
}

PlayerPtr GameSetup::makeBot(int seat, BotLevel level, int nameOffset) {
    return std::make_shared<BotPlayer>(botName(seat + nameOffset), seat, level);
}

std::vector<Team> GameSetup::makeTeams(const std::vector<PlayerPtr>& p) {
    std::vector<Team> teams;
    if (p.size() == 2) {
        teams.emplace_back(p[0]->name(), std::vector<int>{0});
        teams.emplace_back(p[1]->name(), std::vector<int>{1});
    } else {
        teams.emplace_back(p[0]->name() + " + " + p[2]->name(), std::vector<int>{0, 2});
        teams.emplace_back(p[1]->name() + " + " + p[3]->name(), std::vector<int>{1, 3});
    }
    return teams;
}
