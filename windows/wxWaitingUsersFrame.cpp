#include <cstdint>
#include <exception>
#include "wxWaitingUsersFrame.h"
#include <wx/splitter.h>
wxWaitingUsersFrame::wxWaitingUsersFrame(wxWindow* p_parent) : wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	wxSplitterWindow* l_pSplit = new wxSplitterWindow(this, wxID_ANY);
	wxListCtrl* l_pQueued = new wxListCtrl(l_pSplit, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	l_pQueued->InsertColumn(0, "User / File", wxLIST_FORMAT_LEFT, 320);
	l_pQueued->InsertColumn(1, "Hub", wxLIST_FORMAT_LEFT, 180);
	l_pQueued->InsertColumn(2, "Time", wxLIST_FORMAT_LEFT, 120);
	l_pQueued->InsertColumn(3, "Share", wxLIST_FORMAT_RIGHT, 100);
	wxTextCtrl* l_pInfo = new wxTextCtrl(l_pSplit, wxID_ANY, "Waiting users / upload queue (stub - port from windows/WaitingUsersFrame.*)", wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY);
	l_pSplit->SplitHorizontally(l_pQueued, l_pInfo, -120);
	l_pSizer->Add(l_pSplit, 1, wxEXPAND | wxALL, 6);
	SetSizer(l_pSizer);
}
