#pragma once
#include <wx/wx.h>
#include <wx/treectrl.h>
#include <wx/simplebook.h>

class wxSettingsDialog : public wxDialog
{
	public:
		explicit wxSettingsDialog(wxWindow* p_parent);

	private:
		void onTreeSelChanged(wxTreeEvent& p_event);
		void addPage(const wxString& p_name, wxWindow* p_page);

		wxTreeCtrl* m_pTree = nullptr;
		wxSimplebook* m_pBook = nullptr;
		wxDECLARE_EVENT_TABLE();
};
