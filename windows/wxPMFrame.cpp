#include <cstdint>
#include <exception>
#include "wxPMFrame.h"
enum { ID_PM_INPUT = wxID_HIGHEST + 500 };
wxBEGIN_EVENT_TABLE(wxPMFrame, wxPanel)
	EVT_TEXT_ENTER(ID_PM_INPUT, wxPMFrame::onInputEnter)
wxEND_EVENT_TABLE()

wxPMFrame::wxPMFrame(wxWindow* p_parent, const wxString& p_nick)
	: wxPanel(p_parent, wxID_ANY), m_nick(p_nick)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "Private message: " + m_nick), 0, wxALL, 4);
	m_pChat = new wxTextCtrl(this, wxID_ANY,
		"*** PM session with " + m_nick + "\n*** wxWidgets port: messaging not wired yet.\n",
		wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY | wxTE_RICH2);
	m_pInput = new wxTextCtrl(this, ID_PM_INPUT, "", wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
	l_pSizer->Add(m_pChat, 1, wxEXPAND | wxLEFT | wxRIGHT, 4);
	l_pSizer->Add(m_pInput, 0, wxEXPAND | wxALL, 4);
	SetSizer(l_pSizer);
}

void wxPMFrame::onInputEnter(wxCommandEvent& /*p_event*/)
{
	const wxString l_text = m_pInput->GetValue();
	if (l_text.empty()) return;
	m_pChat->AppendText("<you> " + l_text + "\n");
	m_pInput->Clear();
}
