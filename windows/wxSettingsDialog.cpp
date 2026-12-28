#include <cstdint>
#include <exception>
#include "wxSettingsDialog.h"
#include <wx/statline.h>

enum { ID_SETTINGS_TREE = wxID_HIGHEST + 400 };

wxBEGIN_EVENT_TABLE(wxSettingsDialog, wxDialog)
	EVT_TREE_SEL_CHANGED(ID_SETTINGS_TREE, wxSettingsDialog::onTreeSelChanged)
wxEND_EVENT_TABLE()

namespace {
class IntTreeData : public wxTreeItemData {
public:
	explicit IntTreeData(int p_value) : m_value(p_value) {}
	int GetValue() const { return m_value; }
private:
	int m_value;
};

static wxPanel* makePage(wxWindow* p_parent, const wxString& p_title, const std::initializer_list<wxString>& p_lines)
{
	wxPanel* l_p = new wxPanel(p_parent);
	wxBoxSizer* l_s = new wxBoxSizer(wxVERTICAL);
	wxStaticText* l_hdr = new wxStaticText(l_p, wxID_ANY, p_title);
	wxFont l_f = l_hdr->GetFont(); l_f.MakeBold(); l_f.SetPointSize(l_f.GetPointSize() + 2); l_hdr->SetFont(l_f);
	l_s->Add(l_hdr, 0, wxALL, 10);
	l_s->Add(new wxStaticLine(l_p), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
	for (const auto& l_line : p_lines)
		l_s->Add(new wxStaticText(l_p, wxID_ANY, l_line), 0, wxLEFT | wxRIGHT | wxBOTTOM, 10);
	l_s->AddStretchSpacer(1);
	l_s->Add(new wxStaticText(l_p, wxID_ANY, "(Stub page - port from corresponding WTL settings page)"), 0, wxALL, 10);
	l_p->SetSizer(l_s);
	return l_p;
}
}

wxSettingsDialog::wxSettingsDialog(wxWindow* p_parent)
	: wxDialog(p_parent, wxID_ANY, "Settings", wxDefaultPosition, wxSize(860, 560), wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER)
{
	wxBoxSizer* l_root = new wxBoxSizer(wxVERTICAL);
	wxBoxSizer* l_main = new wxBoxSizer(wxHORIZONTAL);

	m_pTree = new wxTreeCtrl(this, ID_SETTINGS_TREE, wxDefaultPosition, wxSize(200, -1), wxTR_HAS_BUTTONS | wxTR_HIDE_ROOT | wxTR_SINGLE);
	m_pBook = new wxSimplebook(this, wxID_ANY);

	wxTreeItemId l_rootId = m_pTree->AddRoot("root");
	auto l_add = [&](const wxString& p_name, wxWindow* p_page) {
		int l_idx = (int)m_pBook->GetPageCount();
		m_pBook->AddPage(p_page, p_name);
		wxTreeItemId l_id = m_pTree->AppendItem(l_rootId, p_name);
		m_pTree->SetItemData(l_id, new IntTreeData(l_idx));
	};

	l_add("General", makePage(m_pBook, "General", {"Nick:", "Description:", "Email:", "Default download directory:", "Language:"}));
	l_add("Connection", makePage(m_pBook, "Connection", {"Active/Passive mode", "Ports (TCP/UDP/TLS)", "External IP / DHT", "Proxy settings (separate page in WTL)"}));
	l_add("Downloads", makePage(m_pBook, "Downloads", {"Default download directory", "Temp directory", "Download limits / segments", "Queue behavior"}));
	l_add("Sharing", makePage(m_pBook, "Sharing", {"Shared directories", "Upload slots", "Hashing / refresh options"}));
	l_add("Appearance", makePage(m_pBook, "Appearance", {"Theme (light/dark)", "Fonts/colors", "Timestamps / formatting", "Language"}));
	l_add("Advanced", makePage(m_pBook, "Advanced", {"Expert options", "Logs", "Security/Certificates"}));
	l_add("About", makePage(m_pBook, "About / Diagnostics", {"Build: wxWidgets migration scaffold", "Core: not wired", "Use Help/About for version details in final port"}));

	wxTreeItemIdValue l_cookie;
	wxTreeItemId l_first = m_pTree->GetFirstChild(l_rootId, l_cookie);
	if (l_first.IsOk())
		m_pTree->SelectItem(l_first);

	l_main->Add(m_pTree, 0, wxEXPAND | wxALL, 8);
	l_main->Add(m_pBook, 1, wxEXPAND | wxALL, 8);
	l_root->Add(l_main, 1, wxEXPAND);
	l_root->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT, 8);
	l_root->Add(CreateStdDialogButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 10);
	SetSizer(l_root);
}

void wxSettingsDialog::addPage(const wxString& /*p_name*/, wxWindow* /*p_page*/) {}

void wxSettingsDialog::onTreeSelChanged(wxTreeEvent& p_event)
{
	wxTreeItemId l_id = p_event.GetItem();
	if (!l_id.IsOk()) return;
	auto* l_data = static_cast<IntTreeData*>(m_pTree->GetItemData(l_id));
	if (!l_data) return;
	int l_idx = l_data->GetValue();
	if (l_idx >= 0 && l_idx < (int)m_pBook->GetPageCount())
		m_pBook->SetSelection((size_t)l_idx);
}
