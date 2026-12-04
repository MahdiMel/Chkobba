#pragma once
#include <iosfwd>
#include <string>

// Profil d'un joueur : identite + statistiques cumulees sur toutes ses parties.
// Encapsulation : attributs prives, acces par accesseurs, modifications controlees par des mutateurs
// qui REFUSENT les valeurs invalides (niveau hors 1..4, pseudo vide / trop long / caracteres de controle).
class PlayerProfile {
public:
    static constexpr size_t kMaxTextBytes = 32;  // taille maximale du nom et du pseudo (en octets UTF-8)
    static constexpr int kMinLevel = 1;          // 1 Debutant, 2 Moyen, 3 Difficile, 4 Expert
    static constexpr int kMaxLevel = 4;

    // Constructeur : un niveau hors 1..4 est ramene a 2 (Moyen), des compteurs negatifs a 0.
    PlayerProfile(std::string name, std::string nickname, int preferredLevel = 2, int gamesPlayed = 0, int wins = 0,
                  int chkobbas = 0, int points = 0);

    // Constructeur par copie EXPLICITE, affectation et destructeur (regle des trois).
    PlayerProfile(const PlayerProfile& other);
    PlayerProfile& operator=(const PlayerProfile& other);
    ~PlayerProfile();

    // ---- accesseurs ----
    const std::string& name() const { return name_; }          // identifiant unique (non modifiable)
    const std::string& nickname() const { return nickname_; }  // pseudo affiche en jeu
    int preferredLevel() const { return preferredLevel_; }
    int gamesPlayed() const { return gamesPlayed_; }
    int wins() const { return wins_; }
    int losses() const { return gamesPlayed_ - wins_; }
    int chkobbas() const { return chkobbas_; }
    int points() const { return points_; }

    // ---- mutateurs controles (renvoient false et ne changent rien si la valeur est refusee) ----
    bool setNickname(const std::string& nickname);
    bool setPreferredLevel(int level);

    // Enregistre une partie terminee (valeurs negatives ramenees a 0).
    void recordGame(bool won, int chkobbas, int points);

    // Texte valide pour un nom / pseudo : au plus kMaxTextBytes octets, aucun caractere de controle
    // (donc ni tabulation ni retour a la ligne : indispensable pour le fichier de sauvegarde).
    static bool isValidText(const std::string& text);

    // Egalite : TOUS les champs sont identiques.
    bool operator==(const PlayerProfile& other) const;
    bool operator!=(const PlayerProfile& other) const { return !(*this == other); }

private:
    std::string name_;
    std::string nickname_;
    int preferredLevel_;
    int gamesPlayed_;
    int wins_;
    int chkobbas_;
    int points_;
};

// Affichage : "Ali (Alo) | level 3 | games 10 | wins 4 | chkobbas 7 | points 52"
std::ostream& operator<<(std::ostream& os, const PlayerProfile& p);
