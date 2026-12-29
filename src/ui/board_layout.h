#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

#include "game/board.h"

namespace checkers {

enum class CursorDirection { Up, Down, Left, Right };

// The square one step from `cursor` in a direction as seen on screen, staying on the board. The
// view is mirrored when the board is flipped, so "up" is toward Red's side only when it is not.
inline Square moveCursor(Square cursor, CursorDirection direction, bool flipped) noexcept {
    int rowStep = 0;
    int colStep = 0;
    switch (direction) {
        case CursorDirection::Up:
            rowStep = -1;
            break;
        case CursorDirection::Down:
            rowStep = 1;
            break;
        case CursorDirection::Left:
            colStep = -1;
            break;
        case CursorDirection::Right:
            colStep = 1;
            break;
    }
    if (flipped) {
        rowStep = -rowStep;
        colStep = -colStep;
    }
    return Square{ std::clamp(cursor.row + rowStep, 0, kBoardSize - 1),
                   std::clamp(cursor.col + colStep, 0, kBoardSize - 1) };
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
