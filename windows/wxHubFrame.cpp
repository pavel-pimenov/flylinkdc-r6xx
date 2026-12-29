#include <cstdint>
#include <exception>
#include "wxHubFrame.h"
#include "wxPMFrame.h"
#include "wxFlylinkApp.h"
#include "wxMainFrame.h"
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/Util.h"
#include "../client/Text.h"
#endif
#include <wx/notebook.h>
#include <wx/aui/auibook.h>

enum
{
	ID_HUB_INPUT = wxID_HIGHEST + 300,
	ID_HUB_FILTER,
	ID_HUB_USERS
};

wxBEGIN_EVENT_TABLE(wxHubFrame, wxPanel)
	EVT_TEXT_ENTER(ID_HUB_INPUT, wxHubFrame::onInputEnter)
	EVT_TEXT(ID_HUB_FILTER, wxHubFrame::onFilterText)
	EVT_LIST_ITEM_ACTIVATED(ID_HUB_USERS, wxHubFrame::onUserActivated)
wxEND_EVENT_TABLE()

wxHubFrame::wxHubFrame(wxWindow* p_parent, const wxString& p_address)
	: wxPanel(p_parent, wxID_ANY), m_address(p_address)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "Hub: " + m_address), 0, wxALL, 4);

	wxSplitterWindow* l_pSplit = new wxSplitterWindow(this, wxID_ANY);
	wxPanel* l_pLeft = new wxPanel(l_pSplit);
	wxBoxSizer* l_pLeftSizer = new wxBoxSizer(wxVERTICAL);
	m_pChat = new wxTextCtrl(l_pLeft, wxID_ANY, wxEmptyString,
		wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY | wxTE_RICH2);
	m_pInput = new wxTextCtrl(l_pLeft, ID_HUB_INPUT, "", wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
	l_pLeftSizer->Add(m_pChat, 1, wxEXPAND);
	l_pLeftSizer->Add(m_pInput, 0, wxEXPAND | wxTOP, 4);
	l_pLeft->SetSizer(l_pLeftSizer);

	wxPanel* l_pRight = new wxPanel(l_pSplit);
	wxBoxSizer* l_pRightSizer = new wxBoxSizer(wxVERTICAL);
	m_pFilter = new wxTextCtrl(l_pRight, ID_HUB_FILTER, "", wxDefaultPosition, wxDefaultSize, 0);
	m_pFilter->SetHint("Filter users...");
	m_pUsers = new wxListCtrl(l_pRight, ID_HUB_USERS, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pUsers->InsertColumn(0, "Nick", wxLIST_FORMAT_LEFT, 160);
	m_pUsers->InsertColumn(1, "Shared", wxLIST_FORMAT_RIGHT, 90);
	l_pRightSizer->Add(m_pFilter, 0, wxEXPAND | wxBOTTOM, 4);
	l_pRightSizer->Add(m_pUsers, 1, wxEXPAND);
	l_pRight->SetSizer(l_pRightSizer);

	l_pSplit->SplitVertically(l_pLeft, l_pRight, -260);
	l_pSizer->Add(l_pSplit, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 4);
	SetSizer(l_pSizer);

	connectHub();
}

wxHubFrame::~wxHubFrame()
{
#ifdef FLYLINKDC_WITH_CORE
	if (m_pClient)
	{
		m_pClient->removeListener(this);
		ClientManager::getInstance()->putClient(m_pClient);
		m_pClient = nullptr;
	}
#endif
}

void wxHubFrame::connectHub()
{
#ifndef FLYLINKDC_WITH_CORE
	appendLine("*** Core is not linked (UI-only build)");
	return;
#else
	try
	{
		m_pClient = ClientManager::getInstance()->getClient(Text::fromT(m_address.ToStdWstring()), true);
		if (m_pClient)
		{
			m_pClient->addListener(this);
			appendLine("*** Connecting to " + m_address + " ...");
			m_pClient->connect();
		}
		else
		{
			appendLine("*** Failed to create hub client");
		}
	}
	catch (const std::exception& e)
	{
		appendLine(wxString::Format("*** Connect error: %s", e.what()));
	}
#endif
}

void wxHubFrame::appendLine(const wxString& p_line)
{
	if (!m_pChat) return;
	auto l_call = [this, p_line]() { if (m_pChat) m_pChat->AppendText(p_line + "\n"); };
	if (wxThread::IsMain()) l_call();
	else CallAfter(l_call);
}

#ifdef FLYLINKDC_WITH_CORE
void wxHubFrame::on(Connecting, const Client*) noexcept
{
	appendLine("*** Connecting...");
}
void wxHubFrame::on(Connected, const Client*) noexcept
{
	m_connected = true;
	appendLine("*** Connected");
	CallAfter([this]() { updateUsers(); });
}
void wxHubFrame::on(ClientFailed, const Client*, const std::string& p_reason) noexcept
{
	m_connected = false;
	appendLine("*** Connection failed: " + wxString::FromUTF8(p_reason.c_str()));
}
void wxHubFrame::on(Message, const Client*, std::unique_ptr<ChatMessage>& p_message) noexcept
{
	if (!p_message) return;
	wxString l_from = p_message->m_from ? wxString::FromUTF8(p_message->m_from->getIdentity().getNick().c_str()) : wxString("?");
	wxString l_text = wxString::FromUTF8(p_message->m_text.c_str());
	if (p_message->isPrivate() && p_message->m_from)
	{
		const HintedUser l_hinted(p_message->m_from->getUser(), p_message->m_from->getClientBase().getHubUrl());
		auto* l_pApp = static_cast<wxFlylinkApp*>(wxApp::GetInstance());
		if (l_pApp && l_pApp->getMainFrame())
			l_pApp->getMainFrame()->showPrivateMessage(l_hinted, l_from, l_text, p_message->thirdPerson);
		return;
	}
	appendLine("<" + l_from + "> " + l_text);
}
void wxHubFrame::on(StatusMessage, const Client*, const std::string& p_message, int) noexcept
{
	appendLine("*** " + wxString::FromUTF8(p_message.c_str()));
}
void wxHubFrame::on(UsersUpdated, const Client*, const OnlineUserList&) noexcept
{
	CallAfter([this]() { updateUsers(); });
}
void wxHubFrame::on(UserRemoved, const Client*, const OnlineUserPtr&) noexcept
{
	CallAfter([this]() { updateUsers(); });
}

void wxHubFrame::updateUsers()
{
	if (!m_pUsers || !m_pClient) return;
	m_rows.clear();
	OnlineUserList l_users;
	m_pClient->getUserList(l_users);
	for (const auto& ou : l_users)
	{
		const auto& id = ou->getIdentity();
		UserRow l_row;
		l_row.m_nick = wxString::FromUTF8(id.getNick().c_str());
		l_row.m_shared = wxString::FromUTF8(Util::formatBytes(id.getBytesShared()).c_str());
		l_row.m_user = HintedUser(ou->getUser(), m_pClient->getHubUrl());
		m_rows.push_back(std::move(l_row));
	}
	rebuildUsers();
}
#endif

void wxHubFrame::rebuildUsers()
{
	if (!m_pUsers) return;
	wxString l_filter = m_pFilter ? m_pFilter->GetValue().Trim(true).Trim(false) : wxString();
	l_filter.MakeLower();
	m_pUsers->Freeze();
	m_pUsers->DeleteAllItems();
	long l_idx = 0;
	for (const auto& l_row : m_rows)
	{
		if (!l_filter.empty())
		{
			wxString l_nick = l_row.m_nick;
			l_nick.MakeLower();
			if (!l_nick.Contains(l_filter))
				continue;
		}
		long i = m_pUsers->InsertItem(l_idx++, l_row.m_nick);
		m_pUsers->SetItem(i, 1, l_row.m_shared);
	}
	m_pUsers->Thaw();
}

void wxHubFrame::onFilterText(wxCommandEvent& /*p_event*/)
{
	rebuildUsers();
}

void wxHubFrame::onInputEnter(wxCommandEvent& /*p_event*/)
{
	const wxString l_text = m_pInput->GetValue();
#ifdef FLYLINKDC_WITH_CORE
	if (l_text.empty() || !m_pClient || !m_connected)
		return;
	try
	{
		m_pClient->hubMessage(Text::fromT(l_text.ToStdWstring()));
		m_pChat->AppendText("<me> " + l_text + "\n");
		m_pInput->Clear();
	}
	catch (const std::exception& e)
	{
		appendLine(wxString::Format("*** Send error: %s", e.what()));
	}
#else
	if (!l_text.empty())
	{
		appendLine("*** Hub chat requires core build (FLYLINKDC_WITH_CORE)");
		m_pInput->Clear();
	}
#endif
}

void wxHubFrame::onSend(wxCommandEvent& /*p_event*/)
{
	wxCommandEvent l_evt;
	onInputEnter(l_evt);
}

void wxHubFrame::onUserActivated(wxListEvent& p_event)
{
	const wxString l_nick = p_event.GetText();
	if (l_nick.empty()) return;
	wxWindow* l_pParent = GetParent();
	wxAuiNotebook* l_pBook = nullptr;
	if (l_pParent && l_pParent->GetClassInfo() && l_pParent->GetClassInfo()->IsKindOf(wxCLASSINFO(wxAuiNotebook))) l_pBook = static_cast<wxAuiNotebook*>(l_pParent);
	if (!l_pBook) return;

#ifdef FLYLINKDC_WITH_CORE
	for (const auto& l_row : m_rows)
	{
		if (l_row.m_nick == l_nick)
		{
			auto* l_pApp = static_cast<wxFlylinkApp*>(wxApp::GetInstance());
			if (l_pApp && l_pApp->getMainFrame())
			{
				l_pApp->getMainFrame()->showPrivateMessage(l_row.m_user, l_nick, wxEmptyString, false);
				return;
			}
			break;
		}
	}
#endif
	l_pBook->AddPage(new wxPMFrame(l_pBook, l_nick), "PM: " + l_nick, true);
}
