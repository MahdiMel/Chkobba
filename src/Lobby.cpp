#include "Lobby.h"
#include <iostream>
#include "BotPlayer.h"
#include "ConsoleObserver.h"
#include "Game.h"
#include "GameSetup.h"
#include "HumanPlayer.h"
#include "Lang.h"

Lobby::Lobby(Console& ui, Stats& stats, const std::string& profilesPath)
    : ui_(ui), stats_(stats), profiles_(profilesPath) {}

std::string Lobby::activeLine() const {
    const PlayerProfile* p = profiles_.findProfile(activeProfile_);
    return tr(Text::ProfActiveLabel) + ": " + (p ? p->name() + " (" + p->nickname() + ")" : tr(Text::ProfNoActive));
}

void Lobby::warnIfNotSaved() const {
    if (!profiles_.lastSaveOk()) ui_.println(ui_.paint(tr(Text::ProfSaveFail), "33"));
}

void Lobby::run() {
    while (true) {
        ui_.title(tr(Text::Title));
        ui_.println(tr(Text::QuitHint));
        ui_.println(activeLine());
        ui_.println("  1) " + tr(Text::MenuPlay));
        ui_.println("  2) " + tr(Text::MenuRules));
        ui_.println("  3) " + tr(Text::MenuStats));
        ui_.println("  4) " + tr(Text::MenuLanguage));
        ui_.println("  5) " + tr(Text::MenuProfiles));
        ui_.println("  0) " + tr(Text::MenuQuit));
        switch (ui_.readInt(tr(Text::YourChoice), 0, 5)) {
            case 1: play(); break;
            case 2: showRules(); break;
            case 3: showStats(); break;
            case 4: switchLanguage(); break;
            case 5: manageProfiles(); break;
            case 0: ui_.println(tr(Text::Bye)); return;
        }
    }
}

void Lobby::play() {
    // Profil actif : son pseudo est utilise en jeu et son niveau prefere est propose par defaut.
    const PlayerProfile* prof = profiles_.findProfile(activeProfile_);
    std::string name;
    if (prof) {
        name = prof->nickname();
    } else {
        if (name_.empty()) {
            name_ = ui_.readLine(tr(Text::AskName) + " > ");
            if (name_.empty() || name_ == "q") name_ = tr(Text::Guest);
        }
        name = name_;
    }

    const int numPlayers = ui_.readInt(tr(Text::AskPlayers), 1, 2) * 2;  // 1 -> 2 joueurs, 2 -> 4 joueurs
    static const int kTargets[] = {11, 21, 31};
    const int target = kTargets[ui_.readInt(tr(Text::AskTarget), 1, 3) - 1];
    const int levelChoice = prof ? ui_.readIntOr(tr(Text::AskLevel), 1, 4, prof->preferredLevel())
                                 : ui_.readInt(tr(Text::AskLevel), 1, 4);
    const auto level = static_cast<BotLevel>(levelChoice);
    const std::string profileName = prof ? prof->name() : std::string();  // copie : 'prof' ne sert plus apres

    try {
        std::vector<PlayerPtr> players;
        players.push_back(std::make_shared<HumanPlayer>(name, 0, ui_));
        for (int seat = 1; seat < numPlayers; ++seat) players.push_back(GameSetup::makeBot(seat, level));
        ConsoleObserver obs(ui_, true);
        Game game(players, GameSetup::makeTeams(players), target, obs);
        int winner = game.run();
        stats_.record(winner == 0, game.teamChkobbas(0), game.teamPoints(0));
        stats_.save();
        if (!profileName.empty() &&
            profiles_.recordGame(profileName, winner == 0, game.teamChkobbas(0), game.teamPoints(0))) {
            ui_.println(tr(Text::ProfStatsUpdated));
            if (const PlayerProfile* p = profiles_.findProfile(profileName)) std::cout << "   " << *p << '\n';
            warnIfNotSaved();
        }
    } catch (const QuitRequested&) {
        ui_.println();  // retour au menu
    }
}

void Lobby::showRules() const {
    ui_.println(Lang::rulesText());
    ui_.pause();
}

void Lobby::showStats() const {
    ui_.title(tr(Text::StatsTitle));
    ui_.println("  " + tr(Text::StatsGames) + ": " + std::to_string(stats_.games()));
    ui_.println("  " + tr(Text::StatsWins) + ": " + std::to_string(stats_.wins()));
    ui_.println("  " + tr(Text::StatsLosses) + ": " + std::to_string(stats_.losses()));
    ui_.println("  " + tr(Text::StatsChkobbas) + ": " + std::to_string(stats_.chkobbas()));
    ui_.println("  " + tr(Text::StatsPoints) + ": " + std::to_string(stats_.points()));
    ui_.pause();
}

void Lobby::switchLanguage() const {
    Lang::set(Lang::get() == Language::Francais ? Language::English : Language::Francais);
}

// =====================================================================================
//  Sous-menu "Gerer les profils joueurs (CRUD)"
// =====================================================================================

void Lobby::manageProfiles() {
    bool back = false;
    while (!back) {
        ui_.title(tr(Text::ProfTitle));
        ui_.println(activeLine());
        ui_.println("  1) " + tr(Text::ProfAdd));
        ui_.println("  2) " + tr(Text::ProfList));
        ui_.println("  3) " + tr(Text::ProfFind));
        ui_.println("  4) " + tr(Text::ProfUpdate));
        ui_.println("  5) " + tr(Text::ProfDelete));
        ui_.println("  6) " + tr(Text::ProfSelect));
        ui_.println("  0) " + tr(Text::ProfBack));
        switch (ui_.readInt(tr(Text::YourChoice), 0, 6)) {
            case 1: profileAdd(); break;
            case 2: profileList(); break;
            case 3: profileFind(); break;
            case 4: profileUpdate(); break;
            case 5: profileDelete(); break;
            case 6: profileSelect(); break;
            case 0: back = true; break;
        }
    }
}

void Lobby::profileAdd() {
    const std::string name = ui_.readLine(tr(Text::ProfAskName) + " > ");
    const std::string nick = ui_.readLine(tr(Text::ProfAskNick) + " > ");
    const int level = ui_.readIntOr(tr(Text::AskLevel), 1, 4, 2);
    if (!profiles_.addProfile(name, nick, level)) {
        ui_.println(tr(Text::ProfAddFail));
        return;
    }
    ui_.println(tr(Text::ProfAdded));
    if (activeProfile_.empty()) {  // premier profil : on l'active directement
        if (const PlayerProfile* p = profiles_.findProfile(name)) {
            activeProfile_ = p->name();
            ui_.println(tr(Text::ProfSelected) + " " + p->name());
        }
    }
    warnIfNotSaved();
}

void Lobby::profileList() {
    if (profiles_.empty()) {
        ui_.println(tr(Text::ProfNone));
        return;
    }
    profiles_.listProfiles(std::cout, activeProfile_);
}

void Lobby::profileFind() {
    const PlayerProfile* p = profiles_.findProfile(ui_.readLine(tr(Text::ProfAskName) + " > "));
    if (p) std::cout << "   " << *p << '\n';
    else ui_.println(tr(Text::ProfNotFound));
}

void Lobby::profileUpdate() {
    const std::string name = ui_.readLine(tr(Text::ProfAskName) + " > ");
    const PlayerProfile* p = profiles_.findProfile(name);
    if (!p) {
        ui_.println(tr(Text::ProfNotFound));
        return;
    }
    std::cout << "   " << *p << '\n';
    const std::string nick = ui_.readLine(tr(Text::ProfAskNewNick) + " > ");
    const int level = ui_.readInt(tr(Text::ProfAskNewLevel), 0, 4);
    if (profiles_.updateProfile(name, nick, level)) {
        ui_.println(tr(Text::ProfUpdated));
        if (const PlayerProfile* q = profiles_.findProfile(name)) std::cout << "   " << *q << '\n';
        warnIfNotSaved();
    } else {
        ui_.println(tr(Text::ProfInvalid));
    }
}

void Lobby::profileDelete() {
    const std::string name = ui_.readLine(tr(Text::ProfAskName) + " > ");
    if (!profiles_.findProfile(name)) {
        ui_.println(tr(Text::ProfNotFound));
        return;
    }
    if (ui_.readInt(tr(Text::ProfAskDelete), 1, 2) != 1) return;
    profiles_.deleteProfile(name);
    ui_.println(tr(Text::ProfDeleted));
    if (!profiles_.findProfile(activeProfile_)) activeProfile_.clear();  // le profil actif vient d'etre supprime
    warnIfNotSaved();
}

void Lobby::profileSelect() {
    if (profiles_.empty()) {
        ui_.println(tr(Text::ProfNone));
        return;
    }
    profiles_.listProfiles(std::cout, activeProfile_);
    const std::string name = ui_.readLine(tr(Text::ProfAskSelect) + " > ");
    if (name.empty()) {
        activeProfile_.clear();
        ui_.println(activeLine());
        return;
    }
    if (const PlayerProfile* p = profiles_.findProfile(name)) {
        activeProfile_ = p->name();
        ui_.println(tr(Text::ProfSelected) + " " + p->name());
    } else {
        ui_.println(tr(Text::ProfNotFound));
    }
}
