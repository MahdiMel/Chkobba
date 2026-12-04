#pragma once
#include <array>
#include <string>
#include <vector>
#include "Card.h"
#include "Scoring.h"
#include "Table.h"
#include "Team.h"

// Exception levee quand le joueur tape 'q' (ou fin de flux).
struct QuitRequested {};

// Toute l'interface texte (entrees / sorties) est isolee ici :
// remplacer cette classe suffit pour passer a une interface graphique (SFML, Qt...).
class Console {
public:
    explicit Console(bool color = true);

    void setDelay(int ms) { delayMs_ = ms; }
    void delay() const;

    void print(const std::string& s) const;
    void println(const std::string& s = "") const;
    void title(const std::string& s) const;

    std::string paint(const std::string& s, const char* ansi) const;
    std::string bold(const std::string& s) const { return paint(s, "1"); }
    std::string card(const Card& c) const { return c.toString(color_); }
    std::string cards(const std::vector<Card>& cs, const char* sep = " + ") const;

    std::string readLine(const std::string& prompt) const;
    int readInt(const std::string& prompt, int lo, int hi) const;
    // Comme readInt, mais une ligne vide renvoie 'def' (valeur proposee a l'utilisateur).
    int readIntOr(const std::string& prompt, int lo, int hi, int def) const;
    void pause() const;

    void showTable(const Table& t) const;
    void showHandNumbered(const std::vector<Card>& hand) const;
    void showScoreBoard(const std::vector<Team>& teams, int target) const;
    void showRoundSummary(const std::vector<Team>& teams, const std::array<RoundScore, 2>& rs) const;

private:
    bool color_;
    int delayMs_ = 700;
};
