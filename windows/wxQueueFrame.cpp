#include <cstdint>
#include <exception>
#include "wxQueueFrame.h"

wxQueueFrame::wxQueueFrame(wxWindow* p_parent)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	wxBoxSizer* l_pTop = new wxBoxSizer(wxHORIZONTAL);
	l_pTop->Add(new wxStaticText(this, wxID_ANY, "Filter:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	l_pTop->Add(new wxTextCtrl(this, wxID_ANY), 1, wxEXPAND | wxRIGHT, 8);
	l_pTop->Add(new wxCheckBox(this, wxID_ANY, "Show finished"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
	l_pTop->Add(new wxButton(this, wxID_ANY, "Auto priority"), 0);
	l_pSizer->Add(l_pTop, 0, wxEXPAND | wxALL, 6);

	m_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pList->InsertColumn(0, "Filename", wxLIST_FORMAT_LEFT, 360);
	m_pList->InsertColumn(1, "Path", wxLIST_FORMAT_LEFT, 260);
	m_pList->InsertColumn(2, "Size", wxLIST_FORMAT_RIGHT, 90);
	m_pList->InsertColumn(3, "Priority", wxLIST_FORMAT_LEFT, 90);
	m_pList->InsertColumn(4, "Users", wxLIST_FORMAT_RIGHT, 70);
	m_pList->InsertColumn(5, "Status", wxLIST_FORMAT_LEFT, 160);
	m_pList->InsertColumn(6, "TTH", wxLIST_FORMAT_LEFT, 240);
	l_pSizer->Add(m_pList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);

	m_pSummary = new wxStaticText(this, wxID_ANY, "Queue: 0 items, 0 B (stub - core not wired)");
	l_pSizer->Add(m_pSummary, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);
}
