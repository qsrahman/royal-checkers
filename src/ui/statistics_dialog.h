#pragma once

#include <wx/wx.h>

#include "storage/statistics.h"

namespace checkers {

// Shows the statistics: results against the computer by difficulty, local games, and overall
// totals. Read-only.
class StatisticsDialog : public wxDialog {
public:
    StatisticsDialog(wxWindow* parent, const Statistics& statistics);
};

}  // namespace checkers
