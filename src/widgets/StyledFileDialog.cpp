#include "wxCustomization/widgets/StyledFileDialog.h"

#include "wxCustomization/Theme.h"
#include "wxCustomization/widgets/StyledButton.h"
#include "wxCustomization/widgets/StyledLabel.h"
#include "wxCustomization/widgets/StyledLineEdit.h"
#include "wxCustomization/widgets/StyledPanel.h"
#include "wxCustomization/widgets/StyledTable.h"
#include "wxCustomization/widgets/StyledTitleBar.h"

#include <wx/sizer.h>
#include <wx/stdpaths.h>
#include <wx/textctrl.h>

#include <algorithm>
#include <system_error>

namespace wxCustomization {

namespace {

wxString PathText(const std::filesystem::path& path)
{
    return wxString(path.wstring());
}

std::filesystem::path PathFromText(const wxString& text)
{
    return std::filesystem::path(std::wstring(text.wc_str()));
}

} // namespace

StyledFileDialog::StyledFileDialog(wxWindow* parent,
                                   const wxString& caption,
                                   const wxString& initial_path)
    : wxDialog(parent, wxID_ANY, caption, wxDefaultPosition, wxDefaultSize, wxNO_BORDER)
{
    m_surface = new StyledPanel(this, wxID_ANY);
    m_titleBar = new StyledTitleBar(m_surface, wxID_ANY);
    m_titleBar->SetTitle(caption);
    m_titleBar->SetCaptionButtons(1 << StyledTitleBar::BtnClose);
    m_background = new StyledPanel(m_surface, wxID_ANY);

    m_path = new StyledLineEdit(m_background, wxID_ANY, initial_path);
    m_error = new StyledLabel(m_background, wxID_ANY, wxEmptyString);
    m_error->AddStyleClass("error-text");
    m_table = new StyledTable(m_background, wxID_ANY);
    m_table->SetColumns({{"Name", 300}, {"Type", 80}});
    m_table->SetCellProvider([this](int row, int column) -> wxString {
        if (row < 0 || static_cast<std::size_t>(row) >= m_entries.size()) {
            return {};
        }
        const auto& entry = m_entries[static_cast<std::size_t>(row)];
        return column == 0 ? entry.name
                           : wxString::FromUTF8(entry.directory ? "Папка" : "Файл");
    });
    m_table->SetOnSelectionChanged([this](int row) { UpdateSelection(row); });
    m_table->SetOnRowActivated([this](int) { ActivateSelection(); });

    m_upButton = new StyledButton(m_background, wxID_ANY, wxString::FromUTF8("Вверх"));
    m_chooseButton = new StyledButton(m_background, wxID_ANY, wxString::FromUTF8("Выбрать"));
    m_chooseButton->AddStyleClass("primary-button");
    m_cancelButton = new StyledButton(m_background, wxID_ANY, wxString::FromUTF8("Отмена"));
    m_upButton->SetName("styled-file-up");
    m_chooseButton->SetName("styled-file-choose");
    m_cancelButton->SetName("styled-file-cancel");
    m_upButton->SetMinSize(FromDIP(wxSize(80, 28)));
    m_chooseButton->SetMinSize(FromDIP(wxSize(80, 28)));
    m_cancelButton->SetMinSize(FromDIP(wxSize(80, 28)));

    auto* pathRow = new wxBoxSizer(wxHORIZONTAL);
    pathRow->Add(m_path, 1, wxEXPAND | wxRIGHT, 8);
    pathRow->Add(m_upButton, 0, wxALIGN_CENTER_VERTICAL);
    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    buttons->AddStretchSpacer();
    buttons->Add(m_cancelButton, 0, wxRIGHT, 8);
    buttons->Add(m_chooseButton, 0);
    auto* body = new wxBoxSizer(wxVERTICAL);
    body->Add(pathRow, 0, wxEXPAND | wxBOTTOM, 8);
    body->Add(m_error, 0, wxEXPAND | wxBOTTOM, 6);
    body->Add(m_table, 1, wxEXPAND | wxBOTTOM, 10);
    body->Add(buttons, 0, wxEXPAND);
    m_background->SetSizer(body);

    auto* mainSizer = new wxBoxSizer(wxVERTICAL);
    mainSizer->Add(m_titleBar, 0, wxEXPAND);
    mainSizer->Add(m_background, 1, wxEXPAND | wxALL, 10);
    m_surface->SetSizer(mainSizer);
    auto* dialogSizer = new wxBoxSizer(wxVERTICAL);
    dialogSizer->Add(m_surface, 1, wxEXPAND);
    SetSizer(dialogSizer);
    SetMinSize(wxSize(460, 300));
    SetSize(wxSize(520, 340));
    CentreOnParent();

    m_upButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_currentDirectory.has_parent_path() &&
            m_currentDirectory.parent_path() != m_currentDirectory) {
            LoadDirectory(m_currentDirectory.parent_path());
        }
    });
    m_chooseButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Choose(); });
    m_cancelButton->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });
    m_path->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent&) { Choose(); });

    std::filesystem::path initial = PathFromText(initial_path);
    std::error_code error;
    if (initial.empty()) {
        initial = std::filesystem::current_path(error);
    }
    if (std::filesystem::is_regular_file(initial, error)) {
        m_path->SetValue(PathText(initial));
        initial = initial.parent_path();
    }
    if (!std::filesystem::is_directory(initial, error)) {
        initial = std::filesystem::current_path(error);
    }
    LoadDirectory(initial);
}

void StyledFileDialog::SetStyleSheet(StyleSheet* sheet)
{
    m_titleBar->SetStyleSheet(sheet);
    Theme::ApplyTo(m_surface, sheet);
    Layout();
}

wxString StyledFileDialog::GetPath() const
{
    return m_path->GetValue();
}

void StyledFileDialog::LoadDirectory(const std::filesystem::path& directory)
{
    std::vector<Entry> entries;
    std::error_code error;
    for (std::filesystem::directory_iterator iterator(directory, error), end;
         !error && iterator != end;
         iterator.increment(error)) {
        const auto path = iterator->path();
        const bool isDirectory = std::filesystem::is_directory(path, error);
        const bool isFile = std::filesystem::is_regular_file(path, error);
        if (error || (!isDirectory && !isFile)) {
            error.clear();
            continue;
        }
        entries.push_back(Entry{path, PathText(path.filename()), isDirectory});
    }
    if (error) {
        m_error->SetLabel(wxString::FromUTF8("Не удалось открыть каталог: ") + PathText(directory));
        return;
    }
    std::sort(entries.begin(), entries.end(), [](const Entry& left, const Entry& right) {
        if (left.directory != right.directory) {
            return left.directory > right.directory;
        }
        return left.name < right.name;
    });
    m_currentDirectory = directory;
    m_entries = std::move(entries);
    m_error->SetLabel({});
    m_path->SetValue(PathText(m_currentDirectory));
    m_table->SetRowCount(static_cast<int>(m_entries.size()));
    m_table->SetSelectedRow(-1);
    m_table->RefreshRows();
    Layout();
}

void StyledFileDialog::UpdateSelection(int row)
{
    if (row < 0 || static_cast<std::size_t>(row) >= m_entries.size()) {
        return;
    }
    m_path->SetValue(PathText(m_entries[static_cast<std::size_t>(row)].path));
}

void StyledFileDialog::ActivateSelection()
{
    Choose();
}

void StyledFileDialog::Choose()
{
    const std::filesystem::path selected = PathFromText(m_path->GetValue());
    std::error_code error;
    if (std::filesystem::is_directory(selected, error)) {
        LoadDirectory(selected);
        return;
    }
    if (std::filesystem::is_regular_file(selected, error)) {
        EndModal(wxID_OK);
        return;
    }
    m_error->SetLabel(wxString::FromUTF8("Выберите существующий файл"));
}

} // namespace wxCustomization
