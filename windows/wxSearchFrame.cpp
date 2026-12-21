#include "wxSearchFrame.h"

wxSearchFrame::wxSearchFrame(wxWindow* p_parent, const wxString& p_initialQuery)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* l_pTop = new wxBoxSizer(wxHORIZONTAL);
	l_pTop->Add(new wxStaticText(this, wxID_ANY, "Search:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_pSearchCtrl = new wxTextCtrl(this, wxID_ANY, p_initialQuery, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
	l_pTop->Add(m_pSearchCtrl, 2, wxEXPAND | wxRIGHT, 8);
	l_pTop->Add(new wxStaticText(this, wxID_ANY, "Size:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	wxChoice* l_pSizeMode = new wxChoice(this, wxID_ANY);
	l_pSizeMode->Append("Any"); l_pSizeMode->Append("At least"); l_pSizeMode->Append("At most"); l_pSizeMode->Append("Exact");
	l_pSizeMode->SetSelection(0);
	l_pTop->Add(l_pSizeMode, 0, wxRIGHT, 8);
	l_pTop->Add(new wxTextCtrl(this, wxID_ANY), 0, wxRIGHT | wxALIGN_CENTER_VERTICAL, 4);
	wxChoice* l_pUnit = new wxChoice(this, wxID_ANY);
	l_pUnit->Append("B"); l_pUnit->Append("KiB"); l_pUnit->Append("MiB"); l_pUnit->Append("GiB"); l_pUnit->SetSelection(2);
	l_pTop->Add(l_pUnit, 0, wxRIGHT, 8);
	l_pTop->Add(new wxButton(this, wxID_ANY, "Search"), 0, wxRIGHT, 4);
	l_pTop->Add(new wxButton(this, wxID_ANY, "Clear"), 0);
	l_pSizer->Add(l_pTop, 0, wxEXPAND | wxALL, 6);

	wxBoxSizer* l_pOpts = new wxBoxSizer(wxHORIZONTAL);
	l_pOpts->Add(new wxCheckBox(this, wxID_ANY, "Only users with free slots"), 0, wxRIGHT, 10);
	l_pOpts->Add(new wxCheckBox(this, wxID_ANY, "Hide shared files (TTH)"), 0, wxRIGHT, 10);
	l_pOpts->Add(new wxStaticText(this, wxID_ANY, "File type:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	wxChoice* l_pType = new wxChoice(this, wxID_ANY);
	l_pType->Append("Any"); l_pType->Append("Audio"); l_pType->Append("Compressed"); l_pType->Append("Document"); l_pType->Append("Executable"); l_pType->Append("Picture"); l_pType->Append("Video"); l_pType->Append("Directory"); l_pType->Append("TTH");
	l_pType->SetSelection(0);
	l_pOpts->Add(l_pType, 0, wxRIGHT, 10);
	l_pOpts->Add(new wxStaticText(this, wxID_ANY, "Hubs:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	wxChoice* l_pHubs = new wxChoice(this, wxID_ANY);
	l_pHubs->Append("All hubs"); l_pHubs->SetSelection(0);
	l_pOpts->Add(l_pHubs, 1);
	l_pSizer->Add(l_pOpts, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);

	m_pResults = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pResults->InsertColumn(0, "Filename", wxLIST_FORMAT_LEFT, 320);
	m_pResults->InsertColumn(1, "Hits", wxLIST_FORMAT_RIGHT, 50);
	m_pResults->InsertColumn(2, "User", wxLIST_FORMAT_LEFT, 140);
	m_pResults->InsertColumn(3, "Type", wxLIST_FORMAT_LEFT, 80);
	m_pResults->InsertColumn(4, "Size", wxLIST_FORMAT_RIGHT, 90);
	m_pResults->InsertColumn(5, "Path", wxLIST_FORMAT_LEFT, 260);
	m_pResults->InsertColumn(6, "Slots", wxLIST_FORMAT_LEFT, 70);
	m_pResults->InsertColumn(7, "Hub", wxLIST_FORMAT_LEFT, 140);
	m_pResults->InsertColumn(8, "TTH", wxLIST_FORMAT_LEFT, 260);
	l_pSizer->Add(m_pResults, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);

	wxBoxSizer* l_pBottom = new wxBoxSizer(wxHORIZONTAL);
	l_pBottom->Add(new wxStaticText(this, wxID_ANY, "Filter:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	l_pBottom->Add(new wxTextCtrl(this, wxID_ANY), 1, wxRIGHT, 10);
	l_pBottom->Add(new wxStaticText(this, wxID_ANY, "0 results (stub - core not wired)"), 0, wxALIGN_CENTER_VERTICAL);
	l_pSizer->Add(l_pBottom, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);
}
