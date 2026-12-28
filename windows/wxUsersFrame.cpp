#include <cstdint>
#include <exception>
#include "wxUsersFrame.h"

wxUsersFrame::wxUsersFrame(wxWindow* p_parent)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pList->InsertColumn(0, "Auto grant slot", wxLIST_FORMAT_LEFT, 110);
	m_pList->InsertColumn(1, "User", wxLIST_FORMAT_LEFT, 160);
	m_pList->InsertColumn(2, "Hub / Last seen", wxLIST_FORMAT_LEFT, 220);
	m_pList->InsertColumn(3, "Description", wxLIST_FORMAT_LEFT, 260);
	l_pSizer->Add(m_pList, 1, wxEXPAND | wxALL, 6);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "Favorite users (stub - core not wired)"), 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);
}
