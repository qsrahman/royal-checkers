#include "ui/new_game_dialog.h"

namespace checkers {

namespace {

constexpr int kTwoPlayers = 0;
constexpr int kVsComputer = 1;

}  // namespace

NewGameDialog::NewGameDialog(wxWindow* parent, const GameSetup& initial)
    : wxDialog(parent, wxID_ANY, "New Game") {
    const wxString modes[] = { "Two players on this computer", "Play against the computer" };
    const wxString sides[] = { "Black (moves first)", "Red" };
    const wxString levels[] = { "Easy", "Medium", "Hard" };

    mode_ = new wxRadioBox(this, wxID_ANY, "Mode", wxDefaultPosition, wxDefaultSize, 2, modes, 1,
                           wxRA_SPECIFY_COLS);
    side_ = new wxRadioBox(this, wxID_ANY, "You play", wxDefaultPosition, wxDefaultSize, 2, sides,
                           1, wxRA_SPECIFY_COLS);
    difficulty_ = new wxRadioBox(this, wxID_ANY, "Difficulty", wxDefaultPosition, wxDefaultSize, 3,
                                 levels, 3, wxRA_SPECIFY_COLS);

    if (initial.computer) {
        mode_->SetSelection(kVsComputer);
        // The human plays the side the computer does not.
        side_->SetSelection(initial.computer->side == Side::Red ? 0 : 1);
        difficulty_->SetSelection(static_cast<int>(initial.computer->difficulty));
    } else {
        mode_->SetSelection(kTwoPlayers);
        side_->SetSelection(0);
        difficulty_->SetSelection(static_cast<int>(Difficulty::Medium));
    }
    UpdateEnabled();
    mode_->Bind(wxEVT_RADIOBOX, [this](wxCommandEvent&) { UpdateEnabled(); });

    auto* layout = new wxBoxSizer(wxVERTICAL);
    layout->Add(mode_, wxSizerFlags().Expand().Border(wxALL, 12));
    layout->Add(side_, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, 12));
    layout->Add(difficulty_, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, 12));
    layout->Add(CreateStdDialogButtonSizer(wxOK | wxCANCEL),
                wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, 12));
    SetSizerAndFit(layout);
    CentreOnParent();
}

void NewGameDialog::UpdateEnabled() {
    const bool vsComputer = mode_->GetSelection() == kVsComputer;
    side_->Enable(vsComputer);
    difficulty_->Enable(vsComputer);
}

GameSetup NewGameDialog::setup() const {
    GameSetup result;
    if (mode_->GetSelection() == kVsComputer) {
        const Side human = side_->GetSelection() == 0 ? Side::Black : Side::Red;
        result.computer = ComputerOpponent{ human == Side::Black ? Side::Red : Side::Black,
                                            static_cast<Difficulty>(difficulty_->GetSelection()) };
    }
    return result;
}

}  // namespace checkers
