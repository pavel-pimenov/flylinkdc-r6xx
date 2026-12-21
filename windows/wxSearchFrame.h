#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>

class wxSearchFrame : public wxPanel
{
	public:
		explicit wxSearchFrame(wxWindow* p_parent, const wxString& p_initialQuery = wxEmptyString);

	private:
		wxTextCtrl* m_pSearchCtrl = nullptr;
		wxListCtrl* m_pResults = nullptr;
};
