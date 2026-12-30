#pragma once

#include <wx/graphics.h>
#include <wx/wx.h>

#include "game/board.h"

namespace checkers {

// Half the width of a piece in the units drawPiece draws in; scale the context to draw it smaller.
constexpr double kPieceRadius = 25.0;

wxGraphicsPen strokePen(wxGraphicsContext& gc, const wxColour& colour, double width);

bool isDarkAppearance();

// The background behind the board and sidebar: a warm off-white in light mode (so it sits well
// with the wood), the system window color in dark mode.
wxColour pageColour();

// Draws a piece centred on (cx, cy): turned-wood rings, a dotted rim for Red and a solid one for
// Black (so the sides differ by shape as well as color), and a crown for a king.
void drawPiece(wxGraphicsContext& gc, double cx, double cy, const Piece& piece);

}  // namespace checkers
