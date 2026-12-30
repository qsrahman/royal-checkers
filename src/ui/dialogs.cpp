#include "ui/dialogs.h"

#include <vector>

#include "ui/game_text.h"

namespace checkers {

namespace {

constexpr int kTwoPlayers = 0;
constexpr int kVsComputer = 1;

constexpr int kPad = 8;

// A table of text cells: the first row and column are headings.
wxSizer* makeTable(wxWindow* parent, int columns, const std::vector<std::vector<wxString>>& rows) {
    auto* grid = new wxFlexGridSizer(columns, kPad, 2 * kPad);
    for (std::size_t row = 0; row < rows.size(); ++row) {
        for (std::size_t column = 0; column < rows[row].size(); ++column) {
            auto* cell = new wxStaticText(parent, wxID_ANY, rows[row][column]);
            if (row == 0 || column == 0) {
                cell->SetFont(cell->GetFont().Bold());
            }
            grid->Add(cell, wxSizerFlags().Align(column == 0 ? wxALIGN_LEFT : wxALIGN_RIGHT));
        }
    }
    return grid;
}

std::vector<wxString> computerRow(const wxString& label, const ComputerRecord& record) {
    return { label, wxString::Format("%d", record.games()), wxString::Format("%d", record.wins),
             wxString::Format("%d", record.losses), wxString::Format("%d", record.draws) };
}

}  // namespace

// ---- New game ----

NewGameDialog::NewGameDialog(wxWindow* parent, bool vsComputer, const ComputerOpponent& opponent)
    : wxDialog(parent, wxID_ANY, "New Game") {
    const wxString modes[] = { "Two players on this computer", "Play against the computer" };
    const wxString sides[] = { "Black (moves first)", "Red" };
    const wxString levels[] = { difficultyName(Difficulty::Easy),
                                difficultyName(Difficulty::Medium),
                                difficultyName(Difficulty::Hard) };

    mode_ = new wxRadioBox(this, wxID_ANY, "Mode", wxDefaultPosition, wxDefaultSize, 2, modes, 1,
                           wxRA_SPECIFY_COLS);
    side_ = new wxRadioBox(this, wxID_ANY, "You play", wxDefaultPosition, wxDefaultSize, 2, sides,
                           1, wxRA_SPECIFY_COLS);
    difficulty_ = new wxRadioBox(this, wxID_ANY, "Difficulty", wxDefaultPosition, wxDefaultSize, 3,
                                 levels, 3, wxRA_SPECIFY_COLS);

    mode_->SetSelection(vsComputer ? kVsComputer : kTwoPlayers);
    // The human plays the side the computer does not.
    side_->SetSelection(opponent.side == Side::Red ? 0 : 1);
    difficulty_->SetSelection(static_cast<int>(opponent.difficulty));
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
        result.computer = ComputerOpponent{ opponentOf(human),
                                            static_cast<Difficulty>(difficulty_->GetSelection()) };
    }
    return result;
}

// ---- Settings ----

SettingsDialog::SettingsDialog(wxWindow* parent, const Settings& current,
                               std::function<void(const Settings&)> preview)
    : wxDialog(parent, wxID_ANY, "Settings"), preview_(std::move(preview)) {
    mute_ = new wxCheckBox(this, wxID_ANY, "Mute sound");
    mute_->SetValue(current.soundMuted);
    volume_ = new wxSlider(this, wxID_ANY, current.soundVolume, 0, kMaxVolume, wxDefaultPosition,
                           wxSize(260, -1));

    auto* volumeRow = new wxBoxSizer(wxHORIZONTAL);
    volumeRow->Add(new wxStaticText(this, wxID_ANY, "Volume"),
                   wxSizerFlags().CenterVertical().Border(wxRIGHT, 10));
    volumeRow->Add(volume_, wxSizerFlags(1).CenterVertical());

    auto* box = new wxStaticBoxSizer(wxVERTICAL, this, "Sound");
    box->Add(mute_, wxSizerFlags().Border(wxALL, 8));
    box->Add(volumeRow, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, 8));

    auto* layout = new wxBoxSizer(wxVERTICAL);
    layout->Add(box, wxSizerFlags().Expand().Border(wxALL, 12));
    layout->Add(CreateStdDialogButtonSizer(wxOK | wxCANCEL),
                wxSizerFlags().Expand().Border(wxALL, 12));
    SetSizerAndFit(layout);
    UpdateEnabled();

    mute_->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { UpdateEnabled(); });
    // Fires when the slider is released or moved with the keyboard, not continuously while it
    // is dragged, so the sample plays once per choice.
    volume_->Bind(wxEVT_SCROLL_CHANGED, [this](wxScrollEvent& event) {
        if (preview_) {
            preview_(settings());
        }
        event.Skip();
    });
}

Settings SettingsDialog::settings() const {
    Settings result;
    result.soundMuted = mute_->GetValue();
    result.soundVolume = volume_->GetValue();
    return result;
}

void SettingsDialog::UpdateEnabled() {
    volume_->Enable(!mute_->GetValue());
}

// ---- Statistics ----

StatisticsDialog::StatisticsDialog(wxWindow* parent, const Statistics& statistics)
    : wxDialog(parent, wxID_ANY, "Statistics") {
    auto* computer = new wxStaticBoxSizer(wxVERTICAL, this, "Against the computer (your results)");
    computer->Add(makeTable(computer->GetStaticBox(), 5,
                            { { "", "Games", "Won", "Lost", "Drawn" },
                              computerRow(difficultyName(Difficulty::Easy),
                                          statistics.vsComputer(Difficulty::Easy)),
                              computerRow(difficultyName(Difficulty::Medium),
                                          statistics.vsComputer(Difficulty::Medium)),
                              computerRow(difficultyName(Difficulty::Hard),
                                          statistics.vsComputer(Difficulty::Hard)),
                              computerRow("All", statistics.totalVsComputer()) }),
                  wxSizerFlags().Border(wxALL, kPad));

    auto* local = new wxStaticBoxSizer(wxVERTICAL, this, "Two players");
    local->Add(makeTable(local->GetStaticBox(), 5,
                         { { "", "Games", "Black won", "Red won", "Drawn" },
                           { "All", wxString::Format("%d", statistics.local.games()),
                             wxString::Format("%d", statistics.local.blackWins),
                             wxString::Format("%d", statistics.local.redWins),
                             wxString::Format("%d", statistics.local.draws) } }),
               wxSizerFlags().Border(wxALL, kPad));

    auto* overall = new wxStaticBoxSizer(wxVERTICAL, this, "Overall");
    overall->Add(makeTable(overall->GetStaticBox(), 2,
                           { { "Games played", wxString::Format("%d", statistics.totalGames()) },
                             { "Drawn", wxString::Format("%d", statistics.totalDraws()) } }),
                 wxSizerFlags().Border(wxALL, kPad));

    auto* layout = new wxBoxSizer(wxVERTICAL);
    layout->Add(computer, wxSizerFlags().Expand().Border(wxALL, kPad));
    layout->Add(local, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, kPad));
    layout->Add(overall, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, kPad));
    layout->Add(CreateStdDialogButtonSizer(wxOK), wxSizerFlags().Expand().Border(wxALL, kPad));
    SetSizerAndFit(layout);
}

}  // namespace checkers
