#include "Console.h"
#include <chrono>
#include <iostream>
#include <thread>
#include "Lang.h"
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

Console::Console(bool color) : color_(color) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);  // UTF-8
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode)) SetConsoleMode(h, mode | 0x0004);  // ANSI colors
#endif
}

void Console::delay() const {
    if (delayMs_ > 0) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs_));
}

void Console::print(const std::string& s) const { std::cout << s << std::flush; }
void Console::println(const std::string& s) const { std::cout << s << '\n'; }

void Console::title(const std::string& s) const {
    println();
    println(paint("==================== " + s + " ====================", "1;36"));
}

std::string Console::paint(const std::string& s, const char* ansi) const {
    if (!color_) return s;
    return std::string("\033[") + ansi + "m" + s + "\033[0m";
}

std::string Console::cards(const std::vector<Card>& cs, const char* sep) const {
    std::string out;
    for (size_t i = 0; i < cs.size(); ++i) {
        if (i) out += sep;
        out += card(cs[i]);
    }
    return out;
}

std::string Console::readLine(const std::string& prompt) const {
    print(prompt);
    std::string line;
    if (!std::getline(std::cin, line)) throw QuitRequested{};
    return line;
}

int Console::readInt(const std::string& prompt, int lo, int hi) const {
    while (true) {
        std::string line = readLine(prompt + " [" + std::to_string(lo) + "-" + std::to_string(hi) + "] > ");
        if (line == "q" || line == "Q") throw QuitRequested{};
        try {
            size_t used = 0;
            int v = std::stoi(line, &used);
            if (used == line.size() && v >= lo && v <= hi) return v;
        } catch (...) {
        }
        println(tr(Text::InvalidInput));
    }
}

int Console::readIntOr(const std::string& prompt, int lo, int hi, int def) const {
    while (true) {
        std::string line = readLine(prompt + " [" + std::to_string(lo) + "-" + std::to_string(hi) + ", Enter=" +
                                    std::to_string(def) + "] > ");
        if (line.empty()) return def;
        if (line == "q" || line == "Q") throw QuitRequested{};
        try {
            size_t used = 0;
            int v = std::stoi(line, &used);
            if (used == line.size() && v >= lo && v <= hi) return v;
        } catch (...) {
        }
        println(tr(Text::InvalidInput));
    }
}

void Console::pause() const { readLine(tr(Text::PressEnter) + " "); }

void Console::showTable(const Table& t) const {
    println(paint("  " + tr(Text::TableLabel) + ": ", "1;32") +
            (t.empty() ? tr(Text::Empty) : cards(t.cards(), "  ")));
}

void Console::showHandNumbered(const std::vector<Card>& hand) const {
    std::string s = "  " + tr(Text::YourHand) + ":  ";
    for (size_t i = 0; i < hand.size(); ++i) s += "[" + std::to_string(i + 1) + "] " + card(hand[i]) + "   ";
    println(paint(s, "1"));
}

void Console::showScoreBoard(const std::vector<Team>& teams, int target) const {
    std::string s = tr(Text::Scores) + " (" + tr(Text::Goal) + " " + std::to_string(target) + ") :  ";
    for (size_t i = 0; i < teams.size(); ++i) {
        if (i) s += "  |  ";
        s += teams[i].name() + " " + std::to_string(teams[i].score());
    }
    println(bold(s));
}

void Console::showRoundSummary(const std::vector<Team>& teams, const std::array<RoundScore, 2>& rs) const {
    title(tr(Text::RoundSummary));
    for (size_t i = 0; i < 2; ++i) {
        const Team& t = teams[i];
        println(bold(t.name()) + "  (" + std::to_string(t.countCards()) + " " + tr(Text::CardsWord) + ", " +
                std::to_string(t.countDiamonds()) + " " + tr(Text::DiamondsWord) + ", " +
                std::to_string(t.countSevens()) + " " + tr(Text::SevensWord) + ", " +
                std::to_string(t.countSixes()) + " " + tr(Text::SixesWord) + ")");
        println("   " + tr(Text::Karta) + " " + std::to_string(rs[i].karta) + " | " + tr(Text::Dineri) + " " +
                std::to_string(rs[i].dineri) + " | " + tr(Text::Bermila) + " " + std::to_string(rs[i].bermila) +
                " | " + tr(Text::Hayya) + " " + std::to_string(rs[i].hayya) + " | " + tr(Text::ChkobbaWord) +
                " " + std::to_string(rs[i].chkobba) + "   =>  +" + std::to_string(rs[i].total()));
    }
}
