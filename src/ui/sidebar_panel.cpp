#include "ui/sidebar_panel.h"

#include <wx/statline.h>

#include "ui/game_text.h"

namespace checkers {

namespace {

constexpr int kPad = 10;
constexpr int kNumberColumnWidth = 40;
// Characters, so at most 160 bytes of UTF-8: always within what a save file accepts.
constexpr int kMaxNameLength = 40;
// Marks whose turn it is with a shape, not only a highlight.
const wxString kTurnMarker = wxString::FromUTF8("\xE2\x96\xB6");

void call(const std::function<void()>& handler) {
    if (handler) {
        handler();
    }
}

wxFont withWeight(wxFont font, wxFontWeight weight) {
    font.SetWeight(weight);
    return font;
}

wxString defaultName(Side side) {
    return side == Side::Black ? "Player 1" : "Player 2";
}

}  // namespace

SidebarPanel::SidebarPanel(wxWindow* parent) : wxPanel(parent, wxID_ANY) {
    SetMinSize(wxSize(280, -1));

    auto* root = new wxBoxSizer(wxVERTICAL);

    root->Add(BuildPlayerRow(black_, Side::Black), wxSizerFlags().Expand().Border(wxALL, kPad));
    root->Add(BuildPlayerRow(red_, Side::Red),
              wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, kPad));

    root->Add(new wxStaticLine(this), wxSizerFlags().Expand());

    status_ = new wxStaticText(this, wxID_ANY, "");
    wxFont statusFont = withWeight(status_->GetFont(), wxFONTWEIGHT_BOLD);
    statusFont.MakeLarger();
    status_->SetFont(statusFont);
    root->Add(status_, wxSizerFlags().Expand().Border(wxALL, kPad));

    root->Add(new wxStaticLine(this), wxSizerFlags().Expand());

    auto* historyLabel = new wxStaticText(this, wxID_ANY, "Move history");
    historyLabel->SetFont(withWeight(historyLabel->GetFont(), wxFONTWEIGHT_BOLD));
    root->Add(historyLabel, wxSizerFlags().Border(wxLEFT | wxRIGHT | wxTOP, kPad));

    history_ = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                              wxLC_REPORT | wxLC_SINGLE_SEL);
    history_->InsertColumn(0, "#");
    history_->InsertColumn(1, "Black");
    history_->InsertColumn(2, "Red");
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

    history_->Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
        FitHistoryColumns();
        event.Skip();
    });
    newGame->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onNewGame_); });
    restart->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onRestart_); });
    undoButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onUndo_); });
    redoButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onRedo_); });
    black_.name->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { call(onNamesChanged_); });
    red_.name->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { call(onNamesChanged_); });
}

wxSizer* SidebarPanel::BuildPlayerRow(PlayerRow& row, Side side) {
    auto* box = new wxBoxSizer(wxVERTICAL);

    auto* top = new wxBoxSizer(wxHORIZONTAL);
    row.marker = new wxStaticText(this, wxID_ANY, "");
    row.marker->SetMinSize(wxSize(18, -1));
    top->Add(row.marker, wxSizerFlags().CenterVertical());
    row.color = new wxStaticText(this, wxID_ANY, sideName(side));
    row.color->SetMinSize(wxSize(44, -1));  // Aligns the name fields of both rows.
    top->Add(row.color, wxSizerFlags().CenterVertical().Border(wxRIGHT, kPad));
    row.name = new wxTextCtrl(this, wxID_ANY, defaultName(side));
    row.name->SetMaxLength(kMaxNameLength);
    top->Add(row.name, wxSizerFlags(1).CenterVertical());
    box->Add(top, wxSizerFlags().Expand());

    row.captured = new wxStaticText(this, wxID_ANY, "");
    box->Add(row.captured, wxSizerFlags().Border(wxLEFT | wxTOP, 18));
    return box;
}

void SidebarPanel::SetActive(PlayerRow& row, bool active) {
    row.marker->SetLabel(active ? kTurnMarker : wxString());
    row.color->SetFont(
        withWeight(row.color->GetFont(), active ? wxFONTWEIGHT_BOLD : wxFONTWEIGHT_NORMAL));
}

void SidebarPanel::FitHistoryColumns() {
    // Leave room for a vertical scroll bar so the last column is never cut off.
    const int available = history_->GetClientSize().GetWidth() - kNumberColumnWidth -
                          wxSystemSettings::GetMetric(wxSYS_VSCROLL_X, this);
    const int moveWidth = available > 0 ? available / 2 : 0;
    history_->SetColumnWidth(0, kNumberColumnWidth);
    history_->SetColumnWidth(1, moveWidth);
    history_->SetColumnWidth(2, moveWidth);
}

void SidebarPanel::SetComputerPlayer(std::optional<Side> side, const wxString& label) {
    // ChangeValue, unlike SetValue, does not report a name change: the owner redraws itself.
    for (const Side candidate : { Side::Black, Side::Red }) {
        PlayerRow& row = RowFor(candidate);
        if (side == candidate) {
            row.name->ChangeValue(label);
            row.name->Enable(false);
        } else if (computerSide_ == candidate) {
            row.name->ChangeValue(defaultName(candidate));
            row.name->Enable(true);
        }
    }
    computerSide_ = side;
}

wxString SidebarPanel::NameText(Side side) const {
    return (side == Side::Black ? black_ : red_).name->GetValue();
}

void SidebarPanel::SetNameText(Side side, const wxString& text) {
    // ChangeValue does not report a name change: the owner redraws itself.
    // A hand-edited save can hold a longer name than can be typed; SetMaxLength only limits typing.
    RowFor(side).name->ChangeValue(text.Left(kMaxNameLength));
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

    SetActive(black_, state.activeSide == Side::Black);
    SetActive(red_, state.activeSide == Side::Red);
    black_.captured->SetLabel(wxString::Format("Captured: %d", state.blackCaptured));
    red_.captured->SetLabel(wxString::Format("Captured: %d", state.redCaptured));

    history_->Freeze();
    history_->DeleteAllItems();
    long index = 0;
    for (const HistoryRow& row : state.history) {
        history_->InsertItem(index, row.number);
        history_->SetItem(index, 1, row.black);
        history_->SetItem(index, 2, row.red);
        ++index;
    }
    if (index > 0) {
        history_->EnsureVisible(index - 1);
    }
    history_->Thaw();

    undoButton_->Enable(state.canUndo);
    redoButton_->Enable(state.canRedo);
    Layout();
}

}  // namespace checkers
