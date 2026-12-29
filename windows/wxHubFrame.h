#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/splitter.h>
#include <utility>
#include <vector>
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/ClientListener.h"
#include "../client/Client.h"
#include "../client/ClientManager.h"
#include "../client/OnlineUser.h"
#include "../client/ChatMessage.h"
#endif

class wxHubFrame : public wxPanel
#ifdef FLYLINKDC_WITH_CORE
	, private ClientListener
#endif
{
	public:
		wxHubFrame(wxWindow* p_parent, const wxString& p_address);
		~wxHubFrame() override;

		wxString GetAddress() const { return m_address; }
		int getOnlineCount() const { return (int)m_rows.size(); }

	private:
		void onSend(wxCommandEvent& p_event);
		void onInputEnter(wxCommandEvent& p_event);
		void onFilterText(wxCommandEvent& p_event);
		void onUserActivated(wxListEvent& p_event);
		void connectHub();
		void appendLine(const wxString& p_line);
		void updateUsers();
		void rebuildUsers();

#ifdef FLYLINKDC_WITH_CORE
		void on(Connecting, const Client*) noexcept override;
		void on(Connected, const Client*) noexcept override;
		void on(ClientFailed, const Client*, const std::string& p_reason) noexcept override;
		void on(Message, const Client*, std::unique_ptr<ChatMessage>& p_message) noexcept override;
		void on(StatusMessage, const Client*, const std::string& p_message, int) noexcept override;
		void on(UsersUpdated, const Client*, const OnlineUserList&) noexcept override;
		void on(UserRemoved, const Client*, const OnlineUserPtr&) noexcept override;
#endif

		struct UserRow
		{
			wxString m_nick;
			wxString m_shared;
#ifdef FLYLINKDC_WITH_CORE
			HintedUser m_user;
#endif
		};

		wxString m_address;
		wxTextCtrl* m_pChat = nullptr;
		wxTextCtrl* m_pInput = nullptr;
		wxTextCtrl* m_pFilter = nullptr;
		wxListCtrl* m_pUsers = nullptr;
		std::vector<UserRow> m_rows;
#ifdef FLYLINKDC_WITH_CORE
		Client* m_pClient = nullptr;
#endif
		bool m_connected = false;

		wxDECLARE_EVENT_TABLE();
};
