#pragma once

#include <wx/wx.h>

#include "game/game.h"
#include "ui/board_panel.h"
#include "ui/move_selector.h"

namespace checkers {

class MainFrame : public wxFrame {
public:
    MainFrame();

private:
    void OnSquareClicked(Square square);
    void RefreshView();

    Game game_;
    MoveSelector selector_;
    BoardPanel* boardPanel_;
};

}  // namespace checkers
