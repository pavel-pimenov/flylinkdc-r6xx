#pragma once
#include <wx/wx.h>

class wxPMFrame : public wxPanel
{
	public:
		wxPMFrame(wxWindow* p_parent, const wxString& p_nick);

	private:
		void onInputEnter(wxCommandEvent& p_event);
		wxString m_nick;
		wxTextCtrl* m_pChat = nullptr;
		wxTextCtrl* m_pInput = nullptr;
		wxDECLARE_EVENT_TABLE();
};
