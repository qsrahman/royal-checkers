#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

#include "game/board.h"

namespace checkers {

enum class CursorDirection { Up, Down, Left, Right };

// The keyboard cursor stands only on playable squares, so a key press never lands on a square
// where nothing can happen. `goalColumn` is the on-screen column the player is aiming at while
// moving up and down, as in a text editor: Down then Up returns to the square you left even
// though each row has playable squares in different columns.
struct KeyboardCursor {
    Square square;
    int goalColumn;  // On screen, 0 at the left; set by every sideways move and by a click.
};

inline int screenColumn(Square square, bool flipped) noexcept {
    return flipped ? kBoardSize - 1 - square.col : square.col;
}

inline KeyboardCursor makeCursor(Square square, bool flipped) noexcept {
    return KeyboardCursor{ square, screenColumn(square, flipped) };
}

// The cursor after an arrow key, as seen on screen: sideways moves two columns along the row to
// the next playable square, vertical moves go one row up or down to the playable square nearest
// the goal column (the one to the right on a tie). Stays put at the edge. The view is mirrored
// when the board is flipped, so "up" is toward Red's side only when it is not.
inline KeyboardCursor moveCursor(const KeyboardCursor& cursor, CursorDirection direction,
                                 bool flipped) noexcept {
    // Work in screen coordinates, where playable squares are those with an odd row + column
    // whichever way the board is flipped.
    const int row = flipped ? kBoardSize - 1 - cursor.square.row : cursor.square.row;
    const int column = screenColumn(cursor.square, flipped);
    int newRow = row;
    int newColumn = column;
    int goal = cursor.goalColumn;

    switch (direction) {
        case CursorDirection::Left:
        case CursorDirection::Right: {
            const int target = column + (direction == CursorDirection::Left ? -2 : 2);
            if (target >= 0 && target < kBoardSize) {
                newColumn = target;
            }
            goal = newColumn;
            break;
        }
        case CursorDirection::Up:
        case CursorDirection::Down: {
            const int target = row + (direction == CursorDirection::Up ? -1 : 1);
            if (target < 0 || target >= kBoardSize) {
                break;
            }
            newRow = target;
            // Playable columns in this row are every other one; take the nearest to the goal.
            const int clamped = std::clamp(goal, 0, kBoardSize - 1);
            newColumn = (newRow + clamped) % 2 == 1 ? clamped
                        : clamped + 1 < kBoardSize  ? clamped + 1
                                                    : clamped - 1;
            break;
        }
    }
    return KeyboardCursor{ Square{ flipped ? kBoardSize - 1 - newRow : newRow,
                                   flipped ? kBoardSize - 1 - newColumn : newColumn },
                           goal };
}

// Maps the board between "view units" (the fixed 560x560 coordinate space the board is drawn
// in) and window pixels. The view is centered in the window and scaled uniformly, so squares
// stay square at every window size. Wx-free so it can be unit tested.
class BoardLayout {
public:
    static constexpr double kViewSize = 560.0;
    static constexpr double kFrameInset = 8.0;
    static constexpr double kBoardInset = 24.0;
    static constexpr double kSquareSize = 64.0;
    static constexpr double kBoardExtent = kSquareSize * kBoardSize;

    // `flipped` draws Red's side at the top, for viewing from Black's side.
    BoardLayout(double width, double height, bool flipped = false)
        : scale_(std::max(1.0, std::min(width, height)) / kViewSize),
          originX_((width - kViewSize * scale_) / 2.0),
          originY_((height - kViewSize * scale_) / 2.0),
          flipped_(flipped) {}

    double scale() const noexcept { return scale_; }
    double originX() const noexcept { return originX_; }
    double originY() const noexcept { return originY_; }
    bool flipped() const noexcept { return flipped_; }

    // Top-left corner of the square in view units; the square is kSquareSize wide.
    void squareOrigin(Square square, double& x, double& y) const noexcept {
        const int column = flipped_ ? kBoardSize - 1 - square.col : square.col;
        const int row = flipped_ ? kBoardSize - 1 - square.row : square.row;
        x = kBoardInset + column * kSquareSize;
        y = kBoardInset + row * kSquareSize;
    }

    // The square under a window pixel, or nullopt outside the playing area.
    std::optional<Square> squareAt(double pixelX, double pixelY) const noexcept {
        const double viewX = (pixelX - originX_) / scale_ - kBoardInset;
        const double viewY = (pixelY - originY_) / scale_ - kBoardInset;
        if (viewX < 0.0 || viewY < 0.0 || viewX >= kBoardExtent || viewY >= kBoardExtent) {
            return std::nullopt;
        }
        const int column = static_cast<int>(std::floor(viewX / kSquareSize));
        const int row = static_cast<int>(std::floor(viewY / kSquareSize));
        return Square{ flipped_ ? kBoardSize - 1 - row : row,
                       flipped_ ? kBoardSize - 1 - column : column };
    }

private:
    double scale_;
    double originX_;
    double originY_;
    bool flipped_;
};

}  // namespace checkers
