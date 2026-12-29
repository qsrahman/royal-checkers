#pragma once

#include <wx/wx.h>

#include "game/game.h"
#include "ui/board_panel.h"

namespace checkers {

class MainFrame : public wxFrame {
public:
    MainFrame();

private:
    Game game_;
    BoardPanel* boardPanel_;
};

}  // namespace checkers
