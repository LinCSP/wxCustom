#pragma once

#include <wx/dialog.h>

#include <filesystem>
#include <vector>

#include "wxCustomization/StyleSheet.h"

namespace wxCustomization {

class StyledButton;
class StyledLabel;
class StyledLineEdit;
class StyledPanel;
class StyledTable;
class StyledTitleBar;

/// A client-side decorated file picker built entirely from styled widgets.
/// The dialog lists directories before regular files, supports keyboard and
/// mouse activation and never opens a native platform file dialog.
class StyledFileDialog : public wxDialog {
public:
    StyledFileDialog(wxWindow* parent,
                     const wxString& caption,
                     const wxString& initial_path = wxEmptyString);

    /// Apply one stylesheet to the title bar, browser controls and buttons.
    void SetStyleSheet(StyleSheet* sheet);

    /// Return the confirmed file path or the path currently entered by the user.
    wxString GetPath() const;

private:
    struct Entry {
        std::filesystem::path path;
        wxString name;
        bool directory = false;
    };

    void LoadDirectory(const std::filesystem::path& directory);
    void ActivateSelection();
    void Choose();
    void UpdateSelection(int row);

    StyledPanel* m_surface = nullptr;
    StyledTitleBar* m_titleBar = nullptr;
    StyledPanel* m_background = nullptr;
    StyledLineEdit* m_path = nullptr;
    StyledLabel* m_error = nullptr;
    StyledTable* m_table = nullptr;
    StyledButton* m_upButton = nullptr;
    StyledButton* m_chooseButton = nullptr;
    StyledButton* m_cancelButton = nullptr;
    std::filesystem::path m_currentDirectory;
    std::vector<Entry> m_entries;
};

} // namespace wxCustomization
