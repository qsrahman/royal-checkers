#pragma once

#include <wx/wx.h>

#include <functional>

#include "storage/settings.h"

namespace checkers {

// Edits the sound settings. Nothing is applied until OK; moving the volume slider plays a sample
// through `preview` so the new level can be heard first.
class SettingsDialog : public wxDialog {
public:
    SettingsDialog(wxWindow* parent, const Settings& current,
                   std::function<void(const Settings&)> preview);

    Settings settings() const;

private:
    void UpdateEnabled();

    wxCheckBox* mute_;
    wxSlider* volume_;
    std::function<void(const Settings&)> preview_;
};

}  // namespace checkers
