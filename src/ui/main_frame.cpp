#include "ui/main_frame.h"

#include <wx/aboutdlg.h>

#include "storage/file_io.h"
#include "ui/dialogs.h"
#include "ui/game_text.h"

namespace checkers {

namespace {

enum MenuId {
    kRestartId = wxID_HIGHEST + 1,
    kSaveId,
    kLoadId,
    kStatisticsId,
    kShowSquareNumbersId
};

// What the worker thread hands to the UI thread.
struct AiReply {
    std::uint64_t token;
    SearchResult result;
};

wxDEFINE_EVENT(kAiResultEvent, wxThreadEvent);

constexpr int kStatusMessageMs = 5000;

// A file that failed validation at startup is moved aside, not overwritten by the next write,
// and the user is told. `what` is "settings" or "statistics"; `consequence` says what happens next.
void ReportDamagedFile(wxWindow* parent, const std::filesystem::path& path, const wxString& what,
                       const std::string& error, const wxString& consequence) {
    const auto kept = setAsideDamagedFile(path);
    wxMessageBox(
        "The " + what + " file could not be read (" + wxString::FromUTF8(error) + "), so " +
            consequence + "." +
            (kept ? "\n\nThe old file was kept as " + wxString::FromUTF8(kept->string()) + "."
                  : "\n\nThe old file could not be moved aside and will be overwritten."),
        what.Capitalize(), wxOK | wxICON_WARNING, parent);
}

}  // namespace

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "Royal Checkers", wxDefaultPosition, wxSize(1040, 660)),
      boardPanel_(new BoardPanel(this)),
      sidebar_(new SidebarPanel(this)),
      statusTimer_(this) {
    SetMinSize(wxSize(700, 480));

    auto* content = new wxBoxSizer(wxHORIZONTAL);
    content->Add(boardPanel_, wxSizerFlags(1).Expand());
    content->Add(sidebar_, wxSizerFlags().Expand());

    // wxStatusBar draws small, dim text on the window color and its colors cannot be changed, so
    // the strip is a panel: a hairline on top, then the message centered in the normal text color.
    statusStrip_ = new wxPanel(this);
    statusLine_ = new wxPanel(statusStrip_, wxID_ANY, wxDefaultPosition, wxSize(-1, 1));
    statusLabel_ = new wxStaticText(statusStrip_, wxID_ANY, "");
    statusLabel_->SetMinSize(wxSize(-1, statusLabel_->GetCharHeight()));
    auto* strip = new wxBoxSizer(wxVERTICAL);
    strip->Add(statusLine_, wxSizerFlags().Expand());
    strip->Add(statusLabel_, wxSizerFlags().CentreHorizontal().Border(wxTOP | wxBOTTOM, 6));
    statusStrip_->SetSizer(strip);
    ApplyStatusColours();
    Bind(wxEVT_SYS_COLOUR_CHANGED, [this](wxSysColourChangedEvent& event) {
        ApplyStatusColours();
        event.Skip();
    });

    auto* layout = new wxBoxSizer(wxVERTICAL);
    layout->Add(content, wxSizerFlags(1).Expand());
    layout->Add(statusStrip_, wxSizerFlags().Expand());
    SetSizer(layout);

    BuildMenuBar();
    Bind(wxEVT_TIMER, [this](wxTimerEvent&) { SetStatusLabel(""); }, statusTimer_.GetId());

    boardPanel_->SetSquareClickHandler([this](Square square) { OnSquareClicked(square); });
    boardPanel_->SetClickableQuery([this](Square square) {
        return !setup_.isComputerTurn(game_) && selector_.isActionable(game_, square);
    });
    // Escape puts a chosen piece back; a multi-jump under way cannot be abandoned.
    boardPanel_->SetCancelHandler([this] {
        if (!selector_.isMidJump()) {
            selector_.reset();
            RefreshView();
        }
    });
    sidebar_->SetUndoHandler([this] { OnUndo(); });
    sidebar_->SetRedoHandler([this] { OnRedo(); });
    sidebar_->SetNewGameHandler([this] { StartNewGame(); });
    sidebar_->SetRestartHandler([this] { RestartGame(); });
    sidebar_->SetNamesChangedHandler([this] { RefreshView(); });

    // The callback runs on the worker thread, where only queueing an event is safe.
    aiWorker_ = std::make_unique<AiWorker>([this](std::uint64_t token, SearchResult result) {
        auto* event = new wxThreadEvent(kAiResultEvent);
        event->SetPayload(AiReply{ token, std::move(result) });
        wxQueueEvent(this, event);
    });
    Bind(kAiResultEvent, &MainFrame::OnAiResult, this);

    // A missing file means defaults and zeros; a damaged one also does, but is set aside below
    // (once the window exists) so nothing is lost silently.
    const std::filesystem::path settingsPath = defaultSettingsPath();
    const SettingsResult loadedSettings = loadSettingsFromFile(settingsPath);
    settings_ = loadedSettings.settings;

    const std::filesystem::path statisticsPath = defaultStatisticsPath();
    const StatisticsResult loadedStatistics = loadStatisticsFromFile(statisticsPath);
    statistics_ = loadedStatistics.statistics;

    // The first game: the human plays Black against a Medium computer.
    GameSetup first;
    first.computer = ComputerOpponent{ Side::Red, Difficulty::Medium };
    BeginGame(first);
    Centre();
    boardPanel_->SetFocus();  // So the board can be played from the keyboard right away.

    if (!loadedSettings.error.empty()) {
        ReportDamagedFile(this, settingsPath, "settings", loadedSettings.error,
                          "the default sound settings are in use");
    }
    if (!loadedStatistics.error.empty()) {
        ReportDamagedFile(this, statisticsPath, "statistics", loadedStatistics.error,
                          "counting starts again from zero");
    }
}

MainFrame::~MainFrame() {
    aiWorker_.reset();
}

void MainFrame::BuildMenuBar() {
    auto* game = new wxMenu;
    game->Append(wxID_NEW, "&New Game\tCtrl+N");
    game->Append(kRestartId, "&Restart Game\tCtrl+R");
    game->AppendSeparator();
    game->Append(kSaveId, "&Save Game\tCtrl+S");
    game->Append(kLoadId, "&Load Saved Game\tCtrl+O");
    game->AppendSeparator();
    game->Append(wxID_UNDO, "&Undo\tCtrl+Z");
    game->Append(wxID_REDO, "&Redo\tCtrl+Shift+Z");
    game->AppendSeparator();
    game->Append(kStatisticsId, "S&tatistics...\tCtrl+I");
    game->Append(wxID_PREFERENCES, "&Settings...\tCtrl+,");
    game->AppendSeparator();
    game->Append(wxID_EXIT);

    auto* view = new wxMenu;
    view->AppendCheckItem(kShowSquareNumbersId, "Show &Square Numbers");

    auto* help = new wxMenu;
    help->Append(wxID_ABOUT);

    auto* bar = new wxMenuBar;
    bar->Append(game, "&Game");
    bar->Append(view, "&View");
    bar->Append(help, "&Help");
    SetMenuBar(bar);

    Bind(wxEVT_MENU, [this](wxCommandEvent&) { StartNewGame(); }, wxID_NEW);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { RestartGame(); }, kRestartId);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { SaveGame(); }, kSaveId);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { LoadGame(); }, kLoadId);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OnUndo(); }, wxID_UNDO);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OnRedo(); }, wxID_REDO);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { ShowStatistics(); }, kStatisticsId);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { ShowSettings(); }, wxID_PREFERENCES);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { ShowAbout(); }, wxID_ABOUT);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
    Bind(
        wxEVT_MENU,
        [this](wxCommandEvent& event) { boardPanel_->SetShowSquareNumbers(event.IsChecked()); },
        kShowSquareNumbersId);
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& event) { event.Enable(CanUndo()); }, wxID_UNDO);
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& event) { event.Enable(CanRedo()); }, wxID_REDO);
}

bool MainFrame::CanUndo() const {
    return canUndoTurns(game_, setup_) || selector_.isMidJump();
}

bool MainFrame::CanRedo() const {
    return game_.canRedo() && !selector_.isMidJump();
}

void MainFrame::OnSquareClicked(Square square) {
    boardPanel_->FinishSlide();
    if (setup_.isComputerTurn(game_)) {
        return;
    }

    // Captured before the click: the board as shown and where the piece being moved stands,
    // so the final hop of a turn can be slid into place.
    const Board shownBefore = selector_.displayBoard(game_);
    const std::optional<Square> pieceSquare = selector_.highlights(game_).selected;

    if (selector_.click(game_, square) != MoveSelector::Outcome::Completed) {
        RefreshView();
        return;
    }
    game_.playMove(selector_.completedMove());
    PlayTurnSound(*game_.lastMove());
    RecordResultIfFinished();
    OnGameChanged();
    if (pieceSquare.has_value()) {
        boardPanel_->StartSlide(shownBefore, { *pieceSquare, square }, [this] { OnMoveShown(); });
    } else {
        OnMoveShown();
    }
}

void MainFrame::OnUndo() {
    // The move that is sliding is about to be taken back, so skip what normally follows it:
    // the game-over dialog for a game that is no longer over, or a search for the computer.
    boardPanel_->CancelSlide();
    // A partly chosen multi-jump is not a turn yet, so Undo first takes it back.
    if (selector_.isMidJump()) {
        selector_.reset();
        RefreshView();
    } else if (undoTurns(game_, setup_)) {
        OnGameChanged();
        RequestAiMoveIfDue();
    }
}

void MainFrame::OnRedo() {
    boardPanel_->FinishSlide();
    if (redoTurns(game_, setup_)) {
        OnGameChanged();
        RequestAiMoveIfDue();
    }
}

bool MainFrame::ConfirmAbandon(const wxString& question) {
    boardPanel_->FinishSlide();
    const bool inProgress =
        game_.status() == GameStatus::Ongoing && (game_.canUndo() || game_.canRedo());
    return !inProgress ||
           wxMessageBox(question, "Royal Checkers", wxYES_NO | wxICON_QUESTION, this) == wxYES;
}

void MainFrame::StartNewGame() {
    if (!ConfirmAbandon()) {
        return;
    }
    NewGameDialog dialog(this, setup_.computer.has_value(), lastComputer_);
    if (dialog.ShowModal() == wxID_OK) {
        BeginGame(dialog.setup());
    }
}

void MainFrame::RestartGame() {
    if (ConfirmAbandon()) {
        BeginGame(setup_);
    }
}

void MainFrame::BeginGame(const GameSetup& setup, Game game) {
    setup_ = setup;
    game_ = std::move(game);
    // A loaded game that is already over was counted when it ended.
    resultRecorder_.startGame(game_.status() != GameStatus::Ongoing);
    if (setup_.computer) {
        lastComputer_ = *setup_.computer;
        sidebar_->SetComputerPlayer(
            setup_.computer->side,
            wxString::Format("Computer (%s)", difficultyName(setup_.computer->difficulty)));
    } else {
        sidebar_->SetComputerPlayer(std::nullopt, "");
    }
    // The human sits at the bottom: Black's side is at the top unless Black is the human.
    boardPanel_->SetFlipped(setup_.computer && setup_.computer->side == Side::Red);
    OnGameChanged();
    RequestAiMoveIfDue();
}

void MainFrame::SaveGame() {
    SaveData data;
    data.game = game_;
    data.computer = setup_.computer;
    data.blackName = sidebar_->NameText(Side::Black).utf8_string();
    data.redName = sidebar_->NameText(Side::Red).utf8_string();

    const auto error = saveGameToFile(defaultSavePath(), data);
    if (error) {
        wxMessageBox("The game could not be saved: " + wxString::FromUTF8(*error), "Save Game",
                     wxOK | wxICON_ERROR, this);
    } else {
        ShowStatus("Game saved.");
    }
}

void MainFrame::LoadGame() {
    const LoadResult loaded = loadGameFromFile(defaultSavePath());
    if (!loaded.data) {
        const wxString reason = wxString::FromUTF8(loaded.error);
        wxMessageBox(loaded.missing ? reason + "\n\nUse Save Game to create one."
                                    : "The saved game could not be loaded: " + reason +
                                          ".\n\nYour current game is unchanged.",
                     "Load Saved Game", wxOK | wxICON_ERROR, this);
        return;
    }
    if (!ConfirmAbandon("Loading the saved game will abandon the game in progress. Continue?")) {
        return;
    }

    GameSetup setup;
    setup.computer = loaded.data->computer;
    BeginGame(setup, loaded.data->game);
    // The computer's name field belongs to BeginGame; the other is the player's own.
    for (const Side side : { Side::Black, Side::Red }) {
        if (!setup_.isComputer(side)) {
            sidebar_->SetNameText(side,
                                  wxString::FromUTF8(side == Side::Black ? loaded.data->blackName
                                                                         : loaded.data->redName));
        }
    }
    RefreshView();
    ShowStatus("Saved game loaded.");
}

void MainFrame::OnGameChanged() {
    // A search in flight was started for a position that no longer exists.
    ++aiGeneration_;
    aiWorker_->cancel();
    selector_.reset();
    RefreshView();
}

void MainFrame::RequestAiMoveIfDue() {
    if (setup_.isComputerTurn(game_)) {
        aiWorker_->request(aiGeneration_, game_.turnState(),
                           settingsFor(setup_.computer->difficulty), game_.earlierPositions());
    }
}

void MainFrame::OnAiResult(wxThreadEvent& event) {
    const auto reply = event.GetPayload<AiReply>();
    // A cancelled search reports nothing, but one that finished just before the cancel can
    // still arrive; the generation check catches it.
    if (reply.token != aiGeneration_) {
        return;
    }

    // A search is only started for an ongoing game with the computer to move, so a missing or
    // illegal move is a bug. The board stays locked while it is the computer's turn, but
    // Undo, Restart and New Game still work, so say what happened instead of hanging silently.
    const Board before = game_.board();
    if (!reply.result.bestMove.has_value() || !game_.playMove(*reply.result.bestMove)) {
        wxFAIL_MSG("The computer did not produce a legal turn");
        wxLogError("The computer could not choose a move. Undo, Restart, or start a New Game.");
        return;
    }
    OnGameChanged();

    const auto& move = *reply.result.bestMove;
    PlayTurnSound(move);
    RecordResultIfFinished();
    std::vector<Square> path{ move.from };
    path.insert(path.end(), move.landings.begin(), move.landings.end());
    boardPanel_->StartSlide(before, path, [this] { OnMoveShown(); });
}

void MainFrame::OnMoveShown() {
    if (game_.status() != GameStatus::Ongoing) {
        ShowGameOver();
        return;
    }
    // The computer answers once the move it replies to is on the board, so its own slide
    // never cuts the human's short.
    RequestAiMoveIfDue();
}

void MainFrame::PlayTurnSound(const checkers::Move& move) {
    sound_.Play(cueFor(move, game_.status()), settings_);
}

void MainFrame::RecordResultIfFinished() {
    if (!resultRecorder_.shouldRecord(game_)) {
        return;
    }
    recordResult(statistics_, setup_.computer, game_.status());
    if (const auto error = saveStatisticsToFile(defaultStatisticsPath(), statistics_)) {
        wxMessageBox(
            "The result could not be saved to the statistics: " + wxString::FromUTF8(*error),
            "Statistics", wxOK | wxICON_WARNING, this);
    }
}

void MainFrame::ShowStatistics() {
    StatisticsDialog dialog(this, statistics_);
    dialog.ShowModal();
}

void MainFrame::ShowAbout() {
    wxAboutDialogInfo info;
    info.SetName("Royal Checkers");
    info.SetVersion(ROYAL_CHECKERS_VERSION);
    info.SetDescription("American/English Checkers for two players or against the computer.");
    info.SetCopyright("Copyright (c) 2026 Que (qsrahman). MIT License.");
    wxAboutBox(info, this);
}

void MainFrame::ShowStatus(const wxString& text) {
    SetStatusLabel(text);
    statusTimer_.StartOnce(kStatusMessageMs);
}

void MainFrame::SetStatusLabel(const wxString& text) {
    statusLabel_->SetLabel(text);
    statusStrip_->Layout();
}

void MainFrame::ApplyStatusColours() {
    // The sidebar's page color and card edge, so the strip reads as part of the same window.
    const wxColour page = wxSystemSettings::GetColour(wxSYS_COLOUR_3DFACE);
    const bool dark = wxSystemSettings::GetAppearance().IsDark();
    statusStrip_->SetBackgroundColour(page);
    statusLine_->SetBackgroundColour(page.ChangeLightness(dark ? 160 : 84));
    statusLabel_->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
    statusStrip_->Refresh();
}

void MainFrame::ShowSettings() {
    SettingsDialog dialog(
        this, settings_, [this](const Settings& preview) { sound_.Play(SoundCue::Move, preview); });
    if (dialog.ShowModal() != wxID_OK) {
        return;
    }
    settings_ = dialog.settings();
    if (const auto error = saveSettingsToFile(defaultSettingsPath(), settings_)) {
        wxMessageBox("The settings could not be saved: " + wxString::FromUTF8(*error), "Settings",
                     wxOK | wxICON_WARNING, this);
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

wxString MainFrame::PlayerLabel(Side side, bool withColour) const {
    const wxString name = sidebar_->PlayerName(side);
    if (!withColour) {
        return name;
    }
    return setup_.isComputer(side) ? name + " as " + sideName(side)
                                   : name + " (" + sideName(side) + ")";
}

wxString MainFrame::StatusText(const BoardHighlights& highlights, bool withColour) const {
    const wxString reason = describeEndReason(game_);
    switch (game_.status()) {
        case GameStatus::RedWins:
            return PlayerLabel(Side::Red, withColour) + " wins\n" + reason;
        case GameStatus::BlackWins:
            return PlayerLabel(Side::Black, withColour) + " wins\n" + reason;
        case GameStatus::Draw:
            return "Draw\n" + reason;
        case GameStatus::Ongoing:
            break;
    }

    const Side side = game_.sideToMove();
    wxString text = PlayerLabel(side, withColour);
    if (setup_.isComputer(side)) {
        return text + " is thinking\u2026";
    }
    text += " to move";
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
    state.status = StatusText(highlights, false);
    switch (game_.status()) {
        case GameStatus::Ongoing:
            state.statusSide = game_.sideToMove();
            break;
        case GameStatus::BlackWins:
            state.statusSide = Side::Black;
            break;
        case GameStatus::RedWins:
            state.statusSide = Side::Red;
            break;
        case GameStatus::Draw:
            break;
    }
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
