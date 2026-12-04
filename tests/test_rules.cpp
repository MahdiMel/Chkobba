#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include "Deck.h"
#include "PlayerProfile.h"
#include "ProfileManager.h"
#include "Rules.h"
#include "Scoring.h"
#include "Table.h"
#include "Team.h"

static Card C(Suit s, int r) { return Card(s, r); }

static void testDeck() {
    Deck d;
    assert(d.size() == 40);
    std::set<std::pair<int, int>> seen;
    while (!d.empty()) { Card c = d.draw(); seen.insert({(int)c.suit(), c.rank()}); }
    assert(seen.size() == 40);
}

static void testValues() {
    assert(C(Suit::Pique, 8).value() == 8);   // Dame
    assert(C(Suit::Coeur, 9).value() == 9);   // Valet
    assert(C(Suit::Trefle, 10).value() == 10);// Roi
    assert(C(Suit::Carreau, 7).isHayya());
    assert(!C(Suit::Coeur, 7).isHayya());
}

static void testCaptures() {
    Table t;  // 3, 6, Roi ; on joue un 6 -> prise par egalite
    t.add(C(Suit::Coeur, 3)); t.add(C(Suit::Coeur, 6)); t.add(C(Suit::Pique, 10));
    auto o = Rules::captureOptions(C(Suit::Pique, 6), t);
    assert(o.size() == 1 && o[0].size() == 1 && o[0][0].value() == 6);

    Table t2;  // 4, 3, Dame ; on joue 7 -> somme 4+3
    t2.add(C(Suit::Trefle, 4)); t2.add(C(Suit::Coeur, 3)); t2.add(C(Suit::Trefle, 8));
    auto o2 = Rules::captureOptions(C(Suit::Carreau, 7), t2);
    assert(o2.size() == 1 && o2[0].size() == 2);

    Table t3;  // 7, 4, 3 ; on joue 7 -> la prise simple est obligatoire
    t3.add(C(Suit::Pique, 7)); t3.add(C(Suit::Trefle, 4)); t3.add(C(Suit::Coeur, 3));
    auto o3 = Rules::captureOptions(C(Suit::Coeur, 7), t3);
    assert(o3.size() == 1 && o3[0].size() == 1 && o3[0][0].value() == 7);

    Table t4;  // aucune prise
    t4.add(C(Suit::Trefle, 10)); t4.add(C(Suit::Coeur, 9));
    assert(Rules::captureOptions(C(Suit::Coeur, 2), t4).empty());

    Table t5;  // 1,2,3,4 ; on joue 6 : {2,4} et {1,2,3}
    for (int r = 1; r <= 4; ++r) t5.add(C(Suit::Pique, r));
    assert(Rules::captureOptions(C(Suit::Coeur, 6), t5).size() == 2);
}

static void testVoidDeal() {
    Table t;
    t.add(C(Suit::Coeur, 5)); t.add(C(Suit::Pique, 5)); t.add(C(Suit::Trefle, 5)); t.add(C(Suit::Coeur, 1));
    assert(Rules::isVoidDeal(t));
    Table u;
    u.add(C(Suit::Coeur, 5)); u.add(C(Suit::Pique, 5)); u.add(C(Suit::Trefle, 4)); u.add(C(Suit::Coeur, 1));
    assert(!Rules::isVoidDeal(u));
}

static void testScoring() {
    Team a("A", {0}), b("B", {1});
    a.capture(C(Suit::Carreau, 7));                       // 7ayya
    for (int r = 1; r <= 5; ++r) a.capture(C(Suit::Carreau, r));  // 6 carreaux
    b.capture(C(Suit::Coeur, 7));
    b.capture(C(Suit::Pique, 7));
    for (int r = 1; r <= 4; ++r) b.capture(C(Suit::Trefle, r));
    b.addChkobba();
    auto s = Scoring::compute(a, b);
    assert(s[0].karta == 0 && s[1].karta == 0);  // 6 cartes chacun
    assert(s[0].dineri == 1 && s[1].dineri == 0);
    assert(s[0].hayya == 1 && s[1].hayya == 0);
    assert(s[1].bermila == 1 && s[0].bermila == 0);  // 2 sept contre 1
    assert(s[1].chkobba == 1);
    assert(s[0].total() == 2 && s[1].total() == 2);

    Team c("C", {0}), d("D", {1});  // egalite de 7 -> departage par les 6
    c.capture(C(Suit::Coeur, 7)); c.capture(C(Suit::Coeur, 6));
    d.capture(C(Suit::Pique, 7));
    assert(Scoring::compute(c, d)[0].bermila == 1);
}


// ------------------------------------------------------------------ constructeurs par copie
static void testCopyConstructors() {
    // Card : copie, affectation, operator<<
    Card a(Suit::Carreau, 7);
    Card b(a);                                  // constructeur par copie explicite
    assert(b == a && b.isHayya());
    Card c(Suit::Pique, 1);
    c = a;                                      // affectation
    assert(c == a);
    std::ostringstream os;
    os << a;
    assert(os.str().find('7') != std::string::npos);

    // Team : copie PROFONDE (modifier la copie ne touche pas l'original)
    Team t("Equipe A", {0, 2});
    t.capture(a);
    t.addChkobba();
    t.addScore(3);
    Team u(t);                                  // constructeur par copie explicite
    assert(u.name() == "Equipe A" && u.countCards() == 1 && u.chkobbas() == 1 && u.score() == 3);
    assert(u.hasSeat(0) && u.hasSeat(2) && !u.hasSeat(1));
    u.capture(Card(Suit::Coeur, 3));
    u.addScore(10);
    assert(t.countCards() == 1 && t.score() == 3);   // l'original est intact
    Team v("autre", {1});
    v = t;                                      // affectation
    assert(v.name() == "Equipe A" && v.countCards() == 1);
    std::ostringstream ot;
    ot << t;
    assert(ot.str().find("Equipe A") != std::string::npos && ot.str().find("score=3") != std::string::npos);

    // PlayerProfile : copie, ==, !=, copie independante
    PlayerProfile p("Ali", "Alo", 3, 10, 4, 7, 52);
    PlayerProfile q(p);                         // constructeur par copie explicite
    assert(q == p && !(q != p));
    assert(q.name() == "Ali" && q.nickname() == "Alo" && q.preferredLevel() == 3 && q.gamesPlayed() == 10 &&
           q.wins() == 4 && q.chkobbas() == 7 && q.points() == 52);
    assert(q.setNickname("Zed"));
    assert(q != p && p.nickname() == "Alo");    // la copie est independante de l'original
    PlayerProfile r("X", "x");
    r = p;                                      // affectation
    assert(r == p);
    std::ostringstream op;
    op << p;
    assert(op.str() == "Ali (Alo) | level 3 | games 10 | wins 4 | chkobbas 7 | points 52");
}

static void testPlayerProfileEncapsulation() {
    PlayerProfile p("Sami", "Sam");
    assert(p.preferredLevel() == 2 && p.gamesPlayed() == 0 && p.losses() == 0);    // valeurs par defaut
    assert(!p.setPreferredLevel(0) && !p.setPreferredLevel(5) && p.preferredLevel() == 2);   // refuse, inchange
    assert(p.setPreferredLevel(4) && p.preferredLevel() == 4);
    assert(!p.setNickname("") && !p.setNickname("a\tb") && !p.setNickname(std::string(40, 'x')) && p.nickname() == "Sam");
    assert(PlayerProfile("n", "p", 99).preferredLevel() == 2);                     // niveau invalide ramene a Moyen
    assert(PlayerProfile("n", "p", 1, -5, -5, -5, -5).points() == 0);              // compteurs negatifs ramenes a 0
    p.recordGame(true, 3, 12);
    p.recordGame(false, 0, 5);
    assert(p.gamesPlayed() == 2 && p.wins() == 1 && p.losses() == 1 && p.chkobbas() == 3 && p.points() == 17);
}

// ------------------------------------------------------------------ CRUD : ProfileManager
static void testProfileCrud() {
    const char* path = "test_profiles_tmp.txt";
    std::remove(path);
    {
        ProfileManager m(path);
        assert(m.size() == 0 && m.empty());

        // AJOUTER
        assert(m.addProfile("Ali", "Alo", 3));
        assert(m.addProfile("Sami", "", 2));                       // pseudo vide -> pseudo = nom
        assert(m.findProfile("Sami")->nickname() == "Sami");
        assert(!m.addProfile("ali", "autre", 1));                  // doublon (insensible a la casse)
        assert(!m.addProfile("", "x", 2));                         // nom vide
        assert(!m.addProfile("   ", "x", 2));                      // nom blanc
        assert(!m.addProfile("Bad\tName", "x", 2));                // caractere interdit (casserait le fichier)
        assert(!m.addProfile("Zed", "z", 0) && !m.addProfile("Zed", "z", 5));   // niveau hors 1..4
        assert(!m.addProfile(std::string(40, 'n'), "x", 2));       // nom trop long
        assert(m.size() == 2);
        {   // persistance immediate apres AJOUT (relecture du fichier par un autre gestionnaire)
            ProfileManager reread(path);
            assert(reread.size() == 2 && reread.findProfile("Ali") && reread.findProfile("Sami"));
        }

        // AFFICHER LA LISTE
        std::ostringstream list;
        m.listProfiles(list, "sami");
        const std::string text = list.str();
        assert(text.find("1. Ali (Alo)") != std::string::npos);
        assert(text.find("2. Sami (Sami)") != std::string::npos);
        assert(text.find(" * 2. Sami") != std::string::npos);       // le profil actif est marque

        // RECHERCHER
        const PlayerProfile* found = m.findProfile("ALI");           // insensible a la casse
        assert(found != nullptr && found->name() == "Ali" && found->nickname() == "Alo");
        assert(m.findProfile("  Ali  ") != nullptr);                 // espaces ignores
        assert(m.findProfile("personne") == nullptr);

        // MODIFIER (pseudo et/ou niveau prefere)
        assert(m.updateProfile("Ali", "Alooo", 4));
        assert(m.findProfile("Ali")->nickname() == "Alooo" && m.findProfile("Ali")->preferredLevel() == 4);
        assert(m.updateProfile("Ali", "", 0));                       // rien a changer : succes, inchange
        assert(m.findProfile("Ali")->nickname() == "Alooo" && m.findProfile("Ali")->preferredLevel() == 4);
        assert(m.updateProfile("Ali", "Solo", 0) && m.findProfile("Ali")->preferredLevel() == 4);   // pseudo seul
        assert(m.updateProfile("Ali", "", 1) && m.findProfile("Ali")->nickname() == "Solo");        // niveau seul
        assert(!m.updateProfile("Ali", "Nouveau", 7));               // niveau invalide : REFUSE...
        assert(m.findProfile("Ali")->nickname() == "Solo");          // ...et le pseudo n'a PAS ete modifie
        assert(!m.updateProfile("Ali", std::string(40, 'x'), 2));    // pseudo trop long : refuse
        assert(!m.updateProfile("personne", "x", 2));                // profil inexistant
        {   // persistance immediate apres MODIFICATION
            ProfileManager reread(path);
            assert(reread.findProfile("Ali")->nickname() == "Solo" && reread.findProfile("Ali")->preferredLevel() == 1);
        }

        // Lien avec les parties : statistiques cumulees
        assert(m.recordGame("Ali", true, 3, 12));
        assert(m.recordGame("ali", false, 1, 4));
        assert(!m.recordGame("personne", true, 0, 0));
        const PlayerProfile* ali = m.findProfile("Ali");
        assert(ali->gamesPlayed() == 2 && ali->wins() == 1 && ali->chkobbas() == 4 && ali->points() == 16);
        {   // persistance immediate apres une partie enregistree
            ProfileManager reread(path);
            assert(reread.findProfile("Ali")->gamesPlayed() == 2 && reread.findProfile("Ali")->points() == 16);
        }

        // SUPPRIMER
        assert(m.deleteProfile("sami"));
        assert(!m.deleteProfile("sami"));                            // deja supprime
        assert(m.size() == 1 && m.findProfile("Sami") == nullptr);
        {   // persistance immediate apres SUPPRESSION
            ProfileManager reread(path);
            assert(reread.size() == 1 && reread.findProfile("Sami") == nullptr);
        }
        assert(m.lastSaveOk());
    }
    {   // PERSISTANCE : un nouveau gestionnaire relit le fichier
        ProfileManager m2(path);
        assert(m2.size() == 1);
        const PlayerProfile* ali = m2.findProfile("Ali");
        assert(ali != nullptr && ali->nickname() == "Solo" && ali->preferredLevel() == 1);
        assert(ali->gamesPlayed() == 2 && ali->wins() == 1 && ali->chkobbas() == 4 && ali->points() == 16);
        assert(m2.deleteProfile("Ali") && m2.size() == 0);
    }
    {   // fichier absent ou lignes corrompues : aucun plantage, seules les lignes valides sont gardees
        std::ofstream f(path, std::ios::trunc);
        f << "# commentaire\n"
             "Ali\tAlo\t3\t10\t4\t7\t52\n"      // valide
             "ligne sans tabulations\n"          // corrompue
             "Bob\tBobby\tabc\t1\t1\t1\t1\n"     // niveau illisible
             "ali\tDoublon\t2\t0\t0\t0\t0\n"     // doublon de Ali
             "\tSansNom\t2\t0\t0\t0\t0\n"        // nom vide
             "Cara\t\t9\t0\t0\t0\t0\n"           // niveau 9 -> ramene a 2 ; pseudo vide -> nom
             "Dina\tD\t2\t99999999999\t0\t0\t0\n";   // nombre trop grand : ligne ignoree
        f.close();
        ProfileManager m3(path);
        assert(m3.size() == 2);
        assert(m3.findProfile("Ali")->points() == 52 && m3.findProfile("Ali")->nickname() == "Alo");
        assert(m3.findProfile("Cara")->preferredLevel() == 2 && m3.findProfile("Cara")->nickname() == "Cara");
    }
    std::remove(path);
    ProfileManager none("fichier_qui_n_existe_pas.txt");
    assert(none.size() == 0 && !none.load());
}

int main() {
    testDeck(); testValues(); testCaptures(); testVoidDeal(); testScoring();
    testCopyConstructors(); testPlayerProfileEncapsulation(); testProfileCrud();
    std::cout << "Tous les tests passent.\n";
    return 0;
}
