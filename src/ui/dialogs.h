#pragma once

#include <wx/wx.h>

#include <functional>

#include "storage/settings.h"
#include "storage/statistics.h"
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

// Edits the sound settings. Nothing is applied until OK; moving the volume slider plays a sample
// through `preview` so the new level can be heard first.
class SettingsDialog : public wxDialog {
public:
    SettingsDialog(wxWindow* parent, const Settings& current,
                   std::function<void(const Settings&)> preview);

    Settings settings() const;

private:
    void UpdateEnabled();

    wxCheckBox* mute_;
    wxSlider* volume_;
    std::function<void(const Settings&)> preview_;
};

// Shows the statistics: results against the computer by difficulty, local games, and overall
// totals. Read-only.
class StatisticsDialog : public wxDialog {
public:
    StatisticsDialog(wxWindow* parent, const Statistics& statistics);
};

}  // namespace checkers
