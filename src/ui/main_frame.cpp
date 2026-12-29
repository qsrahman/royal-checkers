#include "ui/main_frame.h"

namespace checkers {

namespace {

wxString statusText(const Game& game, const MoveSelector& selector, const BoardHighlights& hints) {
    switch (game.status()) {
        case GameStatus::RedWins:
            return "Red wins";
        case GameStatus::BlackWins:
            return "Black wins";
        case GameStatus::Draw:
            return "Draw";
        case GameStatus::Ongoing:
            break;
    }

    const wxString side = game.sideToMove() == Side::Red ? "Red" : "Black";
    if (selector.isMidJump()) {
        return side + " to move: continue the jump";
    }
    if (!hints.mustCapture.empty()) {
        return side + " to move: capture required";
    }
    return side + " to move";
}

}  // namespace

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "Royal Checkers", wxDefaultPosition, wxSize(960, 640)),
      boardPanel_(new BoardPanel(this)) {
    SetMinSize(wxSize(480, 400));
    CreateStatusBar();
    boardPanel_->SetSquareClickHandler([this](Square square) { OnSquareClicked(square); });
    RefreshView();
    Centre();
}

void MainFrame::OnSquareClicked(Square square) {
    if (selector_.click(game_, square) == MoveSelector::Outcome::Completed) {
        game_.playMove(selector_.completedMove());
    }
    RefreshView();
}

void MainFrame::RefreshView() {
    const BoardHighlights highlights = selector_.highlights(game_);
    boardPanel_->SetView(selector_.displayBoard(game_), highlights);
    SetStatusText(statusText(game_, selector_, highlights));
}

}  // namespace checkers
