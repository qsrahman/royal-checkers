#include "ui/piece_art.h"

namespace checkers {

namespace {

// Palette from the "Classic Maple & Walnut" direction recorded in DECISIONS.md.
const wxColour kRedLight(0xB8, 0x34, 0x2B);
const wxColour kRedDark(0x74, 0x19, 0x14);
const wxColour kBlackLight(0x2A, 0x21, 0x1D);
const wxColour kBlackDark(0x10, 0x0D, 0x0B);
const wxColour kCrownGold(0xF0, 0xD7, 0x9C);
const wxColour kCrownEdge(0xB0, 0x86, 0x32);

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

}  // namespace

wxGraphicsPen strokePen(wxGraphicsContext& gc, const wxColour& colour, double width) {
    return gc.CreatePen(wxGraphicsPenInfo(colour).Width(width));
}

bool isDarkAppearance() {
    return wxSystemSettings::GetAppearance().IsDark();
}

wxColour pageColour() {
    return isDarkAppearance() ? wxSystemSettings::GetColour(wxSYS_COLOUR_3DFACE)
                              : wxColour(0xF5, 0xF0, 0xE6);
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

}  // namespace checkers
