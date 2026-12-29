#include <wx/wx.h>

class MainFrame : public wxFrame {
   public:
    MainFrame();
};

class RoyalCheckersApp : public wxApp {
   public:
    bool OnInit() override;
};

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "Royal Checkers", wxDefaultPosition, wxSize(960, 640)) {
    SetMinSize(wxSize(640, 480));
    Centre();
}

bool RoyalCheckersApp::OnInit() {
    auto* frame = new MainFrame();
    frame->Show(true);
    return true;
}

wxIMPLEMENT_APP(RoyalCheckersApp);
