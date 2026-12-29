#include "ui/sidebar_panel.h"

#include "ui/game_text.h"

namespace checkers {

namespace {

constexpr int kPad = 10;
// Marks whose turn it is with a shape, not only a highlight.
const wxString kTurnMarker = wxString::FromUTF8("\xE2\x96\xB6");

void call(const std::function<void()>& handler) {
    if (handler) {
        handler();
    }
}

}  // namespace

SidebarPanel::SidebarPanel(wxWindow* parent) : wxPanel(parent, wxID_ANY) {
    SetMinSize(wxSize(280, -1));

    auto* root = new wxBoxSizer(wxVERTICAL);

    root->Add(BuildPlayerRow(black_, "Black", "Player 1"),
              wxSizerFlags().Expand().Border(wxALL, kPad));
    root->Add(BuildPlayerRow(red_, "Red", "Player 2"),
              wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, kPad));

    status_ = new wxStaticText(this, wxID_ANY, "");
    wxFont statusFont = status_->GetFont();
    statusFont.SetWeight(wxFONTWEIGHT_BOLD);
    status_->SetFont(statusFont);
    root->Add(status_, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, kPad));

    root->Add(new wxStaticText(this, wxID_ANY, "Move history"),
              wxSizerFlags().Border(wxLEFT | wxRIGHT, kPad));
    history_ = new wxListBox(this, wxID_ANY);
    root->Add(history_, wxSizerFlags(1).Expand().Border(wxALL, kPad));

    auto* turnButtons = new wxBoxSizer(wxHORIZONTAL);
    undoButton_ = new wxButton(this, wxID_ANY, "Undo");
    redoButton_ = new wxButton(this, wxID_ANY, "Redo");
    turnButtons->Add(undoButton_, wxSizerFlags(1).Border(wxRIGHT, kPad / 2));
    turnButtons->Add(redoButton_, wxSizerFlags(1));
    root->Add(turnButtons, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT, kPad));

    auto* gameButtons = new wxBoxSizer(wxHORIZONTAL);
    auto* newGame = new wxButton(this, wxID_ANY, "New Game");
    auto* restart = new wxButton(this, wxID_ANY, "Restart");
    gameButtons->Add(newGame, wxSizerFlags(1).Border(wxRIGHT, kPad / 2));
    gameButtons->Add(restart, wxSizerFlags(1));
    root->Add(gameButtons, wxSizerFlags().Expand().Border(wxALL, kPad));

    SetSizer(root);

    newGame->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onNewGame_); });
    restart->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onRestart_); });
    undoButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onUndo_); });
    redoButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onRedo_); });
    black_.name->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { call(onNamesChanged_); });
    red_.name->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { call(onNamesChanged_); });
}

wxSizer* SidebarPanel::BuildPlayerRow(PlayerRow& row, const wxString& colorName,
                                      const wxString& defaultName) {
    auto* box = new wxBoxSizer(wxVERTICAL);

    auto* top = new wxBoxSizer(wxHORIZONTAL);
    row.marker = new wxStaticText(this, wxID_ANY, "");
    row.marker->SetMinSize(wxSize(18, -1));
    top->Add(row.marker, wxSizerFlags().CenterVertical());
    auto* colorLabel = new wxStaticText(this, wxID_ANY, colorName);
    colorLabel->SetMinSize(wxSize(44, -1));  // Aligns the name fields of both rows.
    top->Add(colorLabel, wxSizerFlags().CenterVertical().Border(wxRIGHT, kPad));
    row.name = new wxTextCtrl(this, wxID_ANY, defaultName);
    top->Add(row.name, wxSizerFlags(1).CenterVertical());
    box->Add(top, wxSizerFlags().Expand());

    row.captured = new wxStaticText(this, wxID_ANY, "");
    box->Add(row.captured, wxSizerFlags().Border(wxLEFT | wxTOP, 18));
    return box;
}

wxString SidebarPanel::PlayerName(Side side) const {
    const PlayerRow& row = side == Side::Black ? black_ : red_;
    wxString name = row.name->GetValue();
    name.Trim(true).Trim(false);
    if (name.empty()) {
        return sideName(side);
    }
    return name;
}

void SidebarPanel::SetState(const SidebarState& state) {
    status_->SetLabel(state.status);
    status_->Wrap(GetClientSize().GetWidth() - 2 * kPad);

    black_.marker->SetLabel(state.activeSide == Side::Black ? kTurnMarker : wxString());
    red_.marker->SetLabel(state.activeSide == Side::Red ? kTurnMarker : wxString());
    black_.captured->SetLabel(wxString::Format("Captured: %d", state.blackCaptured));
    red_.captured->SetLabel(wxString::Format("Captured: %d", state.redCaptured));

    history_->Freeze();
    history_->Clear();
    for (const wxString& line : state.history) {
        history_->Append(line);
    }
    if (history_->GetCount() > 0) {
        history_->EnsureVisible(static_cast<int>(history_->GetCount()) - 1);
    }
    history_->Thaw();

    undoButton_->Enable(state.canUndo);
    redoButton_->Enable(state.canRedo);
    Layout();
}

}  // namespace checkers
