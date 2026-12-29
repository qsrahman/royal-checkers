#pragma once

#include <wx/wx.h>

#include <functional>
#include <optional>
#include <vector>

#include "game/board.h"
#include "ui/board_layout.h"
#include "ui/move_selector.h"

namespace checkers {

// Draws a board position. It holds no rules; the owner supplies the position to show, and
// says which squares are worth a hand cursor.
class BoardPanel : public wxPanel {
public:
    explicit BoardPanel(wxWindow* parent);

    bool AcceptsFocus() const override { return true; }

    // Shows `board` with `highlights` emphasized.
    void SetView(const Board& board, const BoardHighlights& highlights);
    void SetFlipped(bool flipped);
    void SetShowSquareNumbers(bool show);
    // Called with the square under a left click on the playing area.
    void SetSquareClickHandler(std::function<void(Square)> handler);
    // Asked for the square under the pointer; true gives it a hand cursor.
    void SetClickableQuery(std::function<bool(Square)> query);
    // Called when Escape is pressed on the board.
    void SetCancelHandler(std::function<void()> handler);

    // Slides the piece standing on path[0] of `start` through the rest of `path`, hiding each
    // piece it jumps. The view then returns to the board given to SetView. `onDone` runs when
    // the slide ends, including when it is cut short by FinishSlide().
    void StartSlide(const Board& start, const std::vector<Square>& path,
                    std::function<void()> onDone);
    // Ends a slide at once and runs its `onDone`.
    void FinishSlide();
    // Ends a slide at once without running its `onDone`, for a caller that is about to change
    // the game so that whatever `onDone` would do no longer applies.
    void CancelSlide();
    bool IsSliding() const noexcept { return slide_.has_value(); }

private:
    struct Slide {
        Board start;
        Piece mover;
        std::vector<Square> path;
        std::function<void()> onDone;
    };

    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    // Keyboard play: arrows move a focus cursor across the squares, Space or Return clicks the
    // square under it (the same path as the mouse), Escape cancels.
    void OnKeyDown(wxKeyEvent& event);
    void OnMotion(wxMouseEvent& event);
    void OnLeaveWindow(wxMouseEvent& event);
    void OnTimer(wxTimerEvent& event);
    // Stops the slide and hands back its completion callback (empty if none is running).
    std::function<void()> EndSlide();
    void UpdateCursor(const wxPoint& position);

    Board board_;
    BoardHighlights highlights_;
    bool flipped_ = false;
    bool showSquareNumbers_ = false;
    bool handCursor_ = false;
    // Where Space or Return acts; drawn only while the board has keyboard focus.
    KeyboardCursor cursor_{ Square{ 5, 0 }, 0 };
    std::function<void()> onCancel_;
    std::function<void(Square)> onSquareClicked_;
    std::function<bool(Square)> isClickable_;

    std::optional<Slide> slide_;
    wxStopWatch slideClock_;
    wxTimer slideTimer_;
};

}  // namespace checkers
