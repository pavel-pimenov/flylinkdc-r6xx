#include <cstdint>
#include <exception>
#include "wxFavHubsFrame.h"
#include "wxHubFrame.h"
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/Text.h"
#include "../client/FavoriteManager.h"
#include "../client/ClientManager.h"
#include "../client/Util.h"
#endif
#include <wx/aui/auibook.h>

namespace {

enum
{
	ID_FAV_CONNECT = wxID_HIGHEST + 600,
	ID_FAV_NEW,
	ID_FAV_EDIT,
	ID_FAV_REMOVE
};

wxString normalizeHubAddress(wxString p_raw)
{
	wxString l_addr = p_raw.Trim(true).Trim(false);
	if (l_addr.empty())
		return l_addr;
	if (l_addr.find("://") == wxString::npos)
		l_addr = "dchub://" + l_addr;
	const wxString l_host = l_addr.AfterFirst(':').Mid(3).Trim(true).Trim(false);
	if (l_host.empty() || l_host.StartsWith("/"))
		return wxEmptyString;
	return l_addr;
}

class wxFavHubEditDialog : public wxDialog
{
	public:
		wxFavHubEditDialog(wxWindow* p_parent, const wxString& p_name, const wxString& p_server,
			const wxString& p_description, const wxString& p_nick, const wxString& p_password, bool p_autoConnect)
			: wxDialog(p_parent, wxID_ANY, p_server.empty() ? "Add favorite hub" : "Edit favorite hub",
				wxDefaultPosition, wxSize(460, 360), wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER)
		{
			wxBoxSizer* l_root = new wxBoxSizer(wxVERTICAL);
			wxFlexGridSizer* l_grid = new wxFlexGridSizer(2, 5, 8);
			l_grid->AddGrowableCol(1);
			l_grid->Add(new wxStaticText(this, wxID_ANY, "Name:"), 0, wxALIGN_CENTER_VERTICAL);
			m_pName = new wxTextCtrl(this, wxID_ANY, p_name);
			l_grid->Add(m_pName, 1, wxEXPAND);
			l_grid->Add(new wxStaticText(this, wxID_ANY, "Address:"), 0, wxALIGN_CENTER_VERTICAL);
			m_pServer = new wxTextCtrl(this, wxID_ANY, p_server);
			l_grid->Add(m_pServer, 1, wxEXPAND);
			l_grid->Add(new wxStaticText(this, wxID_ANY, "Description:"), 0, wxALIGN_CENTER_VERTICAL);
			m_pDescription = new wxTextCtrl(this, wxID_ANY, p_description);
			l_grid->Add(m_pDescription, 1, wxEXPAND);
			l_grid->Add(new wxStaticText(this, wxID_ANY, "Nick:"), 0, wxALIGN_CENTER_VERTICAL);
			m_pNick = new wxTextCtrl(this, wxID_ANY, p_nick);
			l_grid->Add(m_pNick, 1, wxEXPAND);
			l_grid->Add(new wxStaticText(this, wxID_ANY, "Password:"), 0, wxALIGN_CENTER_VERTICAL);
			m_pPassword = new wxTextCtrl(this, wxID_ANY, p_password, wxDefaultPosition, wxDefaultSize, wxTE_PASSWORD);
			l_grid->Add(m_pPassword, 1, wxEXPAND);
			l_root->Add(l_grid, 0, wxEXPAND | wxALL, 10);
			m_pAutoConnect = new wxCheckBox(this, wxID_ANY, "Connect automatically on startup");
			m_pAutoConnect->SetValue(p_autoConnect);
			l_root->Add(m_pAutoConnect, 0, wxLEFT | wxRIGHT | wxBOTTOM, 10);
			l_root->Add(CreateStdDialogButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 10);
			SetSizer(l_root);
			m_pServer->SetFocus();
		}

		wxString getName() const { return m_pName->GetValue().Trim(true).Trim(false); }
		wxString getServer() const { return normalizeHubAddress(m_pServer->GetValue()); }
		wxString getDescription() const { return m_pDescription->GetValue().Trim(true).Trim(false); }
		wxString getNick() const { return m_pNick->GetValue().Trim(true).Trim(false); }
		wxString getPassword() const { return m_pPassword->GetValue(); }
		bool getAutoConnect() const { return m_pAutoConnect->GetValue(); }

	private:
		wxTextCtrl* m_pName = nullptr;
		wxTextCtrl* m_pServer = nullptr;
		wxTextCtrl* m_pDescription = nullptr;
		wxTextCtrl* m_pNick = nullptr;
		wxTextCtrl* m_pPassword = nullptr;
		wxCheckBox* m_pAutoConnect = nullptr;
};

} // namespace

wxFavHubsFrame::wxFavHubsFrame(wxWindow* p_parent)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* l_pButtons = new wxBoxSizer(wxHORIZONTAL);
	wxButton* l_pConnect = new wxButton(this, ID_FAV_CONNECT, "Connect");
	wxButton* l_pNew = new wxButton(this, ID_FAV_NEW, "New...");
	wxButton* l_pEdit = new wxButton(this, ID_FAV_EDIT, "Edit...");
	wxButton* l_pRemove = new wxButton(this, ID_FAV_REMOVE, "Remove");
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
	l_pSizer->Add(m_pList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);

	m_pStatus = new wxStaticText(this, wxID_ANY, "Favorite hubs");
	l_pSizer->Add(m_pStatus, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);

	l_pConnect->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { connectSelected(); });
	l_pNew->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { editSelected(true); });
	l_pEdit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { editSelected(false); });
	l_pRemove->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { removeSelected(); });
	m_pList->Bind(wxEVT_LIST_ITEM_ACTIVATED, [this](wxListEvent&) { connectSelected(); });

#ifdef FLYLINKDC_WITH_CORE
	FavoriteManager::getInstance()->addListener(this);
	reload();
#else
	m_pStatus->SetLabel("Favorite hubs require core build (FLYLINKDC_WITH_CORE)");
#endif
}

wxFavHubsFrame::~wxFavHubsFrame()
{
#ifdef FLYLINKDC_WITH_CORE
	FavoriteManager::getInstance()->removeListener(this);
#endif
}

void wxFavHubsFrame::reload()
{
#ifdef FLYLINKDC_WITH_CORE
	std::vector<HubRow> l_rows;
	{
		FavoriteManager::LockInstanceHubs l_lock;
		for (const auto* l_entry : FavoriteManager::LockInstanceHubs::getFavoriteHubs())
		{
			HubRow l_row;
			l_row.m_name = wxString::FromUTF8(l_entry->getName().c_str());
			l_row.m_description = wxString::FromUTF8(l_entry->getDescription().c_str());
			l_row.m_server = wxString::FromUTF8(l_entry->getServer().c_str());
			l_row.m_nick = wxString::FromUTF8(l_entry->getNick(true).c_str());
			l_row.m_autoConnect = l_entry->getConnect();
			l_rows.push_back(std::move(l_row));
		}
	}
	m_rows = std::move(l_rows);
#else
	m_rows.clear();
#endif

	m_pList->Freeze();
	m_pList->DeleteAllItems();
	long l_idx = 0;
	for (const auto& l_row : m_rows)
	{
		long i = m_pList->InsertItem(l_idx++, l_row.m_name);
		m_pList->SetItem(i, 1, l_row.m_description);
		m_pList->SetItem(i, 2, l_row.m_server);
		m_pList->SetItem(i, 3, l_row.m_nick);
		m_pList->SetItem(i, 4, l_row.m_autoConnect ? "Yes" : "No");
	}
	m_pList->Thaw();
	m_pStatus->SetLabel(wxString::Format("%d favorite hub(s)", (int)m_rows.size()));
}

int wxFavHubsFrame::selectedRow() const
{
	return m_pList ? (int)m_pList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED) : -1;
}

void wxFavHubsFrame::openHubTab(const wxString& p_address)
{
	if (p_address.empty())
		return;
	auto* l_pBook = dynamic_cast<wxAuiNotebook*>(GetParent());
	if (!l_pBook)
		return;
	for (size_t i = 0; i < l_pBook->GetPageCount(); ++i)
	{
		if (l_pBook->GetPageText(i) == p_address)
		{
			l_pBook->SetSelection(i);
			return;
		}
	}
	l_pBook->AddPage(new wxHubFrame(l_pBook, p_address), p_address, true);
}

void wxFavHubsFrame::connectSelected()
{
	const int l_sel = selectedRow();
	if (l_sel < 0 || (size_t)l_sel >= m_rows.size())
		return;
	openHubTab(m_rows[(size_t)l_sel].m_server);
}

void wxFavHubsFrame::editSelected(bool p_new)
{
#ifndef FLYLINKDC_WITH_CORE
	wxMessageBox("Favorite hubs require core build (FLYLINKDC_WITH_CORE)", "Favorite hubs", wxOK | wxICON_INFORMATION, this);
	return;
#else
	const int l_sel = selectedRow();
	const bool l_edit = !p_new && l_sel >= 0 && (size_t)l_sel < m_rows.size();
	const HubRow l_orig = l_edit ? m_rows[(size_t)l_sel] : HubRow();
	wxString l_password;
	if (l_edit)
	{
		const string l_origServer = Text::fromT(l_orig.m_server.ToStdWstring());
		FavoriteManager::LockInstanceHubs l_lock;
		for (const auto* l_entry : FavoriteManager::LockInstanceHubs::getFavoriteHubs())
		{
			if (l_entry->getServer() == l_origServer)
			{
				l_password = wxString::FromUTF8(l_entry->getPassword().c_str());
				break;
			}
		}
	}
	wxFavHubEditDialog l_dlg(this, l_orig.m_name, l_orig.m_server, l_orig.m_description,
		l_orig.m_nick, l_password, l_orig.m_autoConnect);
	if (l_dlg.ShowModal() != wxID_OK)
		return;
	const wxString l_addr = l_dlg.getServer();
	if (l_addr.empty())
	{
		wxMessageBox("Please enter a valid hub address (e.g. dchub://hub.example:411 or adc://hub.example:1511).",
			"Favorite hubs", wxOK | wxICON_WARNING, this);
		return;
	}
	try
	{
		const string l_name = Text::fromT(l_dlg.getName().ToStdWstring());
		const string l_server = Text::fromT(l_addr.ToStdWstring());
		const string l_description = Text::fromT(l_dlg.getDescription().ToStdWstring());
		const string l_nick = Text::fromT(l_dlg.getNick().ToStdWstring());
		const string l_password = Text::fromT(l_dlg.getPassword().ToStdWstring());
		if (l_edit)
		{
			const string l_origServer = Text::fromT(l_orig.m_server.ToStdWstring());
			{
				FavoriteManager::LockInstanceHubs l_lock(true);
				for (auto* l_existing : FavoriteManager::LockInstanceHubs::getFavoriteHubs())
				{
					if (l_existing->getServer() == l_origServer)
					{
						l_existing->setName(l_name);
						l_existing->setServer(l_server);
						l_existing->setDescription(l_description);
						l_existing->setNick(l_nick);
						l_existing->setPassword(l_password);
						l_existing->setConnect(l_dlg.getAutoConnect());
						break;
					}
				}
			}
			FavoriteManager::getInstance()->save_favorites();
		}
		else
		{
			FavoriteHubEntry l_entry;
			l_entry.setName(l_name);
			l_entry.setServer(l_server);
			l_entry.setDescription(l_description);
			l_entry.setNick(l_nick);
			l_entry.setPassword(l_password);
			FavoriteManager::getInstance()->addFavorite(l_entry,
				l_dlg.getAutoConnect() ? FavoriteManager::ADD : FavoriteManager::NOT_CHANGE);
		}
		reload();
	}
	catch (const std::exception& e)
	{
		wxMessageBox("Failed to save favorite hub: " + wxString::FromUTF8(e.what()), "Favorite hubs", wxOK | wxICON_ERROR, this);
	}
#endif
}

void wxFavHubsFrame::removeSelected()
{
#ifndef FLYLINKDC_WITH_CORE
	wxMessageBox("Favorite hubs require core build (FLYLINKDC_WITH_CORE)", "Favorite hubs", wxOK | wxICON_INFORMATION, this);
	return;
#else
	const int l_sel = selectedRow();
	if (l_sel < 0 || (size_t)l_sel >= m_rows.size())
		return;
	const wxString l_addr = m_rows[(size_t)l_sel].m_server;
	if (wxMessageBox("Remove favorite hub\n" + l_addr + "?", "Favorite hubs", wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION, this) != wxYES)
		return;
	try
	{
		if (auto* l_entry = FavoriteManager::getFavoriteHubEntry(Text::fromT(l_addr.ToStdWstring())))
			FavoriteManager::getInstance()->removeFavorite(l_entry);
		reload();
	}
	catch (const std::exception& e)
	{
		wxMessageBox("Failed to remove favorite hub: " + wxString::FromUTF8(e.what()), "Favorite hubs", wxOK | wxICON_ERROR, this);
	}
#endif
}

#ifdef FLYLINKDC_WITH_CORE
void wxFavHubsFrame::on(FavoriteAdded, const FavoriteHubEntry*) noexcept
{
	CallAfter([this]() { reload(); });
}
void wxFavHubsFrame::on(FavoriteRemoved, const FavoriteHubEntry*) noexcept
{
	CallAfter([this]() { reload(); });
}
#endif
