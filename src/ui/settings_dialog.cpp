#include "ui/settings_dialog.h"

namespace checkers {

SettingsDialog::SettingsDialog(wxWindow* parent, const Settings& current,
                               std::function<void(const Settings&)> preview)
    : wxDialog(parent, wxID_ANY, "Settings"), preview_(std::move(preview)) {
    mute_ = new wxCheckBox(this, wxID_ANY, "Mute sound");
    mute_->SetValue(current.soundMuted);
    volume_ = new wxSlider(this, wxID_ANY, current.soundVolume, 0, kMaxVolume, wxDefaultPosition,
                           wxSize(260, -1));

    auto* volumeRow = new wxBoxSizer(wxHORIZONTAL);
    volumeRow->Add(new wxStaticText(this, wxID_ANY, "Volume"),
                   wxSizerFlags().CenterVertical().Border(wxRIGHT, 10));
    volumeRow->Add(volume_, wxSizerFlags(1).CenterVertical());

    auto* box = new wxStaticBoxSizer(wxVERTICAL, this, "Sound");
    box->Add(mute_, wxSizerFlags().Border(wxALL, 8));
    box->Add(volumeRow, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, 8));

    auto* layout = new wxBoxSizer(wxVERTICAL);
    layout->Add(box, wxSizerFlags().Expand().Border(wxALL, 12));
    layout->Add(CreateStdDialogButtonSizer(wxOK | wxCANCEL),
                wxSizerFlags().Expand().Border(wxALL, 12));
    SetSizerAndFit(layout);
    UpdateEnabled();

    mute_->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { UpdateEnabled(); });
    // Fires when the slider is released or moved with the keyboard, not continuously while it
    // is dragged, so the sample plays once per choice.
    volume_->Bind(wxEVT_SCROLL_CHANGED, [this](wxScrollEvent& event) {
        if (preview_) {
            preview_(settings());
        }
        event.Skip();
    });
}

Settings SettingsDialog::settings() const {
    Settings result;
    result.soundMuted = mute_->GetValue();
    result.soundVolume = volume_->GetValue();
    return result;
}

void SettingsDialog::UpdateEnabled() {
    volume_->Enable(!mute_->GetValue());
}

}  // namespace checkers
