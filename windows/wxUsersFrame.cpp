#include <cstdint>
#include <exception>
#include "wxUsersFrame.h"
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/FavoriteManager.h"
#include "../client/FavoriteUser.h"
#include "../client/Util.h"
#endif

wxUsersFrame::wxUsersFrame(wxWindow* p_parent)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* l_pTop = new wxBoxSizer(wxHORIZONTAL);
	l_pTop->Add(new wxStaticText(this, wxID_ANY, "Filter:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_pFilter = new wxTextCtrl(this, wxID_ANY);
	l_pTop->Add(m_pFilter, 1, wxEXPAND | wxRIGHT, 8);
	wxButton* l_pGrant = new wxButton(this, wxID_ANY, "Toggle auto slot");
	wxButton* l_pRemove = new wxButton(this, wxID_ANY, "Remove");
	l_pTop->Add(l_pGrant, 0, wxRIGHT, 6);
	l_pTop->Add(l_pRemove, 0);
	l_pSizer->Add(l_pTop, 0, wxEXPAND | wxALL, 6);

	m_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pList->InsertColumn(0, "Auto grant slot", wxLIST_FORMAT_LEFT, 110);
	m_pList->InsertColumn(1, "User", wxLIST_FORMAT_LEFT, 160);
	m_pList->InsertColumn(2, "Hub / Last seen", wxLIST_FORMAT_LEFT, 220);
	m_pList->InsertColumn(3, "Description", wxLIST_FORMAT_LEFT, 260);
	l_pSizer->Add(m_pList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);

	m_pSummary = new wxStaticText(this, wxID_ANY, "Favorite users: 0");
	l_pSizer->Add(m_pSummary, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);

	m_pFilter->Bind(wxEVT_TEXT, &wxUsersFrame::onFilterText, this);
	l_pGrant->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { toggleGrantSlot(); });
	l_pRemove->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { removeSelected(); });
	m_pList->Bind(wxEVT_LIST_ITEM_ACTIVATED, [this](wxListEvent&) { toggleGrantSlot(); });

#ifdef FLYLINKDC_WITH_CORE
	FavoriteManager::getInstance()->addListener(this);
	reload();
#else
	m_pSummary->SetLabel("Favorite users require core build (FLYLINKDC_WITH_CORE)");
#endif
}

wxUsersFrame::~wxUsersFrame()
{
#ifdef FLYLINKDC_WITH_CORE
	FavoriteManager::getInstance()->removeListener(this);
#endif
}

#ifdef FLYLINKDC_WITH_CORE
void wxUsersFrame::reload()
{
	std::vector<Row> l_rows;
	{
		FavoriteManager::LockInstanceUsers l_lock;
		for (const auto& l_pair : l_lock.getFavoriteUsersL())
		{
			const auto& l_fav = l_pair.second;
			Row l_row;
			l_row.m_nick = wxString::FromUTF8(l_fav.getNick().c_str());
			wxString l_hub = wxString::FromUTF8(l_fav.getUrl().c_str());
			if (l_fav.getLastSeen() > 0)
				l_hub += " (" + wxString::FromUTF8(Util::formatDigitalClock(l_fav.getLastSeen()).c_str()) + ")";
			l_row.m_hub = l_hub;
			l_row.m_description = wxString::FromUTF8(l_fav.getDescription().c_str());
			l_row.m_grantSlot = l_fav.isSet(FavoriteUser::FLAG_GRANT_SLOT);
			l_row.m_user = l_fav.getUser();
			l_rows.push_back(std::move(l_row));
		}
	}
	m_rows = std::move(l_rows);
	rebuildList();
}
#endif

void wxUsersFrame::rebuildList()
{
#ifdef FLYLINKDC_WITH_CORE
	wxString l_filter = m_pFilter ? m_pFilter->GetValue().Trim(true).Trim(false) : wxString();
	l_filter.MakeLower();
	m_pList->Freeze();
	m_pList->DeleteAllItems();
	long l_idx = 0;
	for (const auto& l_row : m_rows)
	{
		if (!l_filter.empty())
		{
			wxString l_haystack = l_row.m_nick + " " + l_row.m_hub + " " + l_row.m_description;
			l_haystack.MakeLower();
			if (!l_haystack.Contains(l_filter))
				continue;
		}
		long i = m_pList->InsertItem(l_idx++, l_row.m_grantSlot ? "Yes" : "No");
		m_pList->SetItem(i, 1, l_row.m_nick);
		m_pList->SetItem(i, 2, l_row.m_hub);
		m_pList->SetItem(i, 3, l_row.m_description);
	}
	m_pList->Thaw();
	m_pSummary->SetLabel(wxString::Format("Favorite users: %d", (int)m_rows.size()));
#else
	m_pList->DeleteAllItems();
#endif
}

int wxUsersFrame::selectedRow() const
{
	return m_pList ? (int)m_pList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED) : -1;
}

const wxUsersFrame::Row* wxUsersFrame::selectedSnapshot() const
{
	const int l_sel = selectedRow();
	if (l_sel < 0)
		return nullptr;
	wxString l_filter = m_pFilter ? m_pFilter->GetValue().Trim(true).Trim(false) : wxString();
	l_filter.MakeLower();
	int l_visible = 0;
	for (const auto& l_row : m_rows)
	{
		if (!l_filter.empty())
		{
			wxString l_haystack = l_row.m_nick + " " + l_row.m_hub + " " + l_row.m_description;
			l_haystack.MakeLower();
			if (!l_haystack.Contains(l_filter))
				continue;
		}
		if (l_visible++ == l_sel)
			return &l_row;
	}
	return nullptr;
}

void wxUsersFrame::toggleGrantSlot()
{
#ifndef FLYLINKDC_WITH_CORE
	wxMessageBox("Favorite users require core build (FLYLINKDC_WITH_CORE)", "Favorite users", wxOK | wxICON_INFORMATION, this);
#else
	const auto* l_row = selectedSnapshot();
	if (!l_row || !l_row->m_user)
		return;
	try
	{
		FavoriteManager::getInstance()->setAutoGrantSlot(l_row->m_user, !l_row->m_grantSlot);
		reload();
	}
	catch (const std::exception& e)
	{
		wxMessageBox("Failed to update favorite user: " + wxString::FromUTF8(e.what()), "Favorite users", wxOK | wxICON_ERROR, this);
	}
#endif
}

void wxUsersFrame::removeSelected()
{
#ifndef FLYLINKDC_WITH_CORE
	wxMessageBox("Favorite users require core build (FLYLINKDC_WITH_CORE)", "Favorite users", wxOK | wxICON_INFORMATION, this);
#else
	const auto* l_row = selectedSnapshot();
	if (!l_row || !l_row->m_user)
		return;
	if (wxMessageBox("Remove favorite user\n" + l_row->m_nick + "?", "Favorite users", wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION, this) != wxYES)
		return;
	try
	{
		FavoriteManager::getInstance()->removeFavoriteUser(l_row->m_user);
		reload();
	}
	catch (const std::exception& e)
	{
		wxMessageBox("Failed to remove favorite user: " + wxString::FromUTF8(e.what()), "Favorite users", wxOK | wxICON_ERROR, this);
	}
#endif
}

void wxUsersFrame::onFilterText(wxCommandEvent& /*p_event*/)
{
	rebuildList();
}

#ifdef FLYLINKDC_WITH_CORE
void wxUsersFrame::scheduleReload()
{
	if (m_pendingReload.exchange(true))
		return;
	CallAfter([this]()
	{
		m_pendingReload.store(false);
		reload();
	});
}

void wxUsersFrame::on(UserAdded, const FavoriteUser&) noexcept { scheduleReload(); }
void wxUsersFrame::on(UserRemoved, const FavoriteUser&) noexcept { scheduleReload(); }
#endif
