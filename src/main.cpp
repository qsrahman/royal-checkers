#include <wx/wx.h>

#include "ui/main_frame.h"

class RoyalCheckersApp : public wxApp {
public:
    bool OnInit() override;
};

bool RoyalCheckersApp::OnInit() {
#ifdef __WXOSX_COCOA__
    // The game uses one window; automatic tabbing would only add "Show Tab Bar" and "Show All Tabs"
    // to the View menu.
    OSXEnableAutomaticTabbing(false);
#endif
    auto* frame = new checkers::MainFrame();
    frame->Show(true);
    return true;
}

wxIMPLEMENT_APP(RoyalCheckersApp);
