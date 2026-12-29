#pragma once

#include <wx/wx.h>

#include "game/board.h"

namespace checkers {

// Draws a board position. It holds no rules; the owner supplies the position to show.
class BoardPanel : public wxPanel {
public:
    explicit BoardPanel(wxWindow* parent);

    void SetBoard(const Board& board);
    void SetFlipped(bool flipped);

private:
    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);

    Board board_;
    bool flipped_ = false;
};

}  // namespace checkers
