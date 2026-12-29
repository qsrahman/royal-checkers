#include "ui/statistics_dialog.h"

#include <vector>

#include "ui/game_text.h"

namespace checkers {

namespace {

constexpr int kPad = 8;

// A table of text cells: the first row and column are headings.
wxSizer* makeTable(wxWindow* parent, int columns, const std::vector<std::vector<wxString>>& rows) {
    auto* grid = new wxFlexGridSizer(columns, kPad, 2 * kPad);
    for (std::size_t row = 0; row < rows.size(); ++row) {
        for (std::size_t column = 0; column < rows[row].size(); ++column) {
            auto* cell = new wxStaticText(parent, wxID_ANY, rows[row][column]);
            if (row == 0 || column == 0) {
                wxFont font = cell->GetFont();
                font.SetWeight(wxFONTWEIGHT_BOLD);
                cell->SetFont(font);
            }
            grid->Add(cell, wxSizerFlags().Align(column == 0 ? wxALIGN_LEFT : wxALIGN_RIGHT));
        }
    }
    return grid;
}

wxString number(int value) {
    return wxString::Format("%d", value);
}

std::vector<wxString> computerRow(const wxString& label, const ComputerRecord& record) {
    return { label, number(record.games()), number(record.wins), number(record.losses),
             number(record.draws) };
}

}  // namespace

StatisticsDialog::StatisticsDialog(wxWindow* parent, const Statistics& statistics)
    : wxDialog(parent, wxID_ANY, "Statistics") {
    auto* computer = new wxStaticBoxSizer(wxVERTICAL, this, "Against the computer (your results)");
    computer->Add(makeTable(computer->GetStaticBox(), 5,
                            { { "", "Games", "Won", "Lost", "Drawn" },
                              computerRow(difficultyName(Difficulty::Easy), statistics.easy),
                              computerRow(difficultyName(Difficulty::Medium), statistics.medium),
                              computerRow(difficultyName(Difficulty::Hard), statistics.hard),
                              computerRow("All", statistics.totalVsComputer()) }),
                  wxSizerFlags().Border(wxALL, kPad));

    auto* local = new wxStaticBoxSizer(wxVERTICAL, this, "Two players");
    local->Add(
        makeTable(local->GetStaticBox(), 5,
                  { { "", "Games", "Black won", "Red won", "Drawn" },
                    { "All", number(statistics.local.games()), number(statistics.local.blackWins),
                      number(statistics.local.redWins), number(statistics.local.draws) } }),
        wxSizerFlags().Border(wxALL, kPad));

    auto* overall = new wxStaticBoxSizer(wxVERTICAL, this, "Overall");
    overall->Add(makeTable(overall->GetStaticBox(), 2,
                           { { "Games played", number(statistics.totalGames()) },
                             { "Drawn", number(statistics.totalDraws()) } }),
                 wxSizerFlags().Border(wxALL, kPad));

    auto* layout = new wxBoxSizer(wxVERTICAL);
    layout->Add(computer, wxSizerFlags().Expand().Border(wxALL, kPad));
    layout->Add(local, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, kPad));
    layout->Add(overall, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, kPad));
    layout->Add(CreateStdDialogButtonSizer(wxOK), wxSizerFlags().Expand().Border(wxALL, kPad));
    SetSizerAndFit(layout);
}

}  // namespace checkers
