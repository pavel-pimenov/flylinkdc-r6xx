#include <cstdint>
#include <exception>
#include "wxTransfersPane.h"
#include <wx/listctrl.h>

wxTransfersPane::wxTransfersPane(wxWindow* p_parent)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pList->InsertColumn(0, "User", wxLIST_FORMAT_LEFT, 160);
	m_pList->InsertColumn(1, "Hub", wxLIST_FORMAT_LEFT, 160);
	m_pList->InsertColumn(2, "Status", wxLIST_FORMAT_LEFT, 240);
	m_pList->InsertColumn(3, "Speed", wxLIST_FORMAT_RIGHT, 90);
	m_pList->InsertColumn(4, "Size", wxLIST_FORMAT_RIGHT, 90);
	m_pList->InsertColumn(5, "Path", wxLIST_FORMAT_LEFT, 360);
	l_pSizer->Add(m_pList, 1, wxEXPAND);
	SetSizer(l_pSizer);
}
