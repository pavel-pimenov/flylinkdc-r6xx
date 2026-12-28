#include <cstdint>
#include <exception>
#include "wxPublicHubsFrame.h"
wxPublicHubsFrame::wxPublicHubsFrame(wxWindow* p_parent) : wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	wxBoxSizer* l_pTop = new wxBoxSizer(wxHORIZONTAL);
	l_pTop->Add(new wxStaticText(this, wxID_ANY, "Filter:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	l_pTop->Add(new wxTextCtrl(this, wxID_ANY), 1, wxRIGHT, 8);
	l_pTop->Add(new wxButton(this, wxID_ANY, "Refresh"), 0, wxRIGHT, 4);
	l_pTop->Add(new wxButton(this, wxID_ANY, "Configure"), 0);
	l_pSizer->Add(l_pTop, 0, wxEXPAND | wxALL, 6);
	wxListCtrl* l_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	l_pList->InsertColumn(0, "Name", wxLIST_FORMAT_LEFT, 240);
	l_pList->InsertColumn(1, "Description", wxLIST_FORMAT_LEFT, 300);
	l_pList->InsertColumn(2, "Users", wxLIST_FORMAT_RIGHT, 70);
	l_pList->InsertColumn(3, "Address", wxLIST_FORMAT_LEFT, 220);
	l_pList->InsertColumn(4, "Country", wxLIST_FORMAT_LEFT, 90);
	l_pList->InsertColumn(5, "Shared", wxLIST_FORMAT_RIGHT, 90);
	l_pList->InsertColumn(6, "Min share", wxLIST_FORMAT_RIGHT, 90);
	l_pList->InsertColumn(7, "Rating", wxLIST_FORMAT_RIGHT, 60);
	l_pSizer->Add(l_pList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "Public hubs (stub - to be ported from windows/PublicHubsFrm.*)"), 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);
}
