#pragma once

#include <wx/wx.h>

#include <functional>

#include "game/board.h"
#include "ui/move_selector.h"

namespace checkers {

// Draws a board position. It holds no rules; the owner supplies the position to show.
class BoardPanel : public wxPanel {
public:
    explicit BoardPanel(wxWindow* parent);

    // Shows `board` with `highlights` emphasized.
    void SetView(const Board& board, const BoardHighlights& highlights);
    void SetFlipped(bool flipped);
    // Called with the square under a left click on the playing area.
    void SetSquareClickHandler(std::function<void(Square)> handler);

private:
    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnLeftDown(wxMouseEvent& event);

    Board board_;
    BoardHighlights highlights_;
    std::function<void(Square)> onSquareClicked_;
    bool flipped_ = false;
};

}  // namespace checkers
