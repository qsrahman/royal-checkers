#pragma once

#include <wx/wx.h>

#include "ui/game_setup.h"

namespace checkers {

// Asks how the next game is played: against another person or the computer, and in the second
// case which side the human plays and how strong the computer is.
class NewGameDialog : public wxDialog {
public:
    // Preselects the mode and, for a game against the computer, the opponent.
    NewGameDialog(wxWindow* parent, bool vsComputer, const ComputerOpponent& opponent);

    GameSetup setup() const;

private:
    void UpdateEnabled();

    wxRadioBox* mode_;
    wxRadioBox* side_;
    wxRadioBox* difficulty_;
};

}  // namespace checkers
