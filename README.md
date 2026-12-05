# 🃏 CHKOBBA — Jeu de Cartes Tunisien (C++17 · Console & En Ligne)

> **Projet de fin de semestre — Programmation Orientée Objet en C++17**  
> Réalisé en binôme par **Mahdi Mel** et **Raed Mahjoub**.

---

## 🎯 Pourquoi la Chkobba ?

Dans le cadre de notre projet de fin de semestre en C++, nous avons voulu sortir des applications de gestion classiques pour proposer un projet **unique, créatif et techniquement ambitieux** :

* **Valorisation du patrimoine tunisien :** la Chkobba est le jeu de cartes traditionnel par excellence en Tunisie, présent dans tous les cafés et réunions familiales. Le numériser en C++ permet de mettre en valeur notre culture tout en résolvant de vrais défis algorithmiques.
* **Un terrain idéal pour la POO :** un jeu de cartes multijoueur réunit naturellement l'héritage, le polymorphisme, le patron *Observer*, la gestion de persistance (CRUD), l'intelligence artificielle et la programmation réseau.
* **Accessibilité :** proposer à la fois un mode **Console** (avec gestion complète des profils joueurs) et un mode **Web multijoueur en temps réel** propulsés par **un seul et même moteur C++17**, sans aucune bibliothèque externe.

---

## 📖 Concept & Règles de la Chkobba classique

La **Chkobba** est un jeu de levées et de captures qui se joue à **2 joueurs** (1 contre 1) ou à **4 joueurs** (2 équipes de 2 partenaires assis face à face), dans le sens inverse des aiguilles d'une montre.

### 1. Le jeu de 40 cartes
On utilise un paquet de 40 cartes (un jeu de 52 cartes dont on retire les 8, 9 et 10) réparties en 4 couleurs : Cœur (♥), Carreau / *Dineri* (♦), Pique (♠) et Trèfle (♣).  
Chaque carte possède une valeur numérique de **1 à 10** :
* **As** = 1
* **2 à 7** = valeur faciale
* **Dame** = 8 · **Valet** = 9 · **Roi** = 10 *(ordre traditionnel tunisien)*

### 2. La coupe et la distribution
* Le joueur à droite du donneur tire une carte du paquet (**carte de coupe**) et choisit de la **garder en main** ou de la **poser sur la table**.
* Chaque joueur reçoit **3 cartes** et la table est complétée à **4 cartes** face visible.
* **Donne annulée :** si 3 ou 4 cartes de même valeur apparaissent sur la table initiale, la donne est annulée et redistribuée.

### 3. Déroulement d'un tour
À son tour, le joueur joue **une carte** de sa main :
* **Prise par égalité (obligatoire) :** si une carte de même valeur est présente sur la table, le joueur **doit** la capturer (il ne peut pas choisir une somme à la place).
* **Prise par somme :** s'il n'y a pas d'égalité, le joueur peut capturer un groupe de cartes de la table dont la somme des valeurs égale celle de sa carte jouée.
* **Pose :** si aucune capture n'est possible, la carte est simplement posée sur la table.

### 4. Chkobba et dernière prise
* **Chkobba (+1 point) :** vider intégralement la table en un seul coup rapporte 1 point bonus (interdit avec la toute dernière carte de la manche).
* **Dernière prise :** à la fin de la manche, les cartes qui restent éventuellement sur la table reviennent à l'équipe ayant réalisé la dernière capture (sans point de Chkobba).

### 5. Décompte des points et victoire
À la fin de chaque manche, 4 points de base sont attribués (plus les Chkobbas) :
* **Karta (+1 pt) :** l'équipe ayant capturé le plus de cartes *(0 pt si 20–20)*.
* **Dineri (+1 pt) :** l'équipe ayant capturé le plus de carreaux *(0 pt si 5–5)*.
* **Bermila (+1 pt) :** l'équipe ayant le plus de **7** *(en cas d'égalité, départage par le nombre de **6**)*.
* **7ayya (+1 pt) :** l'équipe ayant capturé le **7 de carreau (7♦)**.
* **Chkobba (+1 pt chacune) :** 1 point par table vidée.

La partie se joue en **11, 21 ou 31 points**. Si les deux camps dépassent l'objectif lors de la même manche, le score le plus élevé l'emporte (une manche supplémentaire est jouée uniquement en cas d'égalité exacte).

---

## ✨ Fonctionnalités principales

* **Moteur de jeu complet en C++17** (zéro dépendance externe : parseur JSON, SHA-1/Base64 et WebSocket RFC 6455 codés maison).
* **Mode Console (`chkobba`) :**
  * Menu interactif complet (`Lobby`) avec jeu contre l'IA, règles, statistiques et changement de langue (FR/EN).
  * **Module CRUD persistant (`ProfileManager` / `PlayerProfile`) :** ajouter, afficher, rechercher, modifier et supprimer des profils joueurs sauvegardés dans `chkobba_profiles.txt`.
  * Mode démonstration IA contre IA (`--demo`).
* **Mode En Ligne (`chkobba_server` + `web/`) :**
  * Interface graphique responsive (PC & mobile) en **Français, Anglais et Arabe (RTL)**.
  * **Partie rapide** (matchmaking public complété par des bots après 15 s), **Table privée** (code à 4 lettres + lien d'invitation) et **Entraînement** contre l'ordinateur.
  * **4 niveaux d'IA (`BotPlayer`) :** Débutant (aléatoire), Moyen (glouton), Difficile (défensif), Expert (comptage de cartes et probabilité de Chkobba adverse).
  * **Serveur autoritaire** (anti-triche), chat en temps réel et reprise automatique par un bot en cas de déconnexion ou d'inactivité.

---

## 🏗️ Architecture & Conception POO

Le projet repose sur une **architecture en 3 couches découplées** : le cœur métier (`Game`, `Round`) ne réalise aucun affichage et communique uniquement via des interfaces abstraites (`Player` et `GameObserver`).

```text
Navigateur (web/) <--- WebSocket JSON ---> Server (poll, 1 thread) ---> OnlineTable (1 thread / partie)
 app.js, style.css                          HTTP statique + WS           Game / Round (moteur sans E/S)
                                                                            |            \
                                                                     RemotePlayer     BotPlayer
                                                                          |
                                                                     NetObserver --> JSON vers clients
```

```mermaid
classDiagram
    class Player {
        <<abstract>>
        +chooseMove(view) Move
        +keepCutCard(cut) bool
    }
    Player <|-- HumanPlayer : Console
    Player <|-- BotPlayer : IA 4 niveaux
    Player <|-- RemotePlayer : WebSocket

    class GameObserver {
        <<interface>>
        +onMove()
        +onDeal()
        +onRoundEnd()
    }
    GameObserver <|-- ConsoleObserver
    GameObserver <|-- NetObserver

    Game --> Round
    Game --> GameObserver
    Round --> Player
    Round --> Rules
    ProfileManager *-- PlayerProfile
    Server --> OnlineTable
    OnlineTable --> Game
```

### Concepts POO mis en œuvre
* **Encapsulation :** attributs privés avec accesseurs `const` et mutateurs contrôlés.
* **Constructeurs, destructeurs & RAII :** destructeur virtuel `virtual ~Player()`, fermeture automatique des sockets (`~Client()`) et arrêt propre des threads (`~OnlineTable()`).
* **Constructeur par copie explicite :** implémenté sur `Card`, `Team` et `PlayerProfile`.
* **Héritage & Polymorphisme :** hiérarchies `Player` et `GameObserver` avec méthodes virtuelles pures (`= 0`) et liaison dynamique.
* **Surcharge :** méthodes surchargées (`Team::capture`) et opérateurs (`==`, `!=`, `<<` sur `Card` et `PlayerProfile`).
* **Conteneurs STL & Exceptions :** `std::vector`, `std::array`, `std::shared_ptr`, exceptions métier (`QuitRequested`, `GameAborted`, `std::runtime_error`).

---

## 📁 Structure du projet

| Dossier / Fichier | Rôle |
|---|---|
| `src/Card, Deck, Table, Rules, Team, Scoring` | Modèle métier et règles officielles de la Chkobba |
| `src/Player, HumanPlayer, BotPlayer, GameSetup` | Hiérarchie des joueurs et IA à 4 niveaux |
| `src/Round, Game, GameObserver, ConsoleObserver` | Boucle de manche/partie et observateur console |
| `src/PlayerProfile, ProfileManager, Lobby, Console` | Module CRUD persistant et interface console |
| `src/net/` | Serveur HTTP/WebSocket, JSON, SHA-1/Base64, `OnlineTable`, `RemotePlayer`, `NetObserver` |
| `web/` | Client graphique HTML/CSS/JS multilingue (FR / EN / AR) |
| `tests/` | Tests unitaires C++ (`test_rules`, `test_net`) et tests E2E (`e2e_ws.mjs`, `ui_playwright.py`) |
| `Dockerfile`, `render.yaml`, `CMakeLists.txt`, `Chkobba.cbp` | Déploiement cloud et compilation multi-plateforme |

---

## ⚙️ Compilation et exécution

### Linux / macOS
```bash
chmod +x build.sh
./build.sh
```
* **Lancer le serveur en ligne :** `./build/chkobba_server` puis ouvrir `http://localhost:8080`
* **Lancer la version console (avec CRUD) :** `./build/chkobba`
* **Lancer une démo bots contre bots :** `./build/chkobba --demo`

*(Compilation alternative avec CMake : `cmake -B build && cmake --build build`)*

### Windows (Code::Blocks avec MinGW)
1. Ouvrir `Chkobba.cbp` dans Code::Blocks (version incluant MinGW).
2. Sélectionner la cible souhaitée (**Serveur**, **Console**, **TestRegles** ou **TestReseau**) et compiler (`Ctrl+F9`).
3. Double-cliquer sur `JOUER.bat` pour démarrer le serveur et ouvrir automatiquement le jeu dans le navigateur.

### Docker (Hébergement en ligne)
```bash
docker build -t chkobba .
docker run -p 8080:8080 chkobba
```
Le serveur lit automatiquement la variable d'environnement `PORT`, écoute sur `0.0.0.0` et expose un point de contrôle `/healthz`.

---

## ✅ Tests automatisés

```bash
# Tests unitaires C++ (règles, constructeur par copie, CRUD, persistance, JSON, RFC 6455)
./build/test_rules && ./build/test_net

# Tests d'intégration WebSocket et navigateur (optionnel : Node.js / Python + Playwright)
node tests/e2e_ws.mjs
python3 tests/ui_playwright.py
```