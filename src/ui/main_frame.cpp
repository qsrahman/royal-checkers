#include "ui/main_frame.h"

#include "ui/game_text.h"

namespace checkers {

namespace {

enum MenuId { kRestartId = wxID_HIGHEST + 1, kShowSquareNumbersId };

// What the worker thread hands to the UI thread.
struct AiReply {
    std::uint64_t token;
    SearchResult result;
};

wxDEFINE_EVENT(kAiResultEvent, wxThreadEvent);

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

    BuildMenuBar();

    boardPanel_->SetSquareClickHandler([this](Square square) { OnSquareClicked(square); });
    boardPanel_->SetClickableQuery(
        [this](Square square) { return selector_.isActionable(game_, square); });
    sidebar_->SetUndoHandler([this] { OnUndo(); });
    sidebar_->SetRedoHandler([this] { OnRedo(); });
    sidebar_->SetNewGameHandler([this] { StartNewGame(); });
    sidebar_->SetRestartHandler([this] { StartNewGame(); });
    sidebar_->SetNamesChangedHandler([this] { RefreshView(); });

    // The callback runs on the worker thread, where only queueing an event is safe.
    aiWorker_ = std::make_unique<AiWorker>([this](std::uint64_t token, SearchResult result) {
        auto* event = new wxThreadEvent(kAiResultEvent);
        event->SetPayload(AiReply{ token, std::move(result) });
        wxQueueEvent(this, event);
    });
    Bind(kAiResultEvent, &MainFrame::OnAiResult, this);

    RefreshView();
    Centre();
}

MainFrame::~MainFrame() {
    aiWorker_.reset();
}

void MainFrame::BuildMenuBar() {
    auto* game = new wxMenu;
    game->Append(wxID_NEW, "&New Game\tCtrl+N");
    game->Append(kRestartId, "&Restart Game\tCtrl+R");
    game->AppendSeparator();
    game->Append(wxID_UNDO, "&Undo\tCtrl+Z");
    game->Append(wxID_REDO, "&Redo\tCtrl+Shift+Z");
    game->AppendSeparator();
    game->Append(wxID_EXIT);

    auto* view = new wxMenu;
    view->AppendCheckItem(kShowSquareNumbersId, "Show &Square Numbers");

    auto* bar = new wxMenuBar;
    bar->Append(game, "&Game");
    bar->Append(view, "&View");
    SetMenuBar(bar);

    Bind(wxEVT_MENU, [this](wxCommandEvent&) { StartNewGame(); }, wxID_NEW);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { StartNewGame(); }, kRestartId);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OnUndo(); }, wxID_UNDO);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OnRedo(); }, wxID_REDO);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
    Bind(
        wxEVT_MENU,
        [this](wxCommandEvent& event) { boardPanel_->SetShowSquareNumbers(event.IsChecked()); },
        kShowSquareNumbersId);
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& event) { event.Enable(CanUndo()); }, wxID_UNDO);
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& event) { event.Enable(CanRedo()); }, wxID_REDO);
}

bool MainFrame::CanUndo() const {
    return game_.canUndo() || selector_.isMidJump();
}

bool MainFrame::CanRedo() const {
    return game_.canRedo() && !selector_.isMidJump();
}

void MainFrame::OnSquareClicked(Square square) {
    boardPanel_->FinishSlide();

    // Captured before the click: the board as shown and where the piece being moved stands,
    // so the final hop of a turn can be slid into place.
    const Board shownBefore = selector_.displayBoard(game_);
    const std::optional<Square> pieceSquare = selector_.highlights(game_).selected;

    if (selector_.click(game_, square) != MoveSelector::Outcome::Completed) {
        RefreshView();
        return;
    }
    game_.playMove(selector_.completedMove());
    OnGameChanged();
    if (pieceSquare.has_value()) {
        boardPanel_->StartSlide(shownBefore, { *pieceSquare, square }, [this] { OnMoveShown(); });
    } else {
        OnMoveShown();
    }
}

void MainFrame::OnUndo() {
    boardPanel_->FinishSlide();
    // A partly chosen multi-jump is not a turn yet, so Undo first takes it back.
    if (selector_.isMidJump()) {
        selector_.reset();
        RefreshView();
    } else if (game_.undo()) {
        OnGameChanged();
    }
}

void MainFrame::OnRedo() {
    boardPanel_->FinishSlide();
    if (game_.redo()) {
        OnGameChanged();
    }
}

void MainFrame::StartNewGame() {
    boardPanel_->FinishSlide();
    const bool inProgress =
        game_.status() == GameStatus::Ongoing && (game_.canUndo() || game_.canRedo());
    if (inProgress && wxMessageBox("Abandon the game in progress?", "Royal Checkers",
                                   wxYES_NO | wxICON_QUESTION, this) != wxYES) {
        return;
    }
    game_ = Game();
    OnGameChanged();
}

void MainFrame::OnGameChanged() {
    // A search in flight was started for a position that no longer exists.
    ++aiGeneration_;
    aiWorker_->cancel();
    selector_.reset();
    RefreshView();
}

void MainFrame::RequestAiMove(Difficulty difficulty) {
    aiWorker_->request(aiGeneration_, game_.turnState(), settingsFor(difficulty));
}

void MainFrame::OnAiResult(wxThreadEvent& event) {
    const auto reply = event.GetPayload<AiReply>();
    // A cancelled search reports nothing, but one that finished just before the cancel can
    // still arrive; the generation check catches it.
    if (reply.token != aiGeneration_ || !reply.result.bestMove.has_value()) {
        return;
    }
    if (game_.playMove(*reply.result.bestMove)) {
        OnGameChanged();
    }
}

void MainFrame::OnMoveShown() {
    if (game_.status() != GameStatus::Ongoing) {
        ShowGameOver();
    }
}

void MainFrame::ShowGameOver() {
    wxMessageDialog dialog(this, StatusText(BoardHighlights{}).BeforeFirst('\n'), "Game over",
                           wxYES_NO | wxICON_INFORMATION);
    dialog.SetExtendedMessage(describeEndReason(game_) + ".");
    dialog.SetYesNoLabels("New Game", "Close");
    if (dialog.ShowModal() == wxID_YES) {
        StartNewGame();
    }
}

wxString MainFrame::StatusText(const BoardHighlights& highlights) const {
    const wxString reason = describeEndReason(game_);
    switch (game_.status()) {
        case GameStatus::RedWins:
            return sidebar_->PlayerName(Side::Red) + " (Red) wins\n" + reason;
        case GameStatus::BlackWins:
            return sidebar_->PlayerName(Side::Black) + " (Black) wins\n" + reason;
        case GameStatus::Draw:
            return "Draw\n" + reason;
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

    // One row per full move: Black's turn, then Red's reply.
    for (const HistoryEntry& entry : game_.moveHistory()) {
        const wxString text = describeMove(entry.move);
        if (entry.side == Side::Black || state.history.empty() ||
            !state.history.back().red.empty()) {
            state.history.push_back({ wxString::Format("%zu.", state.history.size() + 1), "", "" });
        }
        (entry.side == Side::Black ? state.history.back().black : state.history.back().red) = text;
    }
    state.canUndo = CanUndo();
    state.canRedo = CanRedo();
    sidebar_->SetState(state);
}

}  // namespace checkers
