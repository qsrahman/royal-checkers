#include "ui/sidebar_panel.h"

#include <algorithm>
#include <memory>

#include "ui/game_text.h"
#include "ui/piece_art.h"

namespace checkers {

namespace {

constexpr int kPad = 14;
constexpr int kCardPad = 10;
constexpr int kGap = 8;
constexpr int kCardPieceSize = 40;
constexpr int kStatusPieceSize = 26;
constexpr int kNumberColumnWidth = 40;
// Characters, so at most 160 bytes of UTF-8: always within what a save file accepts.
constexpr int kMaxNameLength = 40;
constexpr int kPiecesPerSide = 12;
constexpr double kCardRadius = 10.0;

const wxColour kAccentGold(0xFF, 0xD2, 0x4A);
// Marks whose turn it is with a shape and a word, not only a highlight.
const wxString kToMoveText = wxString::FromUTF8("\xE2\x96\xB6 To move");

void call(const std::function<void()>& handler) {
    if (handler) {
        handler();
    }
}

wxString defaultName(Side side) {
    return side == Side::Black ? "Player 1" : "Player 2";
}

// `from` moved `amount` of the way towards `to`.
wxColour blend(const wxColour& from, const wxColour& to, double amount) {
    return wxColour(wxColour::AlphaBlend(to.Red(), from.Red(), amount),
                    wxColour::AlphaBlend(to.Green(), from.Green(), amount),
                    wxColour::AlphaBlend(to.Blue(), from.Blue(), amount));
}

}  // namespace

// A softly filled rounded panel. With the accent on it gets a gold border and tint, which is
// always paired with text or a shape elsewhere, never the only signal.
class CardPanel : public wxPanel {
public:
    explicit CardPanel(wxWindow* parent) : wxPanel(parent, wxID_ANY) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, &CardPanel::OnPaint, this);
    }

    void SetAccent(bool accent) {
        if (accent != accent_) {
            accent_ = accent;
            Refresh();
        }
    }

private:
    void OnPaint(wxPaintEvent&) {
        wxPaintDC dc(this);
        const std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
        if (!gc) {
            return;
        }
        // The page and a card off it: lighter in dark mode, white with a warm edge and a faint
        // shadow in light mode.
        const wxColour page = pageColour();
        const wxColour fill = isDarkAppearance() ? page.ChangeLightness(128)
                                                 : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW);
        const wxColour edge =
            isDarkAppearance() ? page.ChangeLightness(140) : wxColour(0xD9, 0xCE, 0xBA);
        const wxSize size = GetClientSize();

        gc->SetBrush(wxBrush(page));
        gc->SetPen(wxNullPen);
        gc->DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

        if (!isDarkAppearance()) {
            gc->SetBrush(wxBrush(wxColour(0x50, 0x32, 0x14, 22)));
            gc->DrawRoundedRectangle(1.0, 2.0, size.GetWidth() - 2.0, size.GetHeight() - 2.0,
                                     kCardRadius);
        }
        const double tint = isDarkAppearance() ? 0.16 : 0.28;
        gc->SetBrush(wxBrush(accent_ ? blend(fill, kAccentGold, tint) : fill));
        gc->SetPen(strokePen(*gc, accent_ ? kAccentGold : edge, accent_ ? 2.0 : 1.0));
        gc->DrawRoundedRectangle(1.0, 1.0, size.GetWidth() - 3.0, size.GetHeight() - 3.0,
                                 kCardRadius);
    }

    bool accent_ = false;
};

// A piece of one side, drawn with the same art as the board.
class PieceSwatch : public wxWindow {
public:
    PieceSwatch(wxWindow* parent, Side side, int size)
        : wxWindow(parent, wxID_ANY), side_(side), size_(size) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(wxSize(size_, size_));
        Bind(wxEVT_PAINT, &PieceSwatch::OnPaint, this);
    }

    void SetSide(Side side) {
        if (side != side_) {
            side_ = side;
            Refresh();
        }
    }

private:
    void OnPaint(wxPaintEvent&) {
        wxPaintDC dc(this);
        const std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
        if (!gc) {
            return;
        }
        const double scale = (size_ / 2.0 - 1.0) / kPieceRadius;
        gc->Translate(size_ / 2.0, size_ / 2.0);
        gc->Scale(scale, scale);
        drawPiece(*gc, 0, -1, Piece{ side_, PieceType::Man });
    }

    Side side_;
    int size_;
};

// The twelve starting pieces of the opponent as small discs: filled for each one captured,
// an empty outline for the rest, with the count in words beside them.
class CapturedStrip : public wxWindow {
public:
    CapturedStrip(wxWindow* parent, Side capturedSide)
        : wxWindow(parent, wxID_ANY), side_(capturedSide) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(wxSize(kSlot * kPiecesPerSide + 88, 20));
        Bind(wxEVT_PAINT, &CapturedStrip::OnPaint, this);
    }

    void SetCount(int count) {
        if (count != count_) {
            count_ = count;
            SetToolTip(wxString::Format("Captured: %d", count_));
            Refresh();
        }
    }

private:
    static constexpr int kSlot = 12;

    void OnPaint(wxPaintEvent&) {
        wxPaintDC dc(this);
        const std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
        if (!gc) {
            return;
        }
        const wxColour text = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
        const double centreY = GetClientSize().GetHeight() / 2.0;
        const double scale = 5.5 / kPieceRadius;
        for (int i = 0; i < kPiecesPerSide; ++i) {
            const double centreX = kSlot / 2.0 + i * kSlot;
            if (i < count_) {
                gc->PushState();
                gc->Translate(centreX, centreY);
                gc->Scale(scale, scale);
                drawPiece(*gc, 0, 0, Piece{ side_, PieceType::Man });
                gc->PopState();
            } else {
                gc->SetBrush(*wxTRANSPARENT_BRUSH);
                gc->SetPen(
                    strokePen(*gc, wxColour(text.Red(), text.Green(), text.Blue(), 70), 1.0));
                gc->DrawEllipse(centreX - 5.0, centreY - 5.0, 10.0, 10.0);
            }
        }
        gc->SetFont(GetFont().Smaller(), text);
        gc->DrawText(wxString::Format("Captured: %d", count_), kSlot * kPiecesPerSide + 8,
                     centreY - 7);
    }

    Side side_;
    int count_ = -1;  // Forces the first SetCount to draw.
};

SidebarPanel::SidebarPanel(wxWindow* parent) : wxPanel(parent, wxID_ANY) {
    SetMinSize(wxSize(340, -1));

    auto* root = new wxBoxSizer(wxVERTICAL);

    black_ = BuildPlayerCard(Side::Black);
    red_ = BuildPlayerCard(Side::Red);
    root->Add(black_.card, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxTOP, kPad));
    root->AddSpacer(kGap);
    root->Add(red_.card, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT, kPad));

    statusCard_ = new CardPanel(this);
    statusPiece_ = new PieceSwatch(statusCard_, Side::Black, kStatusPieceSize);
    status_ = new wxStaticText(statusCard_, wxID_ANY, "");
    status_->SetFont(status_->GetFont().Bold().Larger());
    auto* statusBox = new wxBoxSizer(wxHORIZONTAL);
    statusBox->Add(statusPiece_,
                   wxSizerFlags().CenterVertical().Border(wxLEFT | wxTOP | wxBOTTOM, kCardPad + 2));
    statusBox->Add(status_, wxSizerFlags(1).CenterVertical().Border(wxALL, kCardPad + 2));
    statusCard_->SetSizer(statusBox);
    root->Add(statusCard_, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxTOP, kPad));

    auto* historyLabel = new wxStaticText(this, wxID_ANY, "MOVE HISTORY");
    historyLabel->SetFont(historyLabel->GetFont().Smaller().Bold());
    historyLabel->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
    root->Add(historyLabel, wxSizerFlags().Border(wxLEFT | wxRIGHT | wxTOP, kPad));

    historyCard_ = new CardPanel(this);
    history_ = new wxListCtrl(historyCard_, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                              wxLC_REPORT | wxLC_SINGLE_SEL);
    history_->InsertColumn(0, "#");
    history_->InsertColumn(1, "Black");
    history_->InsertColumn(2, "Red");
    auto* historyBox = new wxBoxSizer(wxVERTICAL);
    historyBox->Add(history_, wxSizerFlags(1).Expand().Border(wxALL, kGap / 2));
    historyCard_->SetSizer(historyBox);
    root->Add(historyCard_, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT | wxTOP, kGap));

    noMoves_ = new wxStaticText(this, wxID_ANY, "No moves yet", wxDefaultPosition, wxDefaultSize,
                                wxALIGN_CENTRE_HORIZONTAL);
    noMoves_->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
    root->Add(noMoves_, wxSizerFlags(1).Expand().Border(wxALL, kPad));
    noMoves_->Hide();

    auto* turnButtons = new wxBoxSizer(wxHORIZONTAL);
    undoButton_ = new wxButton(this, wxID_ANY, "Undo");
    redoButton_ = new wxButton(this, wxID_ANY, "Redo");
    turnButtons->Add(undoButton_, wxSizerFlags(1).Border(wxRIGHT, kGap / 2));
    turnButtons->Add(redoButton_, wxSizerFlags(1).Border(wxLEFT, kGap / 2));
    root->Add(turnButtons, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxTOP, kPad));

    auto* gameButtons = new wxBoxSizer(wxHORIZONTAL);
    auto* newGame = new wxButton(this, wxID_ANY, "New Game");
    auto* restart = new wxButton(this, wxID_ANY, "Restart");
    gameButtons->Add(newGame, wxSizerFlags(1).Border(wxRIGHT, kGap / 2));
    gameButtons->Add(restart, wxSizerFlags(1).Border(wxLEFT, kGap / 2));
    root->Add(gameButtons, wxSizerFlags().Expand().Border(wxALL, kPad));

    SetSizer(root);

    // Native children draw on this; the cards paint the same color around themselves.
    ApplyPageColour();
    Bind(wxEVT_SYS_COLOUR_CHANGED, [this](wxSysColourChangedEvent& event) {
        ApplyPageColour();
        Refresh();
        event.Skip();
    });

    history_->Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
        FitHistoryColumns();
        event.Skip();
    });
    newGame->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onNewGame_); });
    restart->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onRestart_); });
    undoButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onUndo_); });
    redoButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { call(onRedo_); });
    black_.name->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { call(onNamesChanged_); });
    red_.name->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { call(onNamesChanged_); });
}

void SidebarPanel::ApplyPageColour() {
    if (isDarkAppearance()) {
        SetBackgroundColour(wxNullColour);
    } else {
        SetBackgroundColour(pageColour());
    }
}

SidebarPanel::PlayerRow SidebarPanel::BuildPlayerCard(Side side) {
    PlayerRow row;
    row.card = new CardPanel(this);
    auto* swatch = new PieceSwatch(row.card, side, kCardPieceSize);
    row.name = new wxTextCtrl(row.card, wxID_ANY, defaultName(side));
    row.name->SetMaxLength(kMaxNameLength);
    row.toMove = new wxStaticText(row.card, wxID_ANY, kToMoveText);
    row.toMove->SetFont(row.toMove->GetFont().Smaller().Bold());
    row.toMove->Hide();
    // The strip shows the opponent's pieces that this side has taken.
    row.captured = new CapturedStrip(row.card, opponentOf(side));

    auto* nameRow = new wxBoxSizer(wxHORIZONTAL);
    nameRow->Add(row.name, wxSizerFlags(1).CenterVertical());
    nameRow->Add(row.toMove, wxSizerFlags().CenterVertical().Border(wxLEFT, kGap));

    auto* details = new wxBoxSizer(wxVERTICAL);
    details->Add(nameRow, wxSizerFlags().Expand());
    details->Add(row.captured, wxSizerFlags().Border(wxTOP, kGap / 2));

    auto* box = new wxBoxSizer(wxHORIZONTAL);
    box->Add(swatch, wxSizerFlags().CenterVertical().Border(wxRIGHT, kCardPad));
    box->Add(details, wxSizerFlags(1).CenterVertical());

    auto* padded = new wxBoxSizer(wxVERTICAL);
    padded->Add(box, wxSizerFlags(1).Expand().Border(wxALL, kCardPad));
    row.card->SetSizer(padded);
    return row;
}

void SidebarPanel::FitHistoryColumns() {
    const int available = history_->GetClientSize().GetWidth() - kNumberColumnWidth;
    const int moveWidth = available > 0 ? available / 2 : 0;
    history_->SetColumnWidth(0, kNumberColumnWidth);
    history_->SetColumnWidth(1, moveWidth);
    history_->SetColumnWidth(2, moveWidth);
}

void SidebarPanel::SetComputerPlayer(std::optional<Side> side, const wxString& label) {
    // ChangeValue, unlike SetValue, does not report a name change: the owner redraws itself.
    for (const Side candidate : { Side::Black, Side::Red }) {
        PlayerRow& row = RowFor(candidate);
        if (side == candidate) {
            row.name->ChangeValue(label);
            row.name->Enable(false);
        } else if (computerSide_ == candidate) {
            row.name->ChangeValue(defaultName(candidate));
            row.name->Enable(true);
        }
    }
    computerSide_ = side;
}

wxString SidebarPanel::NameText(Side side) const {
    return (side == Side::Black ? black_ : red_).name->GetValue();
}

void SidebarPanel::SetNameText(Side side, const wxString& text) {
    // ChangeValue does not report a name change: the owner redraws itself.
    // A hand-edited save can hold a longer name than can be typed; SetMaxLength only limits typing.
    RowFor(side).name->ChangeValue(text.Left(kMaxNameLength));
}

wxString SidebarPanel::PlayerName(Side side) const {
    const PlayerRow& row = side == Side::Black ? black_ : red_;
    wxString name = row.name->GetValue();
    name.Trim(true).Trim(false);
    if (name.empty()) {
        return sideName(side);
    }
    return name;
}

void SidebarPanel::SetState(const SidebarState& state) {
    status_->SetLabel(state.status);
    // The piece takes the place of the side's color name; a draw has none.
    statusPiece_->Show(state.statusSide.has_value());
    if (state.statusSide) {
        statusPiece_->SetSide(*state.statusSide);
    }
    const int pieceSpace = state.statusSide ? kStatusPieceSize + kCardPad + 2 : 0;
    status_->Wrap(
        std::max(0, statusCard_->GetClientSize().GetWidth() - 2 * (kCardPad + 2) - pieceSpace));
    statusCard_->Layout();
    // Once the game is over nobody is to move; the card of a finished game is accented instead.
    statusCard_->SetAccent(!state.activeSide.has_value());

    for (const Side side : { Side::Black, Side::Red }) {
        PlayerRow& row = RowFor(side);
        const bool active = state.activeSide == side;
        row.card->SetAccent(active);
        row.toMove->Show(active);
        row.captured->SetCount(side == Side::Black ? state.blackCaptured : state.redCaptured);
        row.card->Layout();
    }

    // The list is rebuilt only when the history changed. Every selection click refreshes the
    // sidebar, and rebuilding would throw away where the player had scrolled to.
    if (state.history != shownHistory_) {
        history_->Freeze();
        history_->DeleteAllItems();
        long index = 0;
        for (const HistoryRow& row : state.history) {
            history_->InsertItem(index, wxString::FromUTF8(row.number));
            history_->SetItem(index, 1, wxString::FromUTF8(row.black));
            history_->SetItem(index, 2, wxString::FromUTF8(row.red));
            ++index;
        }
        if (index > 0) {
            history_->EnsureVisible(index - 1);
        }
        history_->Thaw();
        shownHistory_ = state.history;
    }
    const bool hasMoves = !state.history.empty();
    historyCard_->Show(hasMoves);
    noMoves_->Show(!hasMoves);

    undoButton_->Enable(state.canUndo);
    redoButton_->Enable(state.canRedo);
    Layout();
}

}  // namespace checkers
