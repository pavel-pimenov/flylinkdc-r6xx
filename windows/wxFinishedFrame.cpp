#include <cstdint>
#include <exception>
#include "wxFinishedFrame.h"
wxFinishedFrame::wxFinishedFrame(wxWindow* p_parent, bool p_isUploads) : wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	wxListCtrl* l_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	l_pList->InsertColumn(0, "Time", wxLIST_FORMAT_LEFT, 120);
	l_pList->InsertColumn(1, "File", wxLIST_FORMAT_LEFT, 320);
	l_pList->InsertColumn(2, "Path/User", wxLIST_FORMAT_LEFT, 260);
	l_pList->InsertColumn(3, "Size", wxLIST_FORMAT_RIGHT, 90);
	l_pList->InsertColumn(4, "Speed", wxLIST_FORMAT_RIGHT, 90);
	l_pSizer->Add(l_pList, 1, wxEXPAND | wxALL, 6);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, p_isUploads ? "Finished uploads (stub)" : "Finished downloads (stub)"), 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);
}
