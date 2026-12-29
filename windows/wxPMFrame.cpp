#include <cstdint>
#include <exception>
#include "wxPMFrame.h"
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/ClientManager.h"
#include "../client/Text.h"
#endif
enum { ID_PM_INPUT = wxID_HIGHEST + 500 };
wxBEGIN_EVENT_TABLE(wxPMFrame, wxPanel)
	EVT_TEXT_ENTER(ID_PM_INPUT, wxPMFrame::onInputEnter)
wxEND_EVENT_TABLE()

wxPMFrame::wxPMFrame(wxWindow* p_parent, const wxString& p_nick
#ifdef FLYLINKDC_WITH_CORE
	, const HintedUser& p_user
#endif
)
	: wxPanel(p_parent, wxID_ANY), m_nick(p_nick)
#ifdef FLYLINKDC_WITH_CORE
	, m_user(p_user)
#endif
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "Private message: " + m_nick), 0, wxALL, 4);
#ifdef FLYLINKDC_WITH_CORE
	const wxString l_intro = m_user.user
		? "*** PM session with " + m_nick + "\n"
		: "*** PM session with " + m_nick + " (user is offline)\n";
#else
	const wxString l_intro = "*** PM session with " + m_nick + "\n*** wxWidgets port: messaging not wired yet.\n";
#endif
	m_pChat = new wxTextCtrl(this, wxID_ANY, l_intro,
		wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY | wxTE_RICH2);
	m_pInput = new wxTextCtrl(this, ID_PM_INPUT, "", wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
	l_pSizer->Add(m_pChat, 1, wxEXPAND | wxLEFT | wxRIGHT, 4);
	l_pSizer->Add(m_pInput, 0, wxEXPAND | wxALL, 4);
	SetSizer(l_pSizer);
}

#ifdef FLYLINKDC_WITH_CORE
void wxPMFrame::appendMessage(const wxString& p_line)
{
	auto l_call = [this, p_line]() { if (m_pChat) m_pChat->AppendText(p_line + "\n"); };
	if (wxThread::IsMain()) l_call();
	else CallAfter(l_call);
}
#endif

void wxPMFrame::onInputEnter(wxCommandEvent& /*p_event*/)
{
	const wxString l_text = m_pInput->GetValue();
	if (l_text.empty()) return;
#ifdef FLYLINKDC_WITH_CORE
	bool l_thirdPerson = false;
	wxString l_body = l_text;
	if (l_body.StartsWith("/me ") || l_body.StartsWith("+me "))
	{
		l_thirdPerson = true;
		l_body = l_body.Mid(4);
	}
	if (m_user.user)
	{
		try
		{
			ClientManager::privateMessage(m_user, Text::fromT(l_body.ToStdWstring()), l_thirdPerson);
			m_pChat->AppendText((l_thirdPerson ? "* " + m_nick + " " : "<me> ") + l_body + "\n");
		}
		catch (const std::exception& e)
		{
			m_pChat->AppendText("*** PM send error: " + wxString::FromUTF8(e.what()) + "\n");
		}
	}
	else
	{
		m_pChat->AppendText("*** User is offline, message not sent\n");
	}
#else
	m_pChat->AppendText("<you> " + l_text + "\n");
#endif
	m_pInput->Clear();
}
