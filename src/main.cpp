#include <cstdlib>
#include <cstring>
#include <iostream>
#include "Console.h"
#include "Deck.h"
#include "ConsoleObserver.h"
#include "Game.h"
#include "GameSetup.h"
#include "Lang.h"
#include "Lobby.h"
#include "Stats.h"

// Options :  --no-color   --lang en|fr   --demo [--players 2|4] [--level 1-4] [--seed N] [--fast]
int main(int argc, char** argv) {
    bool color = true, demo = false, fast = false;
    int players = 2, level = 2;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--no-color") color = false;
        else if (a == "--demo") demo = true;
        else if (a == "--fast") fast = true;
        else if (a == "--players" && i + 1 < argc) players = std::atoi(argv[++i]) == 4 ? 4 : 2;
        else if (a == "--level" && i + 1 < argc) level = std::max(1, std::min(4, std::atoi(argv[++i])));
        else if (a == "--seed" && i + 1 < argc) Deck::seed(static_cast<unsigned>(std::atoi(argv[++i])));
        else if (a == "--lang" && i + 1 < argc) Lang::set(std::string(argv[++i]) == "en" ? Language::English : Language::Francais);
    }

    Console ui(color);
    if (fast || demo) ui.setDelay(0);
    Stats stats;
    stats.load();

    try {
        if (demo) {
            std::vector<PlayerPtr> ps;
            for (int seat = 0; seat < players; ++seat)  // sieges pairs = Expert, impairs = niveau choisi
                ps.push_back(GameSetup::makeBot(seat, seat % 2 == 0 ? BotLevel::Expert : static_cast<BotLevel>(level)));
            ConsoleObserver obs(ui, false);
            Game(ps, GameSetup::makeTeams(ps), 21, obs).run();
        } else {
            Lobby(ui, stats).run();
        }
    } catch (const QuitRequested&) {
        ui.println();
        ui.println(tr(Text::Bye));
    }
    return 0;
}
