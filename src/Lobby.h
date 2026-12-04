#pragma once
#include <string>
#include "Console.h"
#include "ProfileManager.h"
#include "Stats.h"

// Le "lobby" : menu principal (jouer, regles, statistiques, langue, profils joueurs).
class Lobby {
public:
    Lobby(Console& ui, Stats& stats, const std::string& profilesPath = "chkobba_profiles.txt");
    void run();

private:
    void play();
    void showRules() const;
    void showStats() const;
    void switchLanguage() const;

    // ---- sous-menu "Gerer les profils joueurs (CRUD)" ----
    void manageProfiles();
    void profileAdd();      // Ajouter
    void profileList();     // Afficher la liste
    void profileFind();     // Rechercher
    void profileUpdate();   // Modifier
    void profileDelete();   // Supprimer
    void profileSelect();   // Choisir le profil actif (celui dont les stats sont mises a jour apres chaque partie)
    std::string activeLine() const;
    void warnIfNotSaved() const;

    Console& ui_;
    Stats& stats_;
    ProfileManager profiles_;
    std::string activeProfile_;  // nom du profil actif ("" = aucun)
    std::string name_;
};
