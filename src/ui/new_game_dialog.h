#pragma once

#include <wx/wx.h>

#include "ui/game_setup.h"

namespace checkers {

// Asks how the next game is played: against another person or the computer, and in the second
// case which side the human plays and how strong the computer is.
class NewGameDialog : public wxDialog {
public:
    // `initial` preselects the choices; with no computer it falls back to a human playing
    // Black against Medium.
    NewGameDialog(wxWindow* parent, const GameSetup& initial);

    GameSetup setup() const;

private:
    void UpdateEnabled();

    wxRadioBox* mode_;
    wxRadioBox* side_;
    wxRadioBox* difficulty_;
};

}  // namespace checkers
