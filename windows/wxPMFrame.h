#pragma once
#include <wx/wx.h>
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/HintedUser.h"
#endif

class wxPMFrame : public wxPanel
{
	public:
		wxPMFrame(wxWindow* p_parent, const wxString& p_nick
#ifdef FLYLINKDC_WITH_CORE
			, const HintedUser& p_user = HintedUser()
#endif
		);
#ifdef FLYLINKDC_WITH_CORE
		const HintedUser& getUser() const { return m_user; }
		void appendMessage(const wxString& p_line);
#endif

	private:
		void onInputEnter(wxCommandEvent& p_event);
		wxString m_nick;
#ifdef FLYLINKDC_WITH_CORE
		HintedUser m_user;
#endif
		wxTextCtrl* m_pChat = nullptr;
		wxTextCtrl* m_pInput = nullptr;
		wxDECLARE_EVENT_TABLE();
};
