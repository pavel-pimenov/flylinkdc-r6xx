#include "wxHubFrame.h"
#include "wxPMFrame.h"
#include <wx/notebook.h>
#include <wx/aui/auibook.h>

enum
{
	ID_HUB_INPUT = wxID_HIGHEST + 300,
	ID_HUB_USERS
};

wxBEGIN_EVENT_TABLE(wxHubFrame, wxPanel)
	EVT_TEXT_ENTER(ID_HUB_INPUT, wxHubFrame::onInputEnter)
	EVT_LIST_ITEM_ACTIVATED(ID_HUB_USERS, wxHubFrame::onUserActivated)
wxEND_EVENT_TABLE()

wxHubFrame::wxHubFrame(wxWindow* p_parent, const wxString& p_address)
	: wxPanel(p_parent, wxID_ANY), m_address(p_address)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "Hub: " + m_address), 0, wxALL, 4);

	wxSplitterWindow* l_pSplit = new wxSplitterWindow(this, wxID_ANY);
	wxPanel* l_pLeft = new wxPanel(l_pSplit);
	wxBoxSizer* l_pLeftSizer = new wxBoxSizer(wxVERTICAL);
	m_pChat = new wxTextCtrl(l_pLeft, wxID_ANY,
		"*** Welcome to " + m_address + "\n*** wxWidgets port: hub connection not wired yet.\n",
		wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY | wxTE_RICH2);
	m_pInput = new wxTextCtrl(l_pLeft, ID_HUB_INPUT, "", wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
	l_pLeftSizer->Add(m_pChat, 1, wxEXPAND);
	l_pLeftSizer->Add(m_pInput, 0, wxEXPAND | wxTOP, 4);
	l_pLeft->SetSizer(l_pLeftSizer);

	wxPanel* l_pRight = new wxPanel(l_pSplit);
	wxBoxSizer* l_pRightSizer = new wxBoxSizer(wxVERTICAL);
	m_pFilter = new wxTextCtrl(l_pRight, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, 0);
	m_pFilter->SetHint("Filter users...");
	m_pUsers = new wxListCtrl(l_pRight, ID_HUB_USERS, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pUsers->InsertColumn(0, "Nick", wxLIST_FORMAT_LEFT, 140);
	m_pUsers->InsertColumn(1, "Shared", wxLIST_FORMAT_RIGHT, 80);
	m_pUsers->InsertColumn(2, "Description", wxLIST_FORMAT_LEFT, 180);
	// Stub users for UI testing
	long i = m_pUsers->InsertItem(0, "example-user");
	m_pUsers->SetItem(i, 1, "123 GiB");
	m_pUsers->SetItem(i, 2, "stub user (double-click opens PM)");
	l_pRightSizer->Add(m_pFilter, 0, wxEXPAND | wxBOTTOM, 4);
	l_pRightSizer->Add(m_pUsers, 1, wxEXPAND);
	l_pRight->SetSizer(l_pRightSizer);

	l_pSplit->SplitVertically(l_pLeft, l_pRight, -260);
	l_pSizer->Add(l_pSplit, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 4);
	SetSizer(l_pSizer);
}

void wxHubFrame::onInputEnter(wxCommandEvent& /*p_event*/)
{
	const wxString l_text = m_pInput->GetValue();
	if (l_text.empty())
		return;
	m_pChat->AppendText("<you> " + l_text + "\n");
	m_pInput->Clear();
}

void wxHubFrame::onUserActivated(wxListEvent& p_event)
{
	const wxString l_nick = p_event.GetText();
	if (l_nick.empty()) return;
	wxWindow* l_pParent = GetParent();
	wxAuiNotebook* l_pBook = nullptr;
	if (l_pParent && l_pParent->GetClassInfo() && l_pParent->GetClassInfo()->IsKindOf(wxCLASSINFO(wxAuiNotebook))) l_pBook = static_cast<wxAuiNotebook*>(l_pParent);
	if (l_pBook)
	{
		l_pBook->AddPage(new wxPMFrame(l_pBook, l_nick), "PM: " + l_nick, true);
	}
}

void wxHubFrame::onSend(wxCommandEvent& /*p_event*/)
{
	const wxString l_text = m_pInput->GetValue();
	if (l_text.empty())
		return;
	m_pChat->AppendText("<you> " + l_text + "\n");
	m_pInput->Clear();
}
