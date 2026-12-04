#pragma once
#include <vector>
#include "BotPlayer.h"
#include "Player.h"
#include "Team.h"

// Fabrique les equipes et les bots (partagee par la console et le serveur en ligne).
class GameSetup {
public:
    // 2 joueurs : une equipe par joueur. 4 joueurs : sieges 0+2 contre 1+3 (partenaires face a face).
    static std::vector<Team> makeTeams(const std::vector<PlayerPtr>& players);
    static std::string botName(int index);
    static PlayerPtr makeBot(int seat, BotLevel level, int nameOffset = 0);
};
