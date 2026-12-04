#pragma once
#include <iosfwd>
#include <string>
#include <vector>
#include "PlayerProfile.h"

// Gestion des profils joueurs : CRUD complet sur un std::vector<PlayerProfile>,
// avec persistance dans un fichier texte (une ligne par profil, champs separes par des tabulations).
// Chaque operation qui modifie les donnees (ajout, modification, suppression, partie enregistree) sauvegarde le fichier.
// Le nom d'un profil est son identifiant : unique, comparaison insensible a la casse (ASCII).
class ProfileManager {
public:
    explicit ProfileManager(std::string path = "chkobba_profiles.txt");  // charge le fichier s'il existe

    // ---- persistance ----
    bool load();                    // false si le fichier n'existe pas ; les lignes invalides sont ignorees
    bool save() const;              // false si l'ecriture echoue
    bool lastSaveOk() const { return saveOk_; }

    // ---- CRUD ----
    // AJOUTER : false si nom vide / invalide / deja utilise, pseudo invalide ou niveau hors 1..4.
    //           Un pseudo vide devient le nom.
    bool addProfile(const std::string& name, const std::string& nickname = "", int preferredLevel = 2);

    // AFFICHER LA LISTE : une ligne numerotee par profil ; le profil 'activeName' est marque d'une etoile.
    void listProfiles(std::ostream& out, const std::string& activeName = "") const;
    void listProfiles() const;      // sur la sortie standard

    // RECHERCHER par nom (insensible a la casse) : nullptr si absent.
    // Attention : le pointeur est invalide apres un ajout ou une suppression.
    PlayerProfile* findProfile(const std::string& name);
    const PlayerProfile* findProfile(const std::string& name) const;

    // MODIFIER le pseudo et/ou le niveau prefere. newNickname vide = inchange ; newPreferredLevel 0 = inchange.
    // Renvoie false (sans RIEN modifier) si le profil n'existe pas ou si une valeur est invalide.
    bool updateProfile(const std::string& name, const std::string& newNickname = "", int newPreferredLevel = 0);

    // SUPPRIMER : false si le profil n'existe pas.
    bool deleteProfile(const std::string& name);

    // ---- lien avec les parties ----
    // Ajoute une partie terminee aux statistiques du profil et sauvegarde. false si le profil n'existe pas.
    bool recordGame(const std::string& name, bool won, int chkobbas, int points);

    size_t size() const { return profiles_.size(); }
    bool empty() const { return profiles_.empty(); }
    const std::vector<PlayerProfile>& profiles() const { return profiles_; }
    const std::string& path() const { return path_; }

private:
    int indexOf(const std::string& name) const;  // -1 si absent
    void persist() { saveOk_ = save(); }

    std::string path_;
    std::vector<PlayerProfile> profiles_;
    bool saveOk_ = true;
};
