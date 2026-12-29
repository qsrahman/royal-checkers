#include "ui/main_frame.h"

namespace checkers {

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "Royal Checkers", wxDefaultPosition, wxSize(960, 640)),
      boardPanel_(new BoardPanel(this)) {
    SetMinSize(wxSize(480, 400));
    boardPanel_->SetBoard(game_.board());
    Centre();
}

}  // namespace checkers
