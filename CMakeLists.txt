cmake_minimum_required(VERSION 3.10)
project(Chkobba LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
find_package(Threads REQUIRED)

# --- coeur du jeu (sans aucune entree/sortie) ---
add_library(chkobba_core STATIC
  src/PlayerProfile.cpp src/ProfileManager.cpp
  src/Card.cpp src/Deck.cpp src/Table.cpp src/Rules.cpp src/Team.cpp src/Scoring.cpp
  src/Player.cpp src/BotPlayer.cpp src/Round.cpp src/Game.cpp src/GameSetup.cpp
  src/HumanPlayer.cpp src/ConsoleObserver.cpp src/Lobby.cpp src/Console.cpp src/Lang.cpp src/Stats.cpp)
target_include_directories(chkobba_core PUBLIC src)
target_link_libraries(chkobba_core PUBLIC Threads::Threads)
if(MSVC)
  target_compile_options(chkobba_core PUBLIC /W4 /utf-8)
else()
  target_compile_options(chkobba_core PUBLIC -Wall -Wextra)
endif()

# --- couche reseau (JSON, WebSocket, serveur, tables en ligne) ---
add_library(chkobba_net STATIC
  src/net/Json.cpp src/net/WsCrypto.cpp src/net/WebSocket.cpp src/net/Client.cpp
  src/net/RemotePlayer.cpp src/net/OnlineTable.cpp src/net/NetObserver.cpp src/net/Server.cpp)
target_link_libraries(chkobba_net PUBLIC chkobba_core)
if(WIN32)
  target_link_libraries(chkobba_net PUBLIC ws2_32)
endif()

add_executable(chkobba src/main.cpp)                  # version console
target_link_libraries(chkobba chkobba_core)
add_executable(chkobba_server src/server_main.cpp)    # serveur en ligne + page web
target_link_libraries(chkobba_server chkobba_net)

enable_testing()
add_executable(test_rules tests/test_rules.cpp)
target_link_libraries(test_rules chkobba_core)
if(NOT MSVC)
  target_compile_options(test_rules PRIVATE -UNDEBUG)  # sinon assert() est desactive en Release
else()
  target_compile_options(test_rules PRIVATE /UNDEBUG)
endif()
add_test(NAME rules COMMAND test_rules)
add_executable(test_net tests/test_net.cpp)
target_link_libraries(test_net chkobba_net)
if(NOT MSVC)
  target_compile_options(test_net PRIVATE -UNDEBUG)
else()
  target_compile_options(test_net PRIVATE /UNDEBUG)
endif()
add_test(NAME net COMMAND test_net)
