#pragma once

#include <wx/wx.h>

#include "game/game.h"
#include "ui/board_panel.h"
#include "ui/move_selector.h"
#include "ui/sidebar_panel.h"

namespace checkers {

class MainFrame : public wxFrame {
public:
    MainFrame();

private:
    void OnSquareClicked(Square square);
    void OnUndo();
    void OnRedo();
    void StartNewGame();
    // Every change to the game (move played, undo, redo, new game) goes through here so
    // that nothing stale, such as a partial selection, survives it.
    void OnGameChanged();
    void RefreshView();
    wxString StatusText(const BoardHighlights& highlights) const;

    Game game_;
    MoveSelector selector_;
    BoardPanel* boardPanel_;
    SidebarPanel* sidebar_;
};

}  // namespace checkers
