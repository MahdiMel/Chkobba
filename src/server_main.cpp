#include <csignal>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "net/Server.h"
#include "net/Sock.h"

namespace {
Server* g_server = nullptr;
void onSignal(int) { if (g_server) g_server->stop(); }

bool hasIndex(const std::string& dir) { return std::ifstream(dir + "/index.html").good(); }

std::string dirOf(const char* path) {
    std::string p = path ? path : "";
    const size_t i = p.find_last_of("/\\");
    return i == std::string::npos ? "" : p.substr(0, i);
}

// Trouve le dossier "web" : fonctionne qu'on lance l'exe par double-clic (bin/Release/), depuis Code::Blocks
// (dossier du projet) ou depuis un terminal.
std::string findWebDir(const std::string& requested, bool explicitArg, const char* argv0) {
    if (explicitArg) return requested;
    std::vector<std::string> cand = {"web", "../web", "../../web"};
    const std::string d = dirOf(argv0);
    if (!d.empty())
        for (const char* rel : {"/web", "/../web", "/../../web", "/../../../web"}) cand.push_back(d + rel);
    for (const auto& c : cand)
        if (hasIndex(c)) return c;
    return requested;
}

// Adresse IP de ce PC sur le reseau local
std::string localIPv4() {
    socket_t s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == kInvalidSocket) return "";
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(53);
    inet_pton(AF_INET, "8.8.8.8", &to.sin_addr);
    std::string ip;
    if (connect(s, reinterpret_cast<sockaddr*>(&to), sizeof to) == 0) {
        sockaddr_in me{};
        socklen_t len = sizeof me;
        if (getsockname(s, reinterpret_cast<sockaddr*>(&me), &len) == 0) {
            char buf[INET_ADDRSTRLEN] = {0};
            if (inet_ntop(AF_INET, &me.sin_addr, buf, sizeof buf)) ip = buf;
        }
    }
    closeSocket(s);
    return ip;
}

void pauseWindow() {
#ifdef _WIN32
    const int rc = std::system("pause");
    (void)rc;
#endif
}

void openBrowser(const std::string& url) {
#ifdef _WIN32
    const std::string cmd = "start \"\" \"" + url + "\"";
#elif defined(__APPLE__)
    const std::string cmd = "open \"" + url + "\" >/dev/null 2>&1 &";
#else
    const std::string cmd = "xdg-open \"" + url + "\" >/dev/null 2>&1 &";
#endif
    const int rc = std::system(cmd.c_str());
    (void)rc;  // echec d'ouverture
}
}  // namespace

// Usage : chkobba_server [--port 8080] [--bind 0.0.0.0] [--web dossier] [--fill 15] [--open | --no-open]
//                        [--auto-exit N] [--no-pause]
// Sous Windows le navigateur s'ouvre tout seul (desactiver avec --no-open). Le port peut venir de PORT.
int main(int argc, char** argv) {
    NetInit netInit;
    Server::Options opt;
    bool explicitWeb = false;
    bool pauseOnError = true;  // Windows : garde la fenetre ouverte pour lire l'erreur (inutile en mode cache)
#ifdef _WIN32
    bool openIt = true;
#else
    bool openIt = false;
#endif
    if (const char* p = std::getenv("PORT")) opt.port = std::atoi(p);
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--port" && i + 1 < argc) opt.port = std::atoi(argv[++i]);
        else if (a == "--bind" && i + 1 < argc) opt.bind = argv[++i];
        else if (a == "--web" && i + 1 < argc) { opt.webDir = argv[++i]; explicitWeb = true; }
        else if (a == "--fill" && i + 1 < argc) opt.quickFillSeconds = std::atoi(argv[++i]);
        else if (a == "--auto-exit" && i + 1 < argc) opt.autoExitSeconds = std::atoi(argv[++i]);
        else if (a == "--no-pause") pauseOnError = false;
        else if (a == "--open") openIt = true;
        else if (a == "--no-open") openIt = false;
    }
    opt.webDir = findWebDir(opt.webDir, explicitWeb, argc > 0 ? argv[0] : nullptr);
    if (!hasIndex(opt.webDir)) {
        std::cerr << "ERREUR : dossier 'web' introuvable (cherche : " << opt.webDir << ").\n"
                  << "Le dossier 'web' doit rester a cote du dossier 'src' du projet.\n";
        if (pauseOnError) pauseWindow();
        return 1;
    }

    const std::string url = "http://localhost:" + std::to_string(opt.port);
    opt.onListening = [&] {
        std::cout << "==============================================================\n"
                  << "  CHKOBBA - serveur demarre\n"
                  << "  Vous (ce PC)            : " << url << "\n";
        const std::string ip = localIPv4();
        if (!ip.empty()) std::cout << "  Amis sur le meme Wi-Fi  : http://" << ip << ":" << opt.port << "\n";
        std::cout << "  Si Windows demande le pare-feu : cliquez 'Autoriser l'acces'.\n"
                  << "  Pour arreter : fermez cette fenetre (ou Ctrl+C).\n"
                  << "==============================================================" << std::endl;
        if (openIt) openBrowser(url);
    };

    Server server(opt);
    g_server = &server;
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    if (!server.run()) {
        std::cerr << "Impossible d'ouvrir le port " << opt.port << " : il est deja utilise (le jeu tourne peut-etre deja ?).\n"
                  << "Fermez l'autre fenetre du serveur, ou lancez avec --port 8081.\n";
        if (pauseOnError) pauseWindow();
        return 1;
    }
    std::cout << "Serveur arrete." << std::endl;
    return 0;
}
