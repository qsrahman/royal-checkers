#include "ui/board_panel.h"

#include <wx/dcclient.h>
#include <wx/graphics.h>

#include <wx/settings.h>

#include <cmath>
#include <cstdlib>
#include <memory>
#include <utility>

#include "game/rules.h"
#include "ui/board_layout.h"
#include "ui/game_text.h"
#include "ui/slide_timing.h"

namespace checkers {

namespace {

// Palette from the "Classic Maple & Walnut" direction recorded in DECISIONS.md.
const wxColour kFrameLight(0x4A, 0x2A, 0x18);
const wxColour kFrameDark(0x2F, 0x1A, 0x0E);
const wxColour kFrameEdge(0x8A, 0x5A, 0x35);
const wxColour kInlayLight(0xF0, 0xD7, 0x9C);
const wxColour kInlayDark(0xD6, 0xB4, 0x6C);
const wxColour kMapleLight(0xE8, 0xC9, 0x8F);
const wxColour kMapleDark(0xD9, 0xB5, 0x74);
const wxColour kWalnutLight(0x6D, 0x3F, 0x24);
const wxColour kWalnutDark(0x57, 0x30, 0x1B);
const wxColour kRedLight(0xB8, 0x34, 0x2B);
const wxColour kRedDark(0x74, 0x19, 0x14);
const wxColour kBlackLight(0x2A, 0x21, 0x1D);
const wxColour kBlackDark(0x10, 0x0D, 0x0B);
const wxColour kCrownGold(0xF0, 0xD7, 0x9C);
const wxColour kCrownEdge(0xB0, 0x86, 0x32);

const wxColour kSelectGold(0xFF, 0xD2, 0x4A);
const wxColour kMoveMark(0xF4, 0xEA, 0xCF);
const wxColour kCaptureMark(0xFF, 0x7A, 0x3D);

const wxColour kLastMoveFill(0xFF, 0xD2, 0x4A, 60);
const wxColour kLastMoveEdge(0xFF, 0xD2, 0x4A, 170);
const wxColour kSquareNumber(0xF4, 0xEA, 0xCF, 150);

constexpr double kPieceRadius = 25.0;
constexpr double kMsPerSlideStep = 140.0;
constexpr int kSlideTimerMs = 15;

wxGraphicsPen strokePen(wxGraphicsContext& gc, const wxColour& colour, double width) {
    return gc.CreatePen(wxGraphicsPenInfo(colour).Width(width));
}

void drawFrame(wxGraphicsContext& gc) {
    constexpr double frameSide = BoardLayout::kViewSize - 2 * BoardLayout::kFrameInset;

    // Soft drop shadow under the frame.
    for (int i = 0; i < 6; ++i) {
        gc.SetBrush(wxBrush(wxColour(0, 0, 0, 10)));
        gc.SetPen(wxNullPen);
        gc.DrawRoundedRectangle(BoardLayout::kFrameInset - i, BoardLayout::kFrameInset + 4 - i,
                                frameSide + 2 * i, frameSide + 2 * i, 14 + i);
    }

    gc.SetBrush(gc.CreateLinearGradientBrush(BoardLayout::kFrameInset, BoardLayout::kFrameInset,
                                             BoardLayout::kViewSize, BoardLayout::kViewSize,
                                             kFrameLight, kFrameDark));
    gc.SetPen(strokePen(gc, kFrameEdge, 1.5));
    gc.DrawRoundedRectangle(BoardLayout::kFrameInset, BoardLayout::kFrameInset, frameSide,
                            frameSide, 14);

    gc.SetBrush(*wxTRANSPARENT_BRUSH);
    gc.SetPen(strokePen(gc, kInlayDark, 2.0));
    gc.DrawRoundedRectangle(15, 15, 530, 530, 10);
    gc.SetPen(strokePen(gc, kInlayLight, 0.8));
    gc.DrawRoundedRectangle(19.5, 19.5, 521, 521, 6);
}

void drawSquares(wxGraphicsContext& gc, const BoardLayout& layout) {
    constexpr double size = BoardLayout::kSquareSize;
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square square{ row, col };
            double x = 0.0;
            double y = 0.0;
            layout.squareOrigin(square, x, y);

            const bool playable = isPlayableSquare(square);
            gc.SetBrush(gc.CreateLinearGradientBrush(x, y, x + size, y + size,
                                                     playable ? kWalnutLight : kMapleLight,
                                                     playable ? kWalnutDark : kMapleDark));
            gc.SetPen(wxNullPen);
            gc.DrawRectangle(x, y, size, size);

            gc.SetBrush(*wxTRANSPARENT_BRUSH);
            gc.SetPen(strokePen(gc, wxColour(0, 0, 0, 30), 0.8));
            gc.DrawRectangle(x, y, size, size);
        }
    }
}

// Marks the squares of the previous turn, with an inset outline so it is not color alone.
void drawLastMove(wxGraphicsContext& gc, const BoardLayout& layout,
                  const std::vector<Square>& squares) {
    constexpr double size = BoardLayout::kSquareSize;
    gc.SetBrush(wxBrush(kLastMoveFill));
    gc.SetPen(strokePen(gc, kLastMoveEdge, 2.0));
    for (const Square square : squares) {
        double x = 0.0;
        double y = 0.0;
        layout.squareOrigin(square, x, y);
        gc.DrawRectangle(x + 3, y + 3, size - 6, size - 6);
    }
}

// The keyboard cursor: a dark line with a light one inside it, so it shows on every square and
// does not rely on color.
void drawFocusCursor(wxGraphicsContext& gc, const BoardLayout& layout, Square square) {
    constexpr double size = BoardLayout::kSquareSize;
    double x = 0.0;
    double y = 0.0;
    layout.squareOrigin(square, x, y);
    gc.SetBrush(*wxTRANSPARENT_BRUSH);
    gc.SetPen(strokePen(gc, wxColour(0, 0, 0, 230), 5.0));
    gc.DrawRoundedRectangle(x + 4, y + 4, size - 8, size - 8, 4);
    gc.SetPen(strokePen(gc, wxColour(255, 255, 255, 240), 2.5));
    gc.DrawRoundedRectangle(x + 4, y + 4, size - 8, size - 8, 4);
}

void drawSquareNumbers(wxGraphicsContext& gc, const BoardLayout& layout) {
    gc.SetFont(wxFont(wxFontInfo(9).Family(wxFONTFAMILY_SWISS)), kSquareNumber);
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square square{ row, col };
            if (!isPlayableSquare(square)) {
                continue;
            }
            double x = 0.0;
            double y = 0.0;
            layout.squareOrigin(square, x, y);
            gc.DrawText(wxString::Format("%d", squareNumber(square)), x + 4, y + 3);
        }
    }
}

void squareCenter(const BoardLayout& layout, Square square, double& cx, double& cy) {
    layout.squareOrigin(square, cx, cy);
    cx += BoardLayout::kSquareSize / 2;
    cy += BoardLayout::kSquareSize / 2;
}

// Shapes, not just colors, carry the meaning: a solid ring selects, a dashed ring marks a
// piece that must capture, a dot is a step and a dot with a cross is a capture landing.
void drawHighlights(wxGraphicsContext& gc, const BoardLayout& layout,
                    const BoardHighlights& highlights) {
    gc.SetBrush(*wxTRANSPARENT_BRUSH);

    gc.SetPen(
        gc.CreatePen(wxGraphicsPenInfo(kCaptureMark).Width(3.0).Style(wxPENSTYLE_SHORT_DASH)));
    for (const Square square : highlights.mustCapture) {
        double cx = 0.0;
        double cy = 0.0;
        squareCenter(layout, square, cx, cy);
        gc.DrawEllipse(cx - 29, cy - 29, 58, 58);
    }

    if (highlights.selected.has_value()) {
        double cx = 0.0;
        double cy = 0.0;
        squareCenter(layout, *highlights.selected, cx, cy);
        gc.SetPen(strokePen(gc, kSelectGold, 4.0));
        gc.DrawEllipse(cx - 29, cy - 29, 58, 58);
    }

    const wxColour& markColour = highlights.destinationsAreCaptures ? kCaptureMark : kMoveMark;
    for (const Square square : highlights.destinations) {
        double cx = 0.0;
        double cy = 0.0;
        squareCenter(layout, square, cx, cy);
        gc.SetPen(strokePen(gc, markColour, 3.0));
        gc.DrawEllipse(cx - 16, cy - 16, 32, 32);
        gc.SetBrush(wxBrush(markColour));
        gc.SetPen(wxNullPen);
        gc.DrawEllipse(cx - 6, cy - 6, 12, 12);
        gc.SetBrush(*wxTRANSPARENT_BRUSH);
        if (highlights.destinationsAreCaptures) {
            gc.SetPen(strokePen(gc, markColour, 3.0));
            gc.StrokeLine(cx - 10, cy - 10, cx + 10, cy + 10);
            gc.StrokeLine(cx - 10, cy + 10, cx + 10, cy - 10);
        }
    }
}

void drawCrown(wxGraphicsContext& gc, double cx, double cy) {
    wxGraphicsPath crown = gc.CreatePath();
    crown.MoveToPoint(cx - 13, cy + 8);
    crown.AddLineToPoint(cx - 15, cy - 8);
    crown.AddLineToPoint(cx - 7, cy - 1);
    crown.AddLineToPoint(cx, cy - 11);
    crown.AddLineToPoint(cx + 7, cy - 1);
    crown.AddLineToPoint(cx + 15, cy - 8);
    crown.AddLineToPoint(cx + 13, cy + 8);
    crown.CloseSubpath();

    gc.SetBrush(wxBrush(kCrownGold));
    gc.SetPen(strokePen(gc, kCrownEdge, 1.2));
    gc.DrawPath(crown);
}

void drawPiece(wxGraphicsContext& gc, double cx, double cy, const Piece& piece) {
    const bool red = piece.side == Side::Red;
    const wxColour& light = red ? kRedLight : kBlackLight;
    const wxColour& dark = red ? kRedDark : kBlackDark;

    gc.SetBrush(wxBrush(wxColour(0, 0, 0, 70)));
    gc.SetPen(wxNullPen);
    gc.DrawEllipse(cx - kPieceRadius + 1, cy - kPieceRadius + 4, 2 * kPieceRadius,
                   2 * kPieceRadius);

    gc.SetBrush(
        gc.CreateRadialGradientBrush(cx - 8, cy - 10, cx, cy, kPieceRadius * 1.5, light, dark));
    gc.SetPen(strokePen(gc, dark, 1.5));
    gc.DrawEllipse(cx - kPieceRadius, cy - kPieceRadius, 2 * kPieceRadius, 2 * kPieceRadius);

    // Concentric rings give men a turned-wood look and distinguish pieces beyond color.
    gc.SetBrush(*wxTRANSPARENT_BRUSH);
    gc.SetPen(strokePen(gc, wxColour(255, 255, 255, 45), 1.2));
    gc.DrawEllipse(cx - 18, cy - 18, 36, 36);
    gc.SetPen(strokePen(gc, wxColour(0, 0, 0, 60), 1.2));
    gc.DrawEllipse(cx - 12, cy - 12, 24, 24);

    // The rim differs by shape as well as color: a dotted ring for Red, a solid one for Black.
    gc.SetPen(gc.CreatePen(wxGraphicsPenInfo(wxColour(255, 255, 255, red ? 150 : 90))
                               .Width(red ? 2.0 : 1.2)
                               .Style(red ? wxPENSTYLE_DOT : wxPENSTYLE_SOLID)));
    gc.DrawEllipse(cx - 23, cy - 23, 46, 46);

    if (piece.type == PieceType::King) {
        drawCrown(gc, cx, cy);
    }
}

void drawPieces(wxGraphicsContext& gc, const BoardLayout& layout, const Board& board) {
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square square{ row, col };
            const auto piece = board.pieceAt(square);
            if (!piece.has_value()) {
                continue;
            }
            double x = 0.0;
            double y = 0.0;
            layout.squareOrigin(square, x, y);
            drawPiece(gc, x + BoardLayout::kSquareSize / 2, y + BoardLayout::kSquareSize / 2,
                      *piece);
        }
    }
}

}  // namespace

BoardPanel::BoardPanel(wxWindow* parent) : wxPanel(parent, wxID_ANY), slideTimer_(this) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetMinSize(wxSize(320, 320));
    Bind(wxEVT_PAINT, &BoardPanel::OnPaint, this);
    Bind(wxEVT_SIZE, &BoardPanel::OnSize, this);
    Bind(wxEVT_LEFT_DOWN, &BoardPanel::OnLeftDown, this);
    Bind(wxEVT_KEY_DOWN, &BoardPanel::OnKeyDown, this);
    // The focus ring appears and disappears with focus.
    Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& event) {
        Refresh();
        event.Skip();
    });
    Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) {
        Refresh();
        event.Skip();
    });
    Bind(wxEVT_MOTION, &BoardPanel::OnMotion, this);
    Bind(wxEVT_LEAVE_WINDOW, &BoardPanel::OnLeaveWindow, this);
    Bind(wxEVT_TIMER, &BoardPanel::OnTimer, this);
}

void BoardPanel::SetView(const Board& board, const BoardHighlights& highlights) {
    board_ = board;
    highlights_ = highlights;
    Refresh();
    UpdateCursor(ScreenToClient(wxGetMousePosition()));
}

void BoardPanel::SetShowSquareNumbers(bool show) {
    showSquareNumbers_ = show;
    Refresh();
}

void BoardPanel::SetClickableQuery(std::function<bool(Square)> query) {
    isClickable_ = std::move(query);
}

void BoardPanel::StartSlide(const Board& start, const std::vector<Square>& path,
                            std::function<void()> onDone) {
    FinishSlide();
    const auto mover = path.empty() ? std::nullopt : start.pieceAt(path.front());
    if (!mover.has_value() || path.size() < 2) {
        if (onDone) {
            onDone();
        }
        return;
    }
    slide_ = Slide{ start, *mover, path, std::move(onDone) };
    slideClock_.Start();
    slideTimer_.Start(kSlideTimerMs);
    Refresh();
}

std::function<void()> BoardPanel::EndSlide() {
    if (!slide_.has_value()) {
        return {};
    }
    slideTimer_.Stop();
    std::function<void()> onDone = std::move(slide_->onDone);
    slide_.reset();
    Refresh();
    UpdateCursor(ScreenToClient(wxGetMousePosition()));
    return onDone;
}

void BoardPanel::FinishSlide() {
    if (const std::function<void()> onDone = EndSlide()) {
        onDone();
    }
}

void BoardPanel::CancelSlide() {
    EndSlide();
}

void BoardPanel::OnTimer(wxTimerEvent&) {
    if (!slide_.has_value()) {
        slideTimer_.Stop();
        return;
    }
    const int steps = static_cast<int>(slide_->path.size()) - 1;
    if (slideProgress(static_cast<double>(slideClock_.Time()), steps, kMsPerSlideStep).finished) {
        FinishSlide();
    } else {
        Refresh();
    }
}

void BoardPanel::UpdateCursor(const wxPoint& position) {
    bool hand = false;
    if (isClickable_ && !slide_.has_value() && GetClientRect().Contains(position)) {
        const wxSize size = GetClientSize();
        const BoardLayout layout(size.GetWidth(), size.GetHeight(), flipped_);
        const auto square = layout.squareAt(position.x, position.y);
        hand = square.has_value() && isClickable_(*square);
    }
    if (hand != handCursor_) {
        handCursor_ = hand;
        SetCursor(hand ? wxCursor(wxCURSOR_HAND) : wxNullCursor);
    }
}

void BoardPanel::OnMotion(wxMouseEvent& event) {
    UpdateCursor(event.GetPosition());
    event.Skip();
}

void BoardPanel::OnLeaveWindow(wxMouseEvent& event) {
    UpdateCursor(wxPoint(-1, -1));
    event.Skip();
}

void BoardPanel::SetCancelHandler(std::function<void()> handler) {
    onCancel_ = std::move(handler);
}

void BoardPanel::SetSquareClickHandler(std::function<void(Square)> handler) {
    onSquareClicked_ = std::move(handler);
}

void BoardPanel::SetFlipped(bool flipped) {
    flipped_ = flipped;
    // Start the keyboard cursor in the player's own half, on the same screen square either way.
    cursor_ = makeCursor(flipped ? Square{ 2, 7 } : Square{ 5, 0 }, flipped);
    Refresh();
}

void BoardPanel::OnPaint(wxPaintEvent&) {
    wxPaintDC dc(this);
    const std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
        return;
    }

    const wxSize size = GetClientSize();
    gc->SetBrush(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW)));
    gc->SetPen(wxNullPen);
    gc->DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

    const BoardLayout layout(size.GetWidth(), size.GetHeight(), flipped_);
    gc->Translate(layout.originX(), layout.originY());
    gc->Scale(layout.scale(), layout.scale());

    drawFrame(*gc);
    drawSquares(*gc, layout);
    if (showSquareNumbers_) {
        drawSquareNumbers(*gc, layout);
    }
    drawLastMove(*gc, layout, highlights_.lastMove);
    if (HasFocus()) {
        drawFocusCursor(*gc, layout, cursor_.square);
    }

    if (!slide_.has_value()) {
        drawHighlights(*gc, layout, highlights_);
        drawPieces(*gc, layout, board_);
        return;
    }

    // Mid-slide: the start board without the mover and without the pieces already jumped.
    const std::vector<Square>& path = slide_->path;
    const int steps = static_cast<int>(path.size()) - 1;
    const SlideProgress progress =
        slideProgress(static_cast<double>(slideClock_.Time()), steps, kMsPerSlideStep);
    Board shown = slide_->start;
    shown.clearSquare(path.front());
    for (int i = 0; i <= progress.segment; ++i) {
        const Square from = path[static_cast<std::size_t>(i)];
        const Square to = path[static_cast<std::size_t>(i) + 1];
        const bool jumped = std::abs(to.row - from.row) == 2;
        if (jumped && (i < progress.segment || progress.fraction >= 0.5)) {
            shown.clearSquare(capturedSquare(from, to));
        }
    }
    drawPieces(*gc, layout, shown);

    double fromX = 0.0;
    double fromY = 0.0;
    double toX = 0.0;
    double toY = 0.0;
    squareCenter(layout, path[static_cast<std::size_t>(progress.segment)], fromX, fromY);
    squareCenter(layout, path[static_cast<std::size_t>(progress.segment) + 1], toX, toY);
    const double t = easeInOut(progress.fraction);
    drawPiece(*gc, fromX + (toX - fromX) * t, fromY + (toY - fromY) * t, slide_->mover);
}

void BoardPanel::OnLeftDown(wxMouseEvent& event) {
    SetFocus();  // Takes keyboard focus from the name fields so Edit shortcuts reach the game.
    if (!onSquareClicked_) {
        return;
    }
    const wxSize size = GetClientSize();
    const BoardLayout layout(size.GetWidth(), size.GetHeight(), flipped_);
    const auto square = layout.squareAt(event.GetX(), event.GetY());
    if (square.has_value()) {
        if (isPlayableSquare(*square)) {
            cursor_ = makeCursor(*square, flipped_);  // Keyboard play carries on from here.
        }
        onSquareClicked_(*square);
    }
}

void BoardPanel::OnKeyDown(wxKeyEvent& event) {
    if (event.HasAnyModifiers()) {
        event.Skip();  // Menu shortcuts such as Cmd+Z.
        return;
    }
    const auto step = [&](CursorDirection direction) {
        cursor_ = moveCursor(cursor_, direction, flipped_);
        Refresh();
    };
    switch (event.GetKeyCode()) {
        case WXK_UP:
            step(CursorDirection::Up);
            break;
        case WXK_DOWN:
            step(CursorDirection::Down);
            break;
        case WXK_LEFT:
            step(CursorDirection::Left);
            break;
        case WXK_RIGHT:
            step(CursorDirection::Right);
            break;
        case WXK_SPACE:
        case WXK_RETURN:
        case WXK_NUMPAD_ENTER:
            // A held key must not select and deselect the piece over and over.
            if (onSquareClicked_ && !event.IsAutoRepeat()) {
                onSquareClicked_(cursor_.square);
            }
            break;
        case WXK_ESCAPE:
            if (onCancel_) {
                onCancel_();
            }
            break;
        default:
            event.Skip();
            break;
    }
}

void BoardPanel::OnSize(wxSizeEvent& event) {
    Refresh();
    event.Skip();
}

}  // namespace checkers
