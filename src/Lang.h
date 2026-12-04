#pragma once
#include <string>

enum class Language { Francais, English };

// X-macro : une seule liste => l'enum et le tableau de traductions restent synchronises.
// Pour ajouter une langue (Tounsi, arabe...), ajouter une colonne ici + dans Lang.cpp.
#define CHK_TEXTS(X)                                                                                   \
    X(Title, "CHKOBBA - le jeu de cartes tunisien", "CHKOBBA - the Tunisian card game")                \
    X(MenuPlay, "Jouer contre l'ordinateur", "Play against the computer")                              \
    X(MenuRules, "Regles du jeu", "Rules")                                                             \
    X(MenuStats, "Mes statistiques", "My statistics")                                                  \
    X(MenuLanguage, "Changer de langue (FR/EN)", "Change language (FR/EN)")                            \
    X(MenuQuit, "Quitter", "Quit")                                                                     \
    X(YourChoice, "Votre choix", "Your choice")                                                        \
    X(QuitHint, "(tapez q a tout moment pour quitter)", "(type q at any time to quit)")                \
    X(InvalidInput, "Saisie invalide.", "Invalid input.")                                              \
    X(AskName, "Votre nom (Entree = Invite)", "Your name (Enter = Guest)")                             \
    X(Guest, "Invite", "Guest")                                                                        \
    X(AskPlayers, "Joueurs : 1) 2 joueurs  2) 4 joueurs (2 equipes de 2)", "Players: 1) 2 players  2) 4 players (2 teams of 2)")                          \
    X(AskTarget, "Points pour gagner : 1) 11  2) 21  3) 31", "Points to win: 1) 11  2) 21  3) 31")      \
    X(AskLevel, "Niveau : 1) Debutant  2) Moyen  3) Difficile  4) Expert",                             \
      "Level: 1) Beginner  2) Medium  3) Hard  4) Expert")                                             \
    X(YourHand, "Votre main", "Your hand")                                                             \
    X(TableLabel, "Table", "Table")                                                                    \
    X(Empty, "(vide)", "(empty)")                                                                      \
    X(ChooseCard, "Quelle carte jouez-vous ?", "Which card do you play?")                              \
    X(ChooseCapture, "Plusieurs prises possibles :", "Several captures possible:")                     \
    X(NoCapture, "Aucune prise possible : la carte reste sur la table.",                               \
      "No capture possible: the card stays on the table.")                                             \
    X(Takes, "prend", "takes")                                                                         \
    X(Plays, "joue", "plays")                                                                          \
    X(Lays, "pose", "lays down")                                                                       \
    X(ChkobbaBang, "*** CHKOBBA ! ***", "*** CHKOBBA! ***")                                            \
    X(CutDraws, "tire la carte de coupe :", "draws the cut card:")                                     \
    X(AskKeepCut, "1) La garder en main   2) La poser sur la table", "1) Keep it in hand   2) Lay it on the table") \
    X(KeepsCut, "garde la carte en main.", "keeps it in hand.")                                        \
    X(LaysCut, "pose la carte sur la table.", "lays it on the table.")                                 \
    X(VoidDeal, "3 cartes identiques (ou plus) sur la table : donne annulee, on redistribue.",         \
      "3 or more cards of the same rank on the table: void deal, redealing.")                          \
    X(NewRound, "Manche", "Round")                                                                     \
    X(Dealer, "Donneur", "Dealer")                                                                     \
    X(DealingHands, "Nouvelle distribution (3 cartes par joueur), cartes restantes :",                 \
      "New deal (3 cards per player), cards left:")                                                    \
    X(LastTrick, "Fin de manche : les cartes restantes vont a", "End of round: the remaining cards go to") \
    X(RoundSummary, "Decompte de la manche", "Round count")                                            \
    X(Karta, "karta", "karta")                                                                         \
    X(Dineri, "dineri", "dineri")                                                                      \
    X(Bermila, "bermila", "bermila")                                                                   \
    X(Hayya, "7ayya", "7ayya")                                                                         \
    X(ChkobbaWord, "chkobba", "chkobba")                                                               \
    X(CardsWord, "cartes", "cards")                                                                    \
    X(DiamondsWord, "carreaux", "diamonds")                                                            \
    X(SevensWord, "sept", "sevens")                                                                    \
    X(SixesWord, "six", "sixes")                                                                       \
    X(Scores, "Scores", "Scores")                                                                      \
    X(Goal, "objectif", "target")                                                                      \
    X(YouWin, "BRAVO, vous avez gagne la partie !", "WELL DONE, you won the game!")                    \
    X(YouLose, "Partie perdue... la revanche ?", "Game lost... rematch?")                              \
    X(WinnerIs, "Vainqueur :", "Winner:")                                                              \
    X(TeamMine, "Mon equipe", "My team")                                                               \
    X(TeamOpp, "Adversaires", "Opponents")                                                             \
    X(StatsTitle, "Statistiques", "Statistics")                                                        \
    X(StatsGames, "Parties jouees", "Games played")                                                    \
    X(StatsWins, "Victoires", "Wins")                                                                  \
    X(StatsLosses, "Defaites", "Losses")                                                               \
    X(StatsChkobbas, "Chkobbas realisees", "Chkobbas made")                                            \
    X(StatsPoints, "Points marques", "Points scored")                                                  \
    X(PressEnter, "[Entree pour continuer]", "[Enter to continue]")                                    \
    X(MenuProfiles, "Gerer les profils joueurs (CRUD)", "Manage player profiles (CRUD)")                                                                  \
    X(ProfTitle, "Profils joueurs", "Player profiles")                                                                  \
    X(ProfAdd, "Ajouter un profil", "Add a profile")                                                                  \
    X(ProfList, "Afficher la liste des profils", "Show the profile list")                                                                  \
    X(ProfFind, "Rechercher un profil", "Find a profile")                                                                  \
    X(ProfUpdate, "Modifier un profil (pseudo / niveau prefere)", "Edit a profile (nickname / preferred level)")                                                                  \
    X(ProfDelete, "Supprimer un profil", "Delete a profile")                                                                  \
    X(ProfSelect, "Choisir le profil actif (stats mises a jour apres chaque partie)", "Choose the active profile (stats updated after each game)")                                                                  \
    X(ProfBack, "Retour au menu principal", "Back to main menu")                                                                  \
    X(ProfActiveLabel, "Profil actif", "Active profile")                                                                  \
    X(ProfNoActive, "(aucun)", "(none)")                                                                  \
    X(ProfAskName, "Nom du profil", "Profile name")                                                                  \
    X(ProfAskNick, "Pseudo (Entree = identique au nom)", "Nickname (Enter = same as name)")                                                                  \
    X(ProfAskNewNick, "Nouveau pseudo (Entree = inchange)", "New nickname (Enter = unchanged)")                                                                  \
    X(ProfAskNewLevel, "Nouveau niveau prefere (0 = inchange, 1 Debutant, 2 Moyen, 3 Difficile, 4 Expert)", "New preferred level (0 = unchanged, 1 Beginner, 2 Medium, 3 Hard, 4 Expert)")                                                                  \
    X(ProfAskSelect, "Nom du profil a activer (Entree = aucun profil)", "Profile to activate (Enter = no profile)")                                                                  \
    X(ProfAskDelete, "Supprimer definitivement ce profil ? 1) Oui  2) Non", "Delete this profile permanently? 1) Yes  2) No")                                                                  \
    X(ProfAdded, "Profil ajoute.", "Profile added.")                                                                  \
    X(ProfAddFail, "Ajout impossible : nom vide, trop long (32 octets max), caracteres interdits, ou deja utilise.", "Cannot add: empty name, too long (32 bytes max), forbidden characters, or already used.")                                                                  \
    X(ProfUpdated, "Profil modifie.", "Profile updated.")                                                                  \
    X(ProfInvalid, "Valeur invalide : pseudo trop long ou caracteres interdits.", "Invalid value: nickname too long or forbidden characters.")                                                                  \
    X(ProfDeleted, "Profil supprime.", "Profile deleted.")                                                                  \
    X(ProfNotFound, "Profil introuvable.", "Profile not found.")                                                                  \
    X(ProfNone, "Aucun profil enregistre.", "No profile saved.")                                                                  \
    X(ProfSelected, "Profil actif :", "Active profile:")                                                                  \
    X(ProfStatsUpdated, "Statistiques du profil mises a jour :", "Profile statistics updated:")                                                                  \
    X(ProfSaveFail, "Attention : le fichier des profils n'a pas pu etre ecrit.", "Warning: the profiles file could not be written.")                                                                  \
    X(Bye, "A bientot, et bonne chkobba !", "See you soon, and happy chkobba!")

enum class Text {
#define X(id, fr, en) id,
    CHK_TEXTS(X)
#undef X
};

class Lang {
public:
    static void set(Language l);
    static Language get();
    static std::string tr(Text t);
    static std::string rulesText();
};

inline std::string tr(Text t) { return Lang::tr(t); }
