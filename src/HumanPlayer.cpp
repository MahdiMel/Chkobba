#include "HumanPlayer.h"
#include "Lang.h"
#include "Rules.h"

Move HumanPlayer::chooseMove(const PlayerView& v) {
    ui_.println();
    ui_.showHandNumbered(v.hand);
    int idx = ui_.readInt(tr(Text::ChooseCard), 1, static_cast<int>(v.hand.size())) - 1;
    Move m{v.hand[idx], {}};

    auto options = Rules::captureOptions(m.played, v.table);
    if (options.empty()) {
        ui_.println(tr(Text::NoCapture));
    } else if (options.size() == 1) {
        m.captured = options[0];
    } else {
        ui_.println(tr(Text::ChooseCapture));
        for (size_t i = 0; i < options.size(); ++i)
            ui_.println("   " + std::to_string(i + 1) + ") " + ui_.cards(options[i]));
        int c = ui_.readInt(tr(Text::YourChoice), 1, static_cast<int>(options.size()));
        m.captured = options[c - 1];
    }
    return m;
}

bool HumanPlayer::keepCutCard(const Card&) {
    return ui_.readInt(tr(Text::AskKeepCut), 1, 2) == 1;
}
