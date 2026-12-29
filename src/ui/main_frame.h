#pragma once

#include <wx/timer.h>
#include <wx/wx.h>

#include <cstdint>
#include <memory>

#include "ai/ai_worker.h"
#include "game/game.h"
#include "storage/persistence.h"
#include "storage/settings.h"
#include "storage/statistics.h"
#include "ui/board_panel.h"
#include "ui/game_setup.h"
#include "ui/move_selector.h"
#include "ui/sidebar_panel.h"
#include "ui/sound_player.h"

namespace checkers {

class MainFrame : public wxFrame {
public:
    MainFrame();
    // Stops the AI thread before the rest of the frame is torn down.
    ~MainFrame() override;

private:
    void BuildMenuBar();
    void OnSquareClicked(Square square);
    void OnUndo();
    void OnRedo();
    // New Game asks how to play; Restart repeats the current setup. Both ask before abandoning
    // a game in progress.
    void StartNewGame();
    void RestartGame();
    bool ConfirmAbandon(const wxString& question = "Abandon the game in progress?");
    void BeginGame(const GameSetup& setup, Game game = Game());
    // One managed save slot. Saving replaces it; loading replaces the current game only if the
    // file is valid, and otherwise leaves everything as it was.
    void SaveGame();
    void LoadGame();
    // Every change to the game (move played, undo, redo, new game) goes through here so
    // that nothing stale, such as a partial selection or a search for an old position,
    // survives it. It does not start a search: the caller does, once it is time.
    void OnGameChanged();
    // Runs once a played move has finished sliding into place, or was cut short.
    void OnMoveShown();
    // Starts a background search if it is the computer's turn. Its result is applied only if
    // the game has not changed since (see aiGeneration_).
    void RequestAiMoveIfDue();
    // Runs on the UI thread with the worker's result.
    void OnAiResult(wxThreadEvent& event);
    void ShowSettings();
    void ShowStatistics();
    void ShowAbout();
    // Shows a short confirmation in the status strip, cleared after a few seconds. Failures and
    // questions stay dialogs: they need an answer or must not be missed.
    void ShowStatus(const wxString& text);
    void SetStatusLabel(const wxString& text);
    void ApplyStatusColours();
    // Counts the game in the statistics the first time it is seen finished, and saves them.
    void RecordResultIfFinished();
    // Plays the sound for a turn just played; silent when muted.
    void PlayTurnSound(const checkers::Move& move);
    void ShowGameOver();
    void RefreshView();

    bool CanUndo() const;
    bool CanRedo() const;
    // `withColour` adds the side's color name after the player; the sidebar leaves it out because it
    // shows the piece instead.
    wxString StatusText(const BoardHighlights& highlights, bool withColour = true) const;
    // "Player 1 (Black)", or "Computer (Medium) as Red" so a computer's name is not doubly bracketed.
    wxString PlayerLabel(Side side, bool withColour = true) const;

    Game game_;
    // Fixed for the length of a game; changed only by BeginGame.
    GameSetup setup_;
    // The computer opponent of the latest game against one, offered again by New Game even
    // after a two-player game.
    ComputerOpponent lastComputer_;
    MoveSelector selector_;
    Settings settings_;
    Statistics statistics_;
    ResultRecorder resultRecorder_;
    SoundPlayer sound_;
    BoardPanel* boardPanel_;
    SidebarPanel* sidebar_;
    // A strip under the board and sidebar for short confirmations, drawn in the sidebar's palette.
    wxPanel* statusStrip_;
    wxPanel* statusLine_;
    wxStaticText* statusLabel_;
    wxTimer statusTimer_;
    // Identifies the game position an AI request was made for. OnGameChanged advances it, so a
    // result carrying an older value belongs to a game that no longer exists and is dropped.
    std::uint64_t aiGeneration_ = 0;
    // Last member: destroyed (and its thread joined) first.
    std::unique_ptr<AiWorker> aiWorker_;
};

}  // namespace checkers
