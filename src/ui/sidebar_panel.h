#pragma once

#include <wx/listctrl.h>
#include <wx/wx.h>

#include <functional>
#include <optional>
#include <utility>
#include <vector>

#include "game/board.h"

namespace checkers {

class CapturedStrip;
class CardPanel;
class PieceSwatch;

// One full move in the history: Black's turn and Red's reply (empty until played).
struct HistoryRow {
    wxString number;
    wxString black;
    wxString red;
};

// Everything the sidebar displays. The owner derives it from the game.
struct SidebarState {
    wxString status;
    // The side the status is about (to move, or the winner), shown as its piece; none for a draw.
    std::optional<Side> statusSide;
    // The side whose turn it is, or nullopt once the game is over.
    std::optional<Side> activeSide;
    int blackCaptured = 0;
    int redCaptured = 0;
    std::vector<HistoryRow> history;
    bool canUndo = false;
    bool canRedo = false;
};

// Player names, turn status, captured counts, move history, and game controls. It holds no
// game state; user actions are reported through the handlers.
class SidebarPanel : public wxPanel {
public:
    explicit SidebarPanel(wxWindow* parent);

    void SetState(const SidebarState& state);
    // Marks `side` as the computer: its name is set to `label` and cannot be edited. The side
    // that was the computer before gets its default name back. nullopt means two humans.
    void SetComputerPlayer(std::optional<Side> side, const wxString& label);
    // Never empty: falls back to the side's color name.
    wxString PlayerName(Side side) const;
    // The name field as typed, possibly empty, for saving and restoring a game.
    wxString NameText(Side side) const;
    void SetNameText(Side side, const wxString& text);

    void SetNewGameHandler(std::function<void()> handler) { onNewGame_ = std::move(handler); }
    void SetRestartHandler(std::function<void()> handler) { onRestart_ = std::move(handler); }
    void SetUndoHandler(std::function<void()> handler) { onUndo_ = std::move(handler); }
    void SetRedoHandler(std::function<void()> handler) { onRedo_ = std::move(handler); }
    void SetNamesChangedHandler(std::function<void()> handler) {
        onNamesChanged_ = std::move(handler);
    }

private:
    // One player's card: piece, name, whose-turn badge, and the pieces captured so far.
    struct PlayerRow {
        CardPanel* card = nullptr;
        wxStaticText* toMove = nullptr;
        wxTextCtrl* name = nullptr;
        CapturedStrip* captured = nullptr;
    };

    void ApplyPageColour();
    PlayerRow BuildPlayerCard(Side side);
    void FitHistoryColumns();

    PlayerRow& RowFor(Side side) { return side == Side::Black ? black_ : red_; }

    PlayerRow black_;
    PlayerRow red_;
    std::optional<Side> computerSide_;
    CardPanel* statusCard_ = nullptr;
    PieceSwatch* statusPiece_ = nullptr;
    wxStaticText* status_ = nullptr;
    wxPanel* historyCard_ = nullptr;
    wxListCtrl* history_ = nullptr;
    wxStaticText* noMoves_ = nullptr;
    wxButton* undoButton_ = nullptr;
    wxButton* redoButton_ = nullptr;

    std::function<void()> onNewGame_;
    std::function<void()> onRestart_;
    std::function<void()> onUndo_;
    std::function<void()> onRedo_;
    std::function<void()> onNamesChanged_;
};

}  // namespace checkers
