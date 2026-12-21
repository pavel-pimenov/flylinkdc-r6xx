#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/splitter.h>

class wxHubFrame : public wxPanel
{
	public:
		wxHubFrame(wxWindow* p_parent, const wxString& p_address);

		wxString GetAddress() const { return m_address; }

	private:
		void onSend(wxCommandEvent& p_event);
		void onInputEnter(wxCommandEvent& p_event);
		void onUserActivated(wxListEvent& p_event);

		wxString m_address;
		wxTextCtrl* m_pChat = nullptr;
		wxTextCtrl* m_pInput = nullptr;
		wxTextCtrl* m_pFilter = nullptr;
		wxListCtrl* m_pUsers = nullptr;

		wxDECLARE_EVENT_TABLE();
};
