#pragma once
#include <string>

// Statistiques du joueur, sauvegardees dans un fichier texte.
class Stats {
public:
    explicit Stats(std::string path = "chkobba_stats.txt") : path_(std::move(path)) {}

    void load();
    void save() const;
    void record(bool won, int chkobbas, int points);

    int games() const { return games_; }
    int wins() const { return wins_; }
    int losses() const { return games_ - wins_; }
    int chkobbas() const { return chkobbas_; }
    int points() const { return points_; }

private:
    std::string path_;
    int games_ = 0, wins_ = 0, chkobbas_ = 0, points_ = 0;
};
