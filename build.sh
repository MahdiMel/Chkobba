#!/bin/sh
# Compile le jeu console + le serveur en ligne sans CMake.
# Usage : ./build.sh [dossier_sortie] [server]      ("server" = ne compiler que le serveur, plus rapide)
set -e
OUT=${1:-build}
mkdir -p "$OUT"
CORE="src/PlayerProfile.cpp src/ProfileManager.cpp src/Card.cpp src/Deck.cpp src/Table.cpp src/Rules.cpp src/Team.cpp src/Scoring.cpp src/Player.cpp src/HumanPlayer.cpp src/BotPlayer.cpp src/Round.cpp src/Game.cpp src/Lobby.cpp src/Console.cpp src/Lang.cpp src/Stats.cpp src/ConsoleObserver.cpp src/GameSetup.cpp"
NET="src/net/Json.cpp src/net/WsCrypto.cpp src/net/WebSocket.cpp src/net/Client.cpp src/net/RemotePlayer.cpp src/net/OnlineTable.cpp src/net/NetObserver.cpp src/net/Server.cpp"
FLAGS="-std=c++17 -Wall -Wextra -O2 -pthread -Isrc"
if [ "$2" = "server" ]; then
    g++ $FLAGS $CORE $NET src/server_main.cpp -o "$OUT/chkobba_server"
    echo "OK -> $OUT/chkobba_server"
    exit 0
fi
g++ $FLAGS $CORE src/main.cpp -o "$OUT/chkobba"
g++ $FLAGS $CORE $NET src/server_main.cpp -o "$OUT/chkobba_server"
g++ $FLAGS $CORE tests/test_rules.cpp -o "$OUT/test_rules"
g++ $FLAGS src/net/Json.cpp src/net/WsCrypto.cpp src/net/WebSocket.cpp tests/test_net.cpp -o "$OUT/test_net"
echo "OK -> $OUT/chkobba  $OUT/chkobba_server  (tests: $OUT/test_rules, $OUT/test_net)"
