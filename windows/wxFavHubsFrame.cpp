#include <cstdint>
#include <exception>
#include "wxFavHubsFrame.h"
#include "wxHubFrame.h"
#include <wx/aui/auibook.h>

wxFavHubsFrame::wxFavHubsFrame(wxWindow* p_parent)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* l_pButtons = new wxBoxSizer(wxHORIZONTAL);
	wxButton* l_pConnect = new wxButton(this, wxID_ANY, "Connect");
	wxButton* l_pNew = new wxButton(this, wxID_ANY, "New...");
	wxButton* l_pEdit = new wxButton(this, wxID_ANY, "Edit...");
	wxButton* l_pRemove = new wxButton(this, wxID_ANY, "Remove");
	l_pButtons->Add(l_pConnect, 0, wxRIGHT, 6);
	l_pButtons->Add(l_pNew, 0, wxRIGHT, 6);
	l_pButtons->Add(l_pEdit, 0, wxRIGHT, 6);
	l_pButtons->Add(l_pRemove, 0);
	l_pSizer->Add(l_pButtons, 0, wxALL, 6);

	m_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pList->InsertColumn(0, "Name", wxLIST_FORMAT_LEFT, 220);
	m_pList->InsertColumn(1, "Description", wxLIST_FORMAT_LEFT, 260);
	m_pList->InsertColumn(2, "Address", wxLIST_FORMAT_LEFT, 260);
	m_pList->InsertColumn(3, "Nick", wxLIST_FORMAT_LEFT, 120);
	m_pList->InsertColumn(4, "Autoconnect", wxLIST_FORMAT_CENTER, 90);
	long l_row = m_pList->InsertItem(0, "Example hub (stub)");
	m_pList->SetItem(l_row, 1, "Ported from FavoriteHubsFrame");
	m_pList->SetItem(l_row, 2, "adc://example.org:1511");
	m_pList->SetItem(l_row, 3, "");
	m_pList->SetItem(l_row, 4, "No");
	l_pSizer->Add(m_pList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);

	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "Favorite hubs (stub). Double-click/connect opens hub tab; data not loaded from core yet."), 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);

	l_pConnect->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		long l_sel = m_pList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
		if (l_sel < 0) return;
		wxString l_addr = m_pList->GetItemText(l_sel, 2);
		if (l_addr.empty()) return;
		wxAuiNotebook* l_pBook = nullptr;
		wxWindow* l_pW = GetParent();
		if (l_pW && l_pW->GetClassInfo() && l_pW->GetClassInfo()->IsKindOf(wxCLASSINFO(wxAuiNotebook))) l_pBook = static_cast<wxAuiNotebook*>(l_pW);
		if (l_pBook)
			l_pBook->AddPage(new wxHubFrame(l_pBook, l_addr), l_addr, true);
	});
	m_pList->Bind(wxEVT_LIST_ITEM_ACTIVATED, [this](wxListEvent& p_event) {
		wxString l_addr = m_pList->GetItemText(p_event.GetIndex(), 2);
		if (l_addr.empty()) return;
		wxAuiNotebook* l_pBook = nullptr;
		wxWindow* l_pW = GetParent();
		if (l_pW && l_pW->GetClassInfo() && l_pW->GetClassInfo()->IsKindOf(wxCLASSINFO(wxAuiNotebook))) l_pBook = static_cast<wxAuiNotebook*>(l_pW);
		if (l_pBook)
			l_pBook->AddPage(new wxHubFrame(l_pBook, l_addr), l_addr, true);
	});
}
