# Chkobba — jeu de cartes tunisien en C++ (graphique + en ligne)

Trois façons de jouer, **un seul moteur de jeu** (mêmes classes `Game` / `Round` / `Player`) :

| Mode | Lancer | Interface |
|---|---|---|
| **En ligne, graphique** (navigateur PC / téléphone) | `./build.sh && build/chkobba_server` puis ouvrir http://localhost:8080 | Cartes dessinées, table, animations, chat, FR / EN / عربي |
| Console (hors ligne) | `build/chkobba` | Texte dans le terminal |
| Démo bots contre bots | `build/chkobba --demo` | Texte (utile pour tester) |

Règles fidèles à [chkobbeta.tn](https://chkobbeta.tn/rules/) : 40 cartes (Dame = 8, Valet = 9, Roi = 10), coupe, prise par égalité **ou par somme**,
prise simple obligatoire, chkobba (pas avec la dernière carte), dernière prise, décompte *karta / dineri / bermila / 7ayya*,
parties à 11 / 21 / 31, **2 joueurs ou 4 en équipes**, 4 niveaux d'ordinateur.

## Windows (Code::Blocks) — le plus simple

Le projet **`Chkobba.cbp`** s'ouvre directement dans Code::Blocks (version *avec MinGW*, ex. `codeblocks-20.03mingw-setup.exe`).
1. Ouvrir `Chkobba.cbp` → choisir la cible **Serveur** → *Build* (Ctrl+F9).
2. Double-cliquer **`JOUER.bat`** : le serveur démarre et le navigateur s'ouvre tout seul.
3. Amis : même Wi-Fi → l'adresse est affichée dans la console ; par Internet → **`PARTAGER.bat`** donne un lien à envoyer
   (tunnel gratuit Cloudflare), puis « Table privée » → « Copier le lien d'invitation ».

**Application en 1 clic** : double-cliquer **`Installer_raccourci.vbs`** (une fois) crée un raccourci « Chkobba » sur le Bureau ; il lance le jeu dans sa propre
fenêtre (Edge/Chrome en mode `--app`), sans console ni barre d'adresse, et le serveur s'arrête seul ~15 s après la fermeture de la fenêtre (`--auto-exit`).

Guide pas à pas : **`LISEZMOI-WINDOWS.txt`**. Site accessible à tous sans votre PC : **`HEBERGEMENT.md`** (Render, Railway, VPS). Cibles du projet : `Serveur`, `Console`, `TestRegles`, `TestReseau`.
> Le code Windows (Winsock, fichiers `.bat`, `.cbp`) n'a **pas pu être exécuté sous Windows** par son auteur (environnement Linux) ; le `.cbp` a été vérifié
> en compilant chaque cible avec exactement la liste de fichiers qu'il déclare.

## Démarrage rapide (Linux / macOS)

```bash
./build.sh                 # compile tout dans ./build (g++ 9+, C++17, pthread). Sans CMake.
build/chkobba_server       # sert la page web ET les parties :  http://localhost:8080
```
Options : `--port 8080`, `--bind 0.0.0.0`, `--web web`, `--fill 15` (délai avant que des bots complètent une partie rapide), `--open`/`--no-open`, `--auto-exit N` (s'arrête quand plus personne n'est connecté depuis N s), `--no-pause`. Le port peut aussi venir de `PORT`.
Avec CMake : `cmake -B build && cmake --build build` (fichier fourni, non testé ici : CMake n'était pas installé dans mon environnement).

## Jouer en ligne avec des amis

* **Même Wi-Fi** : lancez le serveur, les autres ouvrent `http://<IP-de-votre-PC>:8080`.
* **Sur Internet** : hébergez le serveur sur un VPS (ou `docker build -t chkobba . && docker run -p 8080:8080 chkobba`, Dockerfile fourni mais non testé ici) et mettez-le derrière un proxy HTTPS. Avec Caddy, deux lignes suffisent :
  ```
  chkobba.mondomaine.tn { reverse_proxy localhost:8080 }
  ```
  La page utilise automatiquement `wss://` en HTTPS. Le serveur n'embarque pas TLS lui-même.
* Modes de jeu : **Partie rapide** (file d'attente publique ; après 15 s des bots complètent la table), **Table privée** (code à 4 lettres à partager ; l'hôte lance quand il veut, les places vides sont jouées par l'ordinateur), **Entraînement** contre 1 à 3 bots (4 niveaux).
* À 4 joueurs, les deux premiers humains d'une table sont partenaires (face à face).
* Un joueur qui part (ou reste inactif 2 tours de suite, 60 s par coup) est remplacé par un bot de niveau Moyen ; la partie s'arrête quand plus aucun humain n'est actif.

## Architecture

```
navigateur (web/)  <--- WebSocket JSON --->  Server (poll, 1 thread)  --->  OnlineTable (1 thread par partie)
 app.js, i18n.js, style.css                  HTTP statique + WS                   Game / Round  (moteur, sans E/S)
                                                                                     |         \
                                                                              RemotePlayer    BotPlayer
                                                                              (humain distant) (ordinateur)
                                                                                     |
                                                                              NetObserver --> JSON vers les navigateurs
```

```mermaid
classDiagram
    class Player { <<abstract>> chooseMove() keepCutCard() }
    Player <|-- HumanPlayer : console
    Player <|-- BotPlayer : 4 niveaux
    Player <|-- RemotePlayer : WebSocket
    class GameObserver { <<interface>> onMove() onDeal() onRoundEnd() ... }
    GameObserver <|-- ConsoleObserver
    GameObserver <|-- NetObserver
    Game --> Round
    Game --> GameObserver
    Round --> Player
    Round --> Rules
    Server --> OnlineTable
    OnlineTable --> Game
    OnlineTable --> RemotePlayer
    Server --> Client
```

L'idée clé : `Round` et `Game` ne font **aucun affichage** ; ils notifient un `GameObserver`. La console et le réseau sont deux observateurs différents.
Un humain distant est juste un `Player` dont `chooseMove()` attend le message du navigateur. Le serveur est **autoritaire** : il valide chaque coup
(un client modifié ne peut ni tricher ni voir la main des autres : chacun ne reçoit que sa propre main).

| Dossier / fichier | Rôle |
|---|---|
| `src/Card, Deck, Table, Rules, Team, Scoring` | Modèle et règles |
| `src/Player, HumanPlayer, BotPlayer, GameSetup` | Joueurs, bots (Débutant → Expert), fabrique |
| `src/Round, Game, GameObserver, ConsoleObserver` | Manche, partie, événements |
| `src/net/Json, WsCrypto, WebSocket` | JSON, SHA-1/Base64, trames WebSocket (sans dépendance) |
| `src/net/Client, RemotePlayer, OnlineTable, NetObserver, Server` | Connexions, tables en ligne, serveur HTTP + WS |
| `web/index.html, style.css, app.js, i18n.js` | Client graphique (cartes en HTML/CSS, lien d'invitation `/?code=XXXX`) |
| `Chkobba.cbp`, `JOUER.bat`, `PARTAGER.bat`, `Chkobba.bat`, `Lancer_Chkobba.vbs`, `Installer_raccourci.vbs`, `LISEZMOI-WINDOWS.txt` | Projet Code::Blocks, lanceurs et mode « application » Windows |
| `Dockerfile`, `render.yaml`, `deploy/`, `HEBERGEMENT.md` | Hébergement en ligne (préparé, non déployé par l'auteur) |
| `tests/` | `test_rules`, `test_net`, `e2e_ws.mjs` (vrais clients WS), `ui_playwright.py` (vrai navigateur) |

### Protocole (JSON par WebSocket, `/ws`)
Client → serveur : `hello{name}`, `quick{players,target}`, `practice{players,target,level}`, `create{...}`, `join{code}`, `start`, `leave`,
`cut{keep}`, `play{card:{s,r},take:[cartes]}`, `chat{text}`, `ping`.
Serveur → client : `welcome`, `online`, `table`, `game_start`, `round_start`, `cut`, `cut_ask`, `cut_result`, `void_deal`, `deal`, `turn`, `your_turn{options}`,
`move`, `last_trick`, `round_end`, `game_end`, `chat`, `error{code}`, `timeout`, `afk`. Carte = `{"s":0..3,"r":1..10}` (♥ ♦ ♠ ♣).

## Profils joueurs (console) — module CRUD

Menu principal de la version console → **5) Gérer les profils joueurs (CRUD)** : *Ajouter*, *Afficher la liste*, *Rechercher*, *Modifier* (pseudo / niveau préféré),
*Supprimer*, et *Choisir le profil actif*. Le profil actif fournit le pseudo utilisé en jeu et son niveau préféré (proposé par défaut) ; à la fin de chaque partie console,
ses statistiques (parties, victoires, chkobbas, points) sont mises à jour et sauvegardées dans `chkobba_profiles.txt` (une ligne par profil, champs séparés par des tabulations).

| Classe | Rôle |
|---|---|
| `PlayerProfile` | nom (identifiant unique), pseudo, niveau préféré (1-4), parties, victoires, chkobbas, points ; encapsulation, constructeur, **constructeur par copie explicite**, affectation, destructeur, `operator==`, `operator<<` ; mutateurs qui refusent les valeurs invalides |
| `ProfileManager` | `std::vector<PlayerProfile>` + fichier : `addProfile`, `listProfiles`, `findProfile`, `updateProfile`, `deleteProfile` (+ `recordGame`) ; nom insensible à la casse, validation avant toute modification, sauvegarde après chaque changement |

`Card` et `Team` ont aussi un constructeur par copie explicite (copie profonde de la pile pour `Team`), une affectation et un `operator<<`.
Le moteur, le serveur et le client web ne dépendent pas des profils : seul le lobby console les utilise.

## Tests réalisés (et comment les relancer)

```bash
build/test_rules && build/test_net          # règles, décompte, copie (Card/Team/PlayerProfile), CRUD + persistance des profils, JSON, vecteurs RFC 6455
node tests/e2e_ws.mjs                       # serveur réel : tables privées, 4 joueurs, partie rapide, déconnexion, entrées invalides
python3 tests/ui_playwright.py              # Chromium réel : parties jouées à la souris, mobile, arabe, 2 navigateurs, chat
```
Le test navigateur a permis de trouver et corriger un vrai bug du serveur (index `poll` désaligné quand plusieurs connexions arrivent en même temps).

## Limites actuelles
* **Pas de comptes, de classement ni de statistiques en ligne** (il faudrait une base de données). La version console garde ses statistiques locales.
* **Pas de reconnexion** à une partie en cours : si on perd la connexion, un bot reprend la place.
* Niveaux de l'ordinateur : le Débutant est nettement plus faible, mais Moyen / Difficile / Expert sont proches (mesure : Expert bat Moyen ~59 %, Difficile ~55 %). Réglage dans `BotPlayer::evaluate()`.
* Pas d'image de cartes ni de sons (cartes dessinées en CSS). Langues : français, anglais, arabe ; ajouter le Tounsi = un bloc dans `web/i18n.js`.
* Windows : couche Winsock, `.cbp` et `.bat` écrits avec soin mais **jamais exécutés sous Windows** (seulement Linux). Pas de `.exe` pré-compilé. TLS à fournir par un tunnel/proxy.
* Le lien Internet passe par un tunnel tiers (Cloudflare, commande non testée ici) : le PC hôte doit rester allumé.
* Un client SFML/Qt natif est possible : le protocole JSON est indépendant du navigateur.
