#include <cstdint>
#include <exception>
#include "wxADLSearchFrame.h"
#include <wx/listctrl.h>
wxADLSearchFrame::wxADLSearchFrame(wxWindow* p_parent) : wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	wxListCtrl* l_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	l_pList->InsertColumn(0, "Enabled", wxLIST_FORMAT_LEFT, 70);
	l_pList->InsertColumn(1, "Search string", wxLIST_FORMAT_LEFT, 240);
	l_pList->InsertColumn(2, "Source type", wxLIST_FORMAT_LEFT, 100);
	l_pList->InsertColumn(3, "Dest dir", wxLIST_FORMAT_LEFT, 140);
	l_pList->InsertColumn(4, "Min/Max size", wxLIST_FORMAT_LEFT, 120);
	l_pSizer->Add(l_pList, 1, wxEXPAND | wxALL, 6);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "ADL Search (stub - to be ported from windows/ADLSearchFrame.*)"), 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);
}
