#include <wx/wx.h>

#include "ui/main_frame.h"

class RoyalCheckersApp : public wxApp {
public:
    bool OnInit() override;
};

bool RoyalCheckersApp::OnInit() {
    auto* frame = new checkers::MainFrame();
    frame->Show(true);
    return true;
}

wxIMPLEMENT_APP(RoyalCheckersApp);
