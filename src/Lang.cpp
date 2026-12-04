#include "Lang.h"

namespace {
struct Entry { const char* fr; const char* en; };
const Entry kTexts[] = {
#define X(id, fr, en) {fr, en},
    CHK_TEXTS(X)
#undef X
};
Language g_lang = Language::Francais;
}  // namespace

void Lang::set(Language l) { g_lang = l; }
Language Lang::get() { return g_lang; }

std::string Lang::tr(Text t) {
    const Entry& e = kTexts[static_cast<int>(t)];
    return g_lang == Language::Francais ? e.fr : e.en;
}

std::string Lang::rulesText() {
    if (g_lang == Language::Francais) return R"(
REGLES DE LA CHKOBBA
--------------------
* 40 cartes (on retire les 8, 9, 10 d'un jeu de 52). 2 joueurs, ou 4 en equipes de 2
  (partenaires face a face). Le jeu se joue dans le sens inverse des aiguilles d'une montre.
* Valeurs : As=1, 2 a 7 = valeur faciale, DAME=8, VALET=9, ROI=10.
* Coupe : le joueur a droite du donneur tire une carte du paquet et choisit de la garder
  en main ou de la poser sur la table. Puis on distribue 3 cartes par joueur et on complete
  la table a 4 cartes. 3 ou 4 cartes identiques sur la table => donne annulee.
* A votre tour, vous jouez UNE carte :
    - PRISE PAR EGALITE : meme valeur qu'une carte de la table -> vous prenez les deux.
    - PRISE PAR SOMME : la carte vaut la somme de plusieurs cartes de la table -> vous les prenez.
    - Si une carte de meme valeur existe sur la table, la prise simple est OBLIGATOIRE
      (on ne peut pas prendre une somme a la place).
    - Si aucune prise n'est possible, la carte reste sur la table.
* CHKOBBA : vider toute la table d'un coup = 1 point en plus. Pas de chkobba avec la
  toute derniere carte de la manche.
* Quand toutes les cartes sont jouees, les cartes restantes sur la table vont a celui qui a
  fait la derniere prise (ce n'est pas une chkobba).
* DECOMPTE (1 point chacun) :
    karta   = le plus de cartes (rien si 20-20)
    dineri  = le plus de carreaux (rien si 5-5)
    bermila = le plus de 7 (si egalite : le plus de 6)
    7ayya   = avoir pris le 7 de carreau
  + 1 point par chkobba.
* On joue jusqu'a 11, 21 ou 31 points. Si les deux camps depassent l'objectif dans la meme
  manche, le meilleur score gagne ; on rejoue seulement en cas d'egalite exacte.
)";
    return R"(
CHKOBBA RULES
-------------
* 40 cards (remove the 8s, 9s and 10s of a 52-card pack). 2 players, or 4 in partnerships
  (partners sit opposite). Play goes anticlockwise.
* Values: Ace=1, 2 to 7 = face value, QUEEN=8, JACK=9, KING=10.
* Cut: the player to the dealer's right draws a card and either keeps it in hand or lays it
  on the table. Then 3 cards are dealt to each player and the table is completed to 4 cards.
  3 or 4 cards of the same rank on the table => void deal.
* On your turn you play ONE card:
    - CAPTURE BY MATCHING: same value as a table card -> you take both.
    - CAPTURE BY ADDING: the card equals the sum of several table cards -> you take them all.
    - If a card of the same value is on the table, the single capture is COMPULSORY.
    - If nothing can be captured, the card stays on the table.
* CHKOBBA: clearing the whole table in one move = 1 extra point. No chkobba with the very
  last card of the round.
* When all cards are played, the cards left on the table go to the last player who captured
  (this is not a chkobba).
* COUNT (1 point each):
    karta   = most cards (nothing if 20-20)
    dineri  = most diamonds (nothing if 5-5)
    bermila = most sevens (if level: most sixes)
    7ayya   = having captured the seven of diamonds
  + 1 point per chkobba.
* Play to 11, 21 or 31. If both sides cross the line in the same round, the higher score wins;
  another round is played only on an exact tie.
)";
}
