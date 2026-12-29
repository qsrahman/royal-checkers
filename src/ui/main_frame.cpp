#include "ui/main_frame.h"

#include "ui/game_text.h"

namespace checkers {

namespace {

wxString sideName(Side side) {
    return side == Side::Red ? "Red" : "Black";
}

}  // namespace

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "Royal Checkers", wxDefaultPosition, wxSize(1000, 660)),
      boardPanel_(new BoardPanel(this)),
      sidebar_(new SidebarPanel(this)) {
    SetMinSize(wxSize(700, 480));

    auto* layout = new wxBoxSizer(wxHORIZONTAL);
    layout->Add(boardPanel_, wxSizerFlags(1).Expand());
    layout->Add(sidebar_, wxSizerFlags().Expand());
    SetSizer(layout);

    boardPanel_->SetSquareClickHandler([this](Square square) { OnSquareClicked(square); });
    sidebar_->SetUndoHandler([this] { OnUndo(); });
    sidebar_->SetRedoHandler([this] { OnRedo(); });
    sidebar_->SetNewGameHandler([this] { StartNewGame(); });
    sidebar_->SetRestartHandler([this] { StartNewGame(); });
    sidebar_->SetNamesChangedHandler([this] { RefreshView(); });

    RefreshView();
    Centre();
}

void MainFrame::OnSquareClicked(Square square) {
    if (selector_.click(game_, square) == MoveSelector::Outcome::Completed) {
        game_.playMove(selector_.completedMove());
    }
    RefreshView();
}

void MainFrame::OnUndo() {
    // A partly chosen multi-jump is not a turn yet, so Undo first takes it back.
    if (selector_.isMidJump()) {
        selector_.reset();
    } else if (game_.undo()) {
        selector_.reset();
    }
    RefreshView();
}

void MainFrame::OnRedo() {
    if (game_.redo()) {
        selector_.reset();
    }
    RefreshView();
}

void MainFrame::StartNewGame() {
    const bool inProgress =
        game_.status() == GameStatus::Ongoing && (game_.canUndo() || game_.canRedo());
    if (inProgress && wxMessageBox("Abandon the game in progress?", "Royal Checkers",
                                   wxYES_NO | wxICON_QUESTION, this) != wxYES) {
        return;
    }
    game_ = Game();
    selector_.reset();
    RefreshView();
}

wxString MainFrame::StatusText(const BoardHighlights& highlights) const {
    switch (game_.status()) {
        case GameStatus::RedWins:
            return sidebar_->PlayerName(Side::Red) + " (Red) wins";
        case GameStatus::BlackWins:
            return sidebar_->PlayerName(Side::Black) + " (Black) wins";
        case GameStatus::Draw:
            return "Draw";
        case GameStatus::Ongoing:
            break;
    }

    const Side side = game_.sideToMove();
    wxString text = sidebar_->PlayerName(side) + " (" + sideName(side) + ") to move";
    if (selector_.isMidJump()) {
        text += ": continue the jump";
    } else if (!highlights.mustCapture.empty()) {
        text += ": capture required";
    }
    return text;
}

void MainFrame::RefreshView() {
    const BoardHighlights highlights = selector_.highlights(game_);
    boardPanel_->SetView(selector_.displayBoard(game_), highlights);

    SidebarState state;
    state.status = StatusText(highlights);
    if (game_.status() == GameStatus::Ongoing) {
        state.activeSide = game_.sideToMove();
    }
    state.blackCaptured = piecesCapturedBy(game_.board(), Side::Black);
    state.redCaptured = piecesCapturedBy(game_.board(), Side::Red);

    int ply = 1;
    for (const HistoryEntry& entry : game_.moveHistory()) {
        state.history.push_back(
            wxString::Format("%d. %s  %s", ply++, sideName(entry.side), describeMove(entry.move)));
    }
    state.canUndo = game_.canUndo() || selector_.isMidJump();
    state.canRedo = game_.canRedo() && !selector_.isMidJump();
    sidebar_->SetState(state);
}

}  // namespace checkers
