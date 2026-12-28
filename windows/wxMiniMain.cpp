#include <wx/wx.h>
#include <wx/textctrl.h>
#include <wx/sizer.h>
#include <wx/statline.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>
#include <wx/notebook.h>
#include <wx/listbox.h>
#include <wx/listctrl.h>
#include <wx/textdlg.h>
#include <wx/clipbrd.h>
#include <wx/dataobj.h>
#include <wx/dialog.h>

#include <atomic>
#include <cerrno>
#include <system_error>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <map>
#include <set>
#include <algorithm>

#include "sockpp/tcp_connector.h"
#include "sockpp/version.h"

#ifdef FLYLINKDC_WITH_LIBTORRENT
#include <libtorrent/session.hpp>
#include <libtorrent/add_torrent_params.hpp>
#include <libtorrent/magnet_uri.hpp>
#include <libtorrent/torrent_handle.hpp>
#include <libtorrent/alert_types.hpp>
#include <libtorrent/settings_pack.hpp>
#endif

namespace {

std::string g_toUtf8(const wxString& p_s)
{
	const auto l_buf = p_s.utf8_str();
	return std::string(l_buf.data(), l_buf.length());
}

wxString g_fromUtf8(const std::string& p_s)
{
	return wxString::FromUTF8(p_s.c_str(), p_s.size());
}

std::string g_trimCrLf(std::string p_s)
{
	while (!p_s.empty() && (p_s.back() == '\n' || p_s.back() == '\r'))
		p_s.pop_back();
	return p_s;
}

std::string g_nmdcEscape(const std::string& p_in)
{
	static const char* l_hex = "0123456789ABCDEF";
	std::string l_out;
	l_out.reserve(p_in.size());
	for (unsigned char l_c : p_in)
	{
		if (l_c == 0 || l_c == 5 || l_c == 124 || l_c == 96 || l_c == 126 || l_c == 36)
		{
			l_out += "/%DCN";
			l_out += l_hex[(l_c >> 4) & 0x0F];
			l_out += l_hex[l_c & 0x0F];
			l_out += "%/";
		}
		else
		{
			l_out += static_cast<char>(l_c);
		}
	}
	return l_out;
}

std::string g_nmdcKey(const std::string& p_lock)
{
	if (p_lock.empty())
		return std::string();
	std::vector<unsigned char> l_key(p_lock.size());
	l_key[0] = static_cast<unsigned char>(p_lock[0] ^ 5);
	for (size_t l_i = 1; l_i < p_lock.size(); ++l_i)
		l_key[l_i] = static_cast<unsigned char>(p_lock[l_i] ^ p_lock[l_i - 1]);
	for (size_t l_i = 0; l_i < l_key.size(); ++l_i)
		l_key[l_i] = static_cast<unsigned char>(((l_key[l_i] << 4) & 0xF0) | ((l_key[l_i] >> 4) & 0x0F));
	std::string l_raw;
	l_raw.reserve(l_key.size());
	for (unsigned char l_c : l_key)
		l_raw += static_cast<char>(l_c);
	return g_nmdcEscape(l_raw);
}

bool g_parseHostPort(const std::string& p_addr, std::string& p_host, uint16_t& p_port)
{
	p_host.clear();
	p_port = 411;
	if (p_addr.empty())
		return false;
	std::string l_s = p_addr;
	const auto l_scheme = l_s.find("://");
	if (l_scheme != std::string::npos)
		l_s = l_s.substr(l_scheme + 3);
	const auto l_slash = l_s.find('/');
	if (l_slash != std::string::npos)
		l_s = l_s.substr(0, l_slash);
	const auto l_pos = l_s.rfind(':');
	if (l_pos != std::string::npos && l_pos > 0 && l_pos + 1 < l_s.size())
	{
		p_host = l_s.substr(0, l_pos);
		try
		{
			const int l_p = std::stoi(l_s.substr(l_pos + 1));
			if (l_p > 0 && l_p <= 65535)
				p_port = static_cast<uint16_t>(l_p);
			else
				return false;
		}
		catch (...)
		{
			return false;
		}
	}
	else
	{
		p_host = l_s;
	}
	return !p_host.empty();
}

std::string g_adcEscape(const std::string& p_in)
{
	std::string l_out;
	l_out.reserve(p_in.size());
	for (unsigned char l_c : p_in)
	{
		switch (l_c)
		{
			case ' ': l_out += "\\s"; break;
			case '\\': l_out += "\\\\"; break;
			case '\n': l_out += "\\n"; break;
			default: l_out += static_cast<char>(l_c); break;
		}
	}
	return l_out;
}

std::string g_adcUnescape(const std::string& p_in)
{
	std::string l_out;
	l_out.reserve(p_in.size());
	for (size_t l_i = 0; l_i < p_in.size(); ++l_i)
	{
		if (p_in[l_i] == '\\' && l_i + 1 < p_in.size())
		{
			const char l_n = p_in[l_i + 1];
			if (l_n == 's') { l_out += ' '; ++l_i; continue; }
			if (l_n == '\\') { l_out += '\\'; ++l_i; continue; }
			if (l_n == 'n') { l_out += '\n'; ++l_i; continue; }
		}
		l_out += p_in[l_i];
	}
	return l_out;
}

wxString g_configPath()
{
	wxFileName l_fn(wxStandardPaths::Get().GetUserConfigDir(), "flylinkdc_mini.conf");
	return l_fn.GetFullPath();
}

} // namespace

enum class HubProto
{
	Unknown,
	NMDC,
	ADC
};

class MiniHubPanel : public wxPanel
{
	public:
		explicit MiniHubPanel(wxWindow* p_parent);
		~MiniHubPanel() override;

		void connectHub(const wxString& p_addr, const wxString& p_nick, const wxString& p_password);
		void disconnectHub();
		void prefill(const wxString& p_addr, const wxString& p_nick, const wxString& p_password);
		void saveToStream(std::ofstream& p_out, int p_index) const;
		wxString getAddress() const;
		wxString getNick() const;
		wxString getPassword() const;
		bool isConnected() const { return m_running.load(); }
		bool getAutoConnect() const { return m_autoConnect; }
		void setAutoConnect(bool p_v) { m_autoConnect = p_v; }

	private:
		void onConnect(wxCommandEvent& p_event);
		void onDisconnect(wxCommandEvent& p_event);
		void onSend(wxCommandEvent& p_event);
		void onSearch(wxCommandEvent& p_event);
		void onPmUser();

		void appendLog(const wxString& p_line);
		void startReadLoop();
		void stopConnection();
		void sendRaw(const std::string& p_data);
		void handleHubData(const std::string& p_chunk);
		void handleNmdcCommand(const std::string& p_cmd);
		void handleAdcLine(const std::string& p_line);
		void refreshUsers();
		void clearUsers();
		void addSearchResult(const std::string& p_source, const std::string& p_from, const std::string& p_file, const std::string& p_size, const std::string& p_raw);
		void onSearchResultActivate(wxListEvent& p_event);

		wxTextCtrl* m_pHubAddress = nullptr;
		wxTextCtrl* m_pNick = nullptr;
		wxTextCtrl* m_pPassword = nullptr;
		wxTextCtrl* m_pLog = nullptr;
		wxTextCtrl* m_pChatInput = nullptr;
		wxTextCtrl* m_pSearchInput = nullptr;
		wxListBox* m_pUsers = nullptr;
		wxListCtrl* m_pSearchResults = nullptr;

		std::unique_ptr<sockpp::tcp_connector> m_pConn;
		std::thread m_readThread;
		std::atomic<bool> m_running{false};
		std::mutex m_writeMutex;
		std::string m_nick = "flylink_mini";
		std::string m_password;
		std::string m_recvBuf;
		bool m_handshakeDone = false;
		HubProto m_proto = HubProto::Unknown;
		std::string m_adcSid;
		std::map<std::string, std::string> m_adcSidToNick;
		std::set<std::string> m_nmdcUsers;
		bool m_autoConnect = false;
};

MiniHubPanel::MiniHubPanel(wxWindow* p_parent)
	: wxPanel(p_parent, wxID_ANY)
{
	auto* l_pRoot = new wxBoxSizer(wxVERTICAL);

	auto* l_pHubRow = new wxBoxSizer(wxHORIZONTAL);
	l_pHubRow->Add(new wxStaticText(this, wxID_ANY, "Hub:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_pHubAddress = new wxTextCtrl(this, wxID_ANY, "127.0.0.1:411");
	l_pHubRow->Add(m_pHubAddress, 2, wxRIGHT, 8);
	l_pHubRow->Add(new wxStaticText(this, wxID_ANY, "Nick:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_pNick = new wxTextCtrl(this, wxID_ANY, "flylink_mini", wxDefaultPosition, wxSize(130, -1));
	l_pHubRow->Add(m_pNick, 0, wxRIGHT, 8);
	l_pHubRow->Add(new wxStaticText(this, wxID_ANY, "Password:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_pPassword = new wxTextCtrl(this, wxID_ANY, "", wxDefaultPosition, wxSize(120, -1), wxTE_PASSWORD);
	l_pHubRow->Add(m_pPassword, 0, wxRIGHT, 8);
	auto* l_pConnectBtn = new wxButton(this, wxID_ANY, "Connect");
	auto* l_pDisconnectBtn = new wxButton(this, wxID_ANY, "Disconnect");
	l_pHubRow->Add(l_pConnectBtn, 0, wxRIGHT, 4);
	l_pHubRow->Add(l_pDisconnectBtn, 0);
	l_pRoot->Add(l_pHubRow, 0, wxEXPAND | wxALL, 8);

	auto* l_pMid = new wxBoxSizer(wxHORIZONTAL);
	auto* l_pLeft = new wxBoxSizer(wxVERTICAL);
	l_pLeft->Add(new wxStaticText(this, wxID_ANY, "Hub log / chat (NMDC + ADC auto-detect):"), 0, wxBOTTOM, 4);
	m_pLog = new wxTextCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
		wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
	l_pLeft->Add(m_pLog, 1, wxEXPAND);
	l_pMid->Add(l_pLeft, 3, wxEXPAND | wxRIGHT, 8);

	auto* l_pRight = new wxBoxSizer(wxVERTICAL);
	l_pRight->Add(new wxStaticText(this, wxID_ANY, "Users:"), 0, wxBOTTOM, 4);
	m_pUsers = new wxListBox(this, wxID_ANY);
	l_pRight->Add(m_pUsers, 1, wxEXPAND);
	l_pMid->Add(l_pRight, 1, wxEXPAND);
	l_pRoot->Add(l_pMid, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

	auto* l_pChatRow = new wxBoxSizer(wxHORIZONTAL);
	m_pChatInput = new wxTextCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
	l_pChatRow->Add(m_pChatInput, 1, wxRIGHT, 8);
	auto* l_pSendBtn = new wxButton(this, wxID_ANY, "Send");
	l_pChatRow->Add(l_pSendBtn, 0);
	l_pRoot->Add(l_pChatRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

	auto* l_pSearchRow = new wxBoxSizer(wxHORIZONTAL);
	l_pSearchRow->Add(new wxStaticText(this, wxID_ANY, "Search:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_pSearchInput = new wxTextCtrl(this, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
	l_pSearchRow->Add(m_pSearchInput, 1, wxRIGHT, 8);
	auto* l_pSearchBtn = new wxButton(this, wxID_ANY, "Search hub");
	l_pSearchRow->Add(l_pSearchBtn, 0);
	l_pRoot->Add(l_pSearchRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

	l_pRoot->Add(new wxStaticText(this, wxID_ANY, "Search results (double-click to copy):"), 0, wxLEFT | wxRIGHT, 8);
	m_pSearchResults = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxSize(-1, 140), wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pSearchResults->InsertColumn(0, "Source", wxLIST_FORMAT_LEFT, 70);
	m_pSearchResults->InsertColumn(1, "User/From", wxLIST_FORMAT_LEFT, 140);
	m_pSearchResults->InsertColumn(2, "File / Raw", wxLIST_FORMAT_LEFT, 520);
	m_pSearchResults->InsertColumn(3, "Size", wxLIST_FORMAT_RIGHT, 90);
	l_pRoot->Add(m_pSearchResults, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

	SetSizer(l_pRoot);

	l_pConnectBtn->Bind(wxEVT_BUTTON, &MiniHubPanel::onConnect, this);
	l_pDisconnectBtn->Bind(wxEVT_BUTTON, &MiniHubPanel::onDisconnect, this);
	l_pSendBtn->Bind(wxEVT_BUTTON, &MiniHubPanel::onSend, this);
	l_pSearchBtn->Bind(wxEVT_BUTTON, &MiniHubPanel::onSearch, this);
	m_pChatInput->Bind(wxEVT_TEXT_ENTER, &MiniHubPanel::onSend, this);
	m_pSearchInput->Bind(wxEVT_TEXT_ENTER, &MiniHubPanel::onSearch, this);
	m_pUsers->Bind(wxEVT_LISTBOX_DCLICK, [this](wxCommandEvent&) { onPmUser(); });
	m_pSearchResults->Bind(wxEVT_LIST_ITEM_ACTIVATED, &MiniHubPanel::onSearchResultActivate, this);
}

MiniHubPanel::~MiniHubPanel()
{
	stopConnection();
}

wxString MiniHubPanel::getAddress() const { return m_pHubAddress ? m_pHubAddress->GetValue() : wxString(); }
wxString MiniHubPanel::getNick() const { return m_pNick ? m_pNick->GetValue() : wxString(); }
wxString MiniHubPanel::getPassword() const { return m_pPassword ? m_pPassword->GetValue() : wxString(); }

void MiniHubPanel::prefill(const wxString& p_addr, const wxString& p_nick, const wxString& p_password)
{
	if (m_pHubAddress) m_pHubAddress->SetValue(p_addr);
	if (m_pNick) m_pNick->SetValue(p_nick);
	if (m_pPassword) m_pPassword->SetValue(p_password);
}

void MiniHubPanel::appendLog(const wxString& p_line)
{
	if (!m_pLog) return;
	m_pLog->AppendText(p_line);
	if (!p_line.EndsWith("\n"))
		m_pLog->AppendText("\n");
}

void MiniHubPanel::clearUsers()
{
	m_adcSidToNick.clear();
	m_nmdcUsers.clear();
	if (m_pUsers) m_pUsers->Clear();
}

void MiniHubPanel::refreshUsers()
{
	if (!m_pUsers) return;
	m_pUsers->Freeze();
	m_pUsers->Clear();
	std::vector<wxString> l_names;
	if (m_proto == HubProto::ADC)
	{
		for (const auto& l_it : m_adcSidToNick)
			l_names.push_back(g_fromUtf8(l_it.second + " [" + l_it.first + "]"));
	}
	else
	{
		for (const auto& l_n : m_nmdcUsers)
			l_names.push_back(g_fromUtf8(l_n));
	}
	std::sort(l_names.begin(), l_names.end(), [](const wxString& p_a, const wxString& p_b){ return p_a.CmpNoCase(p_b) < 0; });
	for (const auto& l_n : l_names) m_pUsers->Append(l_n);
	m_pUsers->Thaw();
}

void MiniHubPanel::saveToStream(std::ofstream& p_out, int p_index) const
{
	p_out << "hub" << p_index << "=" << g_toUtf8(getAddress()) << "\n";
	p_out << "nick" << p_index << "=" << g_toUtf8(getNick()) << "\n";
	p_out << "password" << p_index << "=" << g_toUtf8(getPassword()) << "\n";
}

void MiniHubPanel::onConnect(wxCommandEvent& /*p_event*/)
{
	connectHub(m_pHubAddress->GetValue(), m_pNick->GetValue(), m_pPassword->GetValue());
}

void MiniHubPanel::onDisconnect(wxCommandEvent& /*p_event*/)
{
	disconnectHub();
	appendLog("Disconnected by user.");
}

void MiniHubPanel::connectHub(const wxString& p_addr, const wxString& p_nick, const wxString& p_password)
{
	if (m_running.load()) { appendLog("Already connected/connecting."); return; }
	const std::string l_addr = g_toUtf8(p_addr);
	std::string l_host; uint16_t l_port = 411;
	if (!g_parseHostPort(l_addr, l_host, l_port)) { appendLog("Invalid hub address. Use host:port or adc://host:port"); return; }
	m_nick = g_toUtf8(p_nick); if (m_nick.empty()) m_nick = "flylink_mini";
	m_password = g_toUtf8(p_password);
	try {
		m_pConn = std::make_unique<sockpp::tcp_connector>();
		const sockpp::inet_address l_target(l_host, l_port);
		appendLog(wxString::Format("Connecting to %s:%u ...", l_host, static_cast<unsigned>(l_port)));
		auto l_connRes = m_pConn->connect(l_target);
		if (!l_connRes) { appendLog(wxString::Format("Connect failed: %s", l_connRes.error().message().c_str())); m_pConn.reset(); return; }
		m_pConn->read_timeout(std::chrono::seconds(1));
		m_running.store(true); m_handshakeDone = false; m_recvBuf.clear(); m_proto = HubProto::Unknown; m_adcSid.clear(); clearUsers();
		appendLog("TCP connected (auto-detect NMDC/ADC).");
		startReadLoop();
	} catch (const std::exception& p_e) {
		appendLog(wxString::Format("Connect error: %s", p_e.what())); m_pConn.reset(); m_running.store(false);
	}
}

void MiniHubPanel::disconnectHub() { stopConnection(); }

void MiniHubPanel::stopConnection()
{
	m_running.store(false);
	if (m_pConn) { try { m_pConn->shutdown(); } catch (...) {} }
	if (m_readThread.joinable()) m_readThread.join();
	if (m_pConn) { try { m_pConn->close(); } catch (...) {} m_pConn.reset(); }
}

void MiniHubPanel::sendRaw(const std::string& p_data)
{
	std::lock_guard<std::mutex> l_lock(m_writeMutex);
	if (!m_pConn) return;
	const char* l_p = p_data.data(); size_t l_left = p_data.size();
	while (l_left > 0) {
		const auto l_n = m_pConn->write(l_p, l_left);
		if (!l_n || l_n.value() <= 0) {
			const std::string l_err = l_n ? "write returned 0" : l_n.error().message();
			wxTheApp->CallAfter([this, l_err]() { appendLog(wxString::Format("Send error: %s", l_err.c_str())); });
			break;
		}
		const size_t l_written = static_cast<size_t>(l_n.value()); l_p += l_written; l_left -= l_written;
	}
}

void MiniHubPanel::startReadLoop()
{
	m_readThread = std::thread([this]() {
		std::vector<char> l_buf(4096);
		while (m_running.load()) {
			if (!m_pConn) break;
			const auto l_n = m_pConn->read(l_buf.data(), l_buf.size());
			if (l_n && l_n.value() > 0) {
				const std::string l_chunk(l_buf.data(), static_cast<size_t>(l_n.value()));
				wxTheApp->CallAfter([this, l_chunk]() { handleHubData(l_chunk); });
				continue;
			}
			if (!m_pConn) break;
			const auto l_err = l_n ? std::error_code() : l_n.error();
			const int l_errVal = l_err.value();
			if (l_errVal == ETIMEDOUT || l_errVal == EAGAIN || l_errVal == EWOULDBLOCK
#ifdef _WIN32
				|| l_errVal == WSAETIMEDOUT
#endif
			) { continue; }
			if (m_running.load()) {
				const std::string l_errStr = l_n ? "connection closed" : l_n.error().message();
				wxTheApp->CallAfter([this, l_errStr]() { appendLog(wxString::Format("Read error/disconnected: %s", l_errStr.c_str())); });
			}
			m_running.store(false);
			break;
		}
	});
}

void MiniHubPanel::handleHubData(const std::string& p_chunk)
{
	m_recvBuf += p_chunk;
	if (m_proto == HubProto::Unknown) {
		if (m_recvBuf.find("$Lock ") != std::string::npos) m_proto = HubProto::NMDC;
		else if (!m_recvBuf.empty() && (m_recvBuf[0] == 'I' || m_recvBuf[0] == 'H' || m_recvBuf[0] == 'C')) {
			if (m_recvBuf.find("ISID ") != std::string::npos || m_recvBuf.find("ISUP ") != std::string::npos) m_proto = HubProto::ADC;
		}
	}
	if (m_proto == HubProto::ADC) {
		size_t l_pos = 0;
		while (true) {
			const auto l_nl = m_recvBuf.find('\n', l_pos);
			if (l_nl == std::string::npos) { if (l_pos > 0) m_recvBuf.erase(0, l_pos); break; }
			std::string l_line = m_recvBuf.substr(l_pos, l_nl - l_pos); l_pos = l_nl + 1;
			l_line = g_trimCrLf(l_line);
			if (!l_line.empty()) handleAdcLine(l_line);
		}
		return;
	}
	size_t l_pos = 0;
	while (true) {
		const auto l_bar = m_recvBuf.find('|', l_pos);
		if (l_bar == std::string::npos) { if (l_pos > 0) m_recvBuf.erase(0, l_pos); break; }
		const std::string l_cmd = m_recvBuf.substr(l_pos, l_bar - l_pos); l_pos = l_bar + 1;
		if (!l_cmd.empty()) handleNmdcCommand(l_cmd);
	}
}

void MiniHubPanel::handleNmdcCommand(const std::string& p_cmd)
{
	if (p_cmd.rfind("$Lock ", 0) == 0) {
		std::string l_lock = p_cmd.substr(6);
		const auto l_space = l_lock.find(' '); if (l_space != std::string::npos) l_lock = l_lock.substr(0, l_space);
		appendLog("[nmdc] Lock received, sending handshake...");
		const std::string l_key = g_nmdcKey(l_lock);
		sendRaw("$Supports NoGetINFO NoHello UserCommand UserIP2 TTHSearch|$Key " + l_key + "|$ValidateNick " + m_nick + "|");
		return;
	}
	if (p_cmd.rfind("$Hello ", 0) == 0) {
		const std::string l_helloNick = p_cmd.substr(7);
		if (l_helloNick == m_nick && !m_handshakeDone) {
			m_handshakeDone = true;
			appendLog("[nmdc] Logged in as " + g_fromUtf8(m_nick));
			sendRaw("$MyINFO $ALL " + m_nick + " <++ V:0.1,M:P,H:0/1/0,S:1>$ $100 $$0$|");
			sendRaw("$GetNickList|");
		} else {
			appendLog("[nmdc] Hello " + g_fromUtf8(l_helloNick));
			m_nmdcUsers.insert(l_helloNick); refreshUsers();
		}
		return;
	}
	if (p_cmd == "$BadNick") { appendLog("[nmdc] Bad nick (already in use)."); return; }
	if (p_cmd == "$GetPass") {
		if (!m_password.empty()) { appendLog("[nmdc] Password requested, sending..."); sendRaw("$MyPass " + m_password + "|"); }
		else appendLog("[nmdc] Password requested but no password set.");
		return;
	}
	if (p_cmd.rfind("$HubName ", 0) == 0) {
		const std::string l_name = p_cmd.substr(9);
		appendLog("[nmdc] Hub: " + g_fromUtf8(l_name));
		wxNotebook* l_nb = dynamic_cast<wxNotebook*>(GetParent());
		if (l_nb) { const int l_idx = l_nb->FindPage(this); if (l_idx != wxNOT_FOUND) l_nb->SetPageText(static_cast<size_t>(l_idx), g_fromUtf8(l_name)); }
		return;
	}
	if (p_cmd.rfind("$HubTopic ", 0) == 0) { appendLog("[nmdc] Topic: " + g_fromUtf8(p_cmd.substr(10))); return; }
	if (p_cmd.rfind("$NickList ", 0) == 0) {
		std::string l_list = p_cmd.substr(10); size_t l_start = 0;
		while (l_start < l_list.size()) {
			const auto l_sep = l_list.find("$$", l_start);
			const std::string l_n = (l_sep == std::string::npos) ? l_list.substr(l_start) : l_list.substr(l_start, l_sep - l_start);
			if (!l_n.empty()) m_nmdcUsers.insert(l_n);
			if (l_sep == std::string::npos) break; l_start = l_sep + 2;
		}
		appendLog("[nmdc] NickList received (" + wxString::Format("%zu", m_nmdcUsers.size()) + " users)"); refreshUsers(); return;
	}
	if (p_cmd.rfind("$OpList ", 0) == 0) { appendLog("[nmdc] OpList received"); return; }
	if (p_cmd.rfind("$Quit ", 0) == 0) { const std::string l_q = p_cmd.substr(6); m_nmdcUsers.erase(l_q); appendLog("[nmdc] Quit: " + g_fromUtf8(l_q)); refreshUsers(); return; }
	if (p_cmd.rfind("$MyINFO $ALL ", 0) == 0) {
		const std::string l_rest = p_cmd.substr(13); const auto l_sp = l_rest.find(' ');
		const std::string l_n = (l_sp == std::string::npos) ? l_rest : l_rest.substr(0, l_sp);
		if (!l_n.empty()) { m_nmdcUsers.insert(l_n); refreshUsers(); }
		return;
	}
	if (p_cmd.rfind("$SR ", 0) == 0) {
		const std::string l_sr = p_cmd.substr(4);
		appendLog("[search] " + g_fromUtf8(l_sr));
		// basic parse: nick path^E size slots^E hub
		std::string l_nick, l_file, l_size;
		const auto l_sp = l_sr.find(' ');
		if (l_sp != std::string::npos) {
			l_nick = l_sr.substr(0, l_sp);
			std::string l_rest = l_sr.substr(l_sp + 1);
			const auto l_05 = l_rest.find('\x05');
			if (l_05 != std::string::npos) {
				l_file = l_rest.substr(0, l_05);
				std::string l_after = l_rest.substr(l_05 + 1);
				// size is first token (bytes)
				size_t l_i = 0; while (l_i < l_after.size() && l_after[l_i] == ' ') ++l_i;
				size_t l_j = l_i; while (l_j < l_after.size() && l_after[l_j] >= '0' && l_after[l_j] <= '9') ++l_j;
				if (l_j > l_i) {
					try { unsigned long long l_bytes = std::stoull(l_after.substr(l_i, l_j - l_i)); l_size = std::to_string(l_bytes / 1024) + " KiB"; } catch (...) { l_size = l_after.substr(l_i, l_j - l_i); }
				}
			} else {
				l_file = l_rest;
			}
		}
		addSearchResult("NMDC", l_nick, l_file, l_size, l_sr);
		return;
	}
	if (p_cmd.rfind("$Search", 0) == 0) return;
	if (p_cmd.rfind("<", 0) == 0) { appendLog(g_fromUtf8(p_cmd)); return; }
	if (p_cmd.rfind("$To:", 0) == 0) { appendLog("[PM] " + g_fromUtf8(p_cmd)); return; }
	if (p_cmd.size() > 500) appendLog("[raw] " + g_fromUtf8(p_cmd.substr(0, 500)) + "..."); else appendLog("[raw] " + g_fromUtf8(p_cmd));
}

void MiniHubPanel::handleAdcLine(const std::string& p_line)
{
	if (p_line.size() < 4) { appendLog("[adc] " + g_fromUtf8(p_line)); return; }
	const std::string l_type = p_line.substr(0, 1);
	const std::string l_cmd = p_line.substr(1, 3);

	if (l_type == "I" && l_cmd == "SID") {
		if (p_line.size() > 5) m_adcSid = p_line.substr(5);
		appendLog("[adc] SID=" + g_fromUtf8(m_adcSid) + ", sending handshake...");
		sendRaw("HSUP ADBASE ADTIGR\nBINF " + m_adcSid + " NI" + g_adcEscape(m_nick) + " VEflylinkdc++mini/0.1 SUADC0\n");
		return;
	}
	if (l_type == "I" && l_cmd == "INF") { appendLog("[adc] Hub: " + g_fromUtf8(p_line.substr(4))); return; }
	if (l_type == "I" && l_cmd == "MSG") {
		std::string l_msg = p_line.substr(5); const auto l_pm = l_msg.find(" PM"); if (l_pm != std::string::npos) l_msg = l_msg.substr(0, l_pm);
		appendLog("[hub] " + g_fromUtf8(g_adcUnescape(l_msg))); return;
	}
	if (l_type == "B" && l_cmd == "MSG") {
		std::string l_rest = p_line.substr(5); const auto l_sp1 = l_rest.find(' ');
		if (l_sp1 != std::string::npos) {
			const std::string l_fromSid = l_rest.substr(0, l_sp1); std::string l_msg = l_rest.substr(l_sp1 + 1);
			const auto l_pm = l_msg.find(" PM"); if (l_pm != std::string::npos) l_msg = l_msg.substr(0, l_pm);
			std::string l_fromName = l_fromSid; auto l_it = m_adcSidToNick.find(l_fromSid); if (l_it != m_adcSidToNick.end()) l_fromName = l_it->second;
			appendLog("<" + g_fromUtf8(l_fromName) + "> " + g_fromUtf8(g_adcUnescape(l_msg)));
		} else appendLog("[adc] " + g_fromUtf8(p_line));
		return;
	}
	if ((l_type == 'D' || l_type == 'E') && l_cmd == "MSG") {
		// DMSG/EMSG <fromSid> <toSid> <msg> PM...
		std::string l_rest = p_line.substr(5);
		const auto l_sp1 = l_rest.find(' ');
		if (l_sp1 != std::string::npos) {
			const std::string l_fromSid = l_rest.substr(0, l_sp1);
			const std::string l_rest2 = l_rest.substr(l_sp1 + 1);
			const auto l_sp2 = l_rest2.find(' ');
			std::string l_msg = (l_sp2 == std::string::npos) ? std::string() : l_rest2.substr(l_sp2 + 1);
			const auto l_pm = l_msg.find(" PM"); if (l_pm != std::string::npos) l_msg = l_msg.substr(0, l_pm);
			std::string l_fromName = l_fromSid; auto l_it = m_adcSidToNick.find(l_fromSid); if (l_it != m_adcSidToNick.end()) l_fromName = l_it->second;
			appendLog("[PM] <" + g_fromUtf8(l_fromName) + "> " + g_fromUtf8(g_adcUnescape(l_msg)));
			return;
		}
	}
	if (l_type == "I" && l_cmd == "STA") { appendLog("[adc][STA] " + g_fromUtf8(p_line.substr(4))); return; }
	if (l_cmd == "INF") {
		std::string l_rest = p_line.substr(5); const auto l_sp = l_rest.find(' ');
		const std::string l_sid = (l_sp == std::string::npos) ? l_rest : l_rest.substr(0, l_sp);
		std::string l_nickName;
		if (l_sp != std::string::npos) {
			const std::string l_fields = l_rest.substr(l_sp + 1); size_t l_pos = 0;
			while (l_pos < l_fields.size()) {
				const auto l_next = l_fields.find(' ', l_pos);
				const std::string l_f = (l_next == std::string::npos) ? l_fields.substr(l_pos) : l_fields.substr(l_pos, l_next - l_pos);
				if (l_f.rfind("NI", 0) == 0) { l_nickName = g_adcUnescape(l_f.substr(2)); break; }
				if (l_next == std::string::npos) break; l_pos = l_next + 1;
			}
		}
		if (!l_sid.empty() && !l_nickName.empty()) {
			const bool l_new = (m_adcSidToNick.find(l_sid) == m_adcSidToNick.end());
			m_adcSidToNick[l_sid] = l_nickName;
			if (l_new) { appendLog("[adc] user: " + g_fromUtf8(l_nickName) + " (" + g_fromUtf8(l_sid) + ")"); refreshUsers(); }
			if (l_sid == m_adcSid && !m_handshakeDone) { m_handshakeDone = true; }
		}
		return;
	}
	if (l_cmd == "QUI") {
		std::string l_rest = p_line.substr(5); const auto l_sp = l_rest.find(' '); const std::string l_sid = (l_sp == std::string::npos) ? l_rest : l_rest.substr(0, l_sp);
		auto l_it = m_adcSidToNick.find(l_sid); if (l_it != m_adcSidToNick.end()) { appendLog("[adc] quit: " + g_fromUtf8(l_it->second)); m_adcSidToNick.erase(l_it); refreshUsers(); }
		return;
	}
	if (l_cmd == "SCH") return;
	if (l_cmd == "RES") {
		appendLog("[search] " + g_fromUtf8(p_line));
		std::string l_fromSid, l_file, l_size;
		// DRES <target> <from> keyvalue...
		std::string l_rest = p_line.substr(5);
		const auto l_sp1 = l_rest.find(' ');
		if (l_sp1 != std::string::npos) {
			std::string l_rest2 = l_rest.substr(l_sp1 + 1);
			const auto l_sp2 = l_rest2.find(' ');
			l_fromSid = (l_sp2 == std::string::npos) ? l_rest2 : l_rest2.substr(0, l_sp2);
			std::string l_fields = (l_sp2 == std::string::npos) ? std::string() : l_rest2.substr(l_sp2 + 1);
			// parse space-separated tokens like FNxxx SIxxx
			size_t l_pos = 0;
			while (l_pos < l_fields.size()) {
				const auto l_next = l_fields.find(' ', l_pos);
				const std::string l_f = (l_next == std::string::npos) ? l_fields.substr(l_pos) : l_fields.substr(l_pos, l_next - l_pos);
				if (l_f.rfind("FN", 0) == 0) l_file = g_adcUnescape(l_f.substr(2));
				else if (l_f.rfind("SI", 0) == 0) {
					try { unsigned long long l_bytes = std::stoull(l_f.substr(2)); l_size = std::to_string(l_bytes / 1024) + " KiB"; } catch (...) { l_size = l_f.substr(2); }
				}
				if (l_next == std::string::npos) break;
				l_pos = l_next + 1;
			}
		}
		std::string l_fromName = l_fromSid;
		auto l_it = m_adcSidToNick.find(l_fromSid);
		if (l_it != m_adcSidToNick.end()) l_fromName = l_it->second;
		addSearchResult("ADC", l_fromName, l_file, l_size, p_line);
		return;
	}
	appendLog("[adc] " + g_fromUtf8(p_line));
}

void MiniHubPanel::onSend(wxCommandEvent& /*p_event*/)
{
	const std::string l_text = g_toUtf8(m_pChatInput->GetValue()); if (l_text.empty()) return;
	if (!m_running.load() || !m_pConn) { appendLog("Not connected."); return; }
	if (m_proto == HubProto::ADC) {
		if (m_adcSid.empty()) { appendLog("ADC SID not known yet."); return; }
		sendRaw("BMSG " + m_adcSid + " " + g_adcEscape(l_text) + "\n");
	} else {
		sendRaw("<" + m_nick + "> " + g_nmdcEscape(l_text) + "|");
	}
	appendLog("<" + g_fromUtf8(m_nick) + "> " + m_pChatInput->GetValue());
	m_pChatInput->Clear();
}

void MiniHubPanel::addSearchResult(const std::string& p_source, const std::string& p_from, const std::string& p_file, const std::string& p_size, const std::string& p_raw)
{
	if (!m_pSearchResults) return;
	const long l_idx = m_pSearchResults->InsertItem(m_pSearchResults->GetItemCount(), g_fromUtf8(p_source));
	m_pSearchResults->SetItem(l_idx, 1, g_fromUtf8(p_from));
	m_pSearchResults->SetItem(l_idx, 2, g_fromUtf8(p_file.empty() ? p_raw : p_file));
	m_pSearchResults->SetItem(l_idx, 3, g_fromUtf8(p_size));
	m_pSearchResults->SetItemData(l_idx, 0);
	// store raw in column tooltip-like? not available; keep raw in log only.
	(void)p_raw;
}

void MiniHubPanel::onSearchResultActivate(wxListEvent& p_event)
{
	if (!m_pSearchResults) return;
	const long l_idx = p_event.GetIndex();
	if (l_idx < 0) return;
	wxString l_text;
	for (int l_c = 0; l_c < 4; ++l_c)
	{
		if (!l_text.empty()) l_text += " | ";
		l_text += m_pSearchResults->GetItemText(l_idx, l_c);
	}
	if (wxTheClipboard->Open())
	{
		wxTheClipboard->SetData(new wxTextDataObject(l_text));
		wxTheClipboard->Close();
		appendLog("[search] copied: " + l_text);
	}
}

void MiniHubPanel::onPmUser()
{
	if (!m_pUsers) return;
	const int l_sel = m_pUsers->GetSelection();
	if (l_sel == wxNOT_FOUND) return;
	const wxString l_item = m_pUsers->GetString(l_sel);
	if (l_item.empty()) return;

	wxString l_target = l_item;
	wxString l_targetSid;
	// ADC format: "nick [SID]"
	const int l_lb = l_item.Find('[');
	const int l_rb = l_item.Find(']');
	if (l_lb != wxNOT_FOUND && l_rb != wxNOT_FOUND && l_rb > l_lb)
	{
		l_target = l_item.Left(l_lb).Trim(true).Trim(false);
		l_targetSid = l_item.Mid(l_lb + 1, l_rb - l_lb - 1);
	}

	wxTextEntryDialog l_dlg(this, "Private message to " + l_target + ":", "PM");
	if (l_dlg.ShowModal() != wxID_OK) return;
	const std::string l_msg = g_toUtf8(l_dlg.GetValue());
	if (l_msg.empty()) return;
	if (!m_running.load() || !m_pConn) { appendLog("Not connected."); return; }

	if (m_proto == HubProto::ADC)
	{
		if (m_adcSid.empty() || l_targetSid.empty()) { appendLog("ADC PM: missing SID."); return; }
		const std::string l_wire = "DMSG " + m_adcSid + " " + g_toUtf8(l_targetSid) + " " + g_adcEscape(l_msg) + " PM" + m_adcSid + "\n";
		sendRaw(l_wire);
		appendLog("[PM -> " + l_target + "] " + l_dlg.GetValue());
	}
	else
	{
		const std::string l_wire = "$To: " + g_toUtf8(l_target) + " From: " + m_nick + " $<" + m_nick + "> " + g_nmdcEscape(l_msg) + "|";
		sendRaw(l_wire);
		appendLog("[PM -> " + l_target + "] " + l_dlg.GetValue());
	}
}

void MiniHubPanel::onSearch(wxCommandEvent& /*p_event*/)
{
	const std::string l_text = g_toUtf8(m_pSearchInput->GetValue()); if (l_text.empty()) return;
	if (!m_running.load() || !m_pConn) { appendLog("Not connected."); return; }
	if (m_pSearchResults) m_pSearchResults->DeleteAllItems();
	if (m_proto == HubProto::ADC) {
		if (m_adcSid.empty()) { appendLog("ADC SID not known yet."); return; }
		sendRaw("BSCH " + m_adcSid + " AN" + g_adcEscape(l_text) + "\n");
		appendLog("[search] ADC search sent: " + m_pSearchInput->GetValue());
		return;
	}
	std::string l_term = l_text; for (char& l_c : l_term) { if (l_c == ' ') l_c = '$'; }
	sendRaw("$Search Hub:" + m_nick + " F?F?0?1?" + l_term + "|");
	appendLog("[search] NMDC search sent: " + m_pSearchInput->GetValue());
}

class wxMiniMainFrame : public wxFrame
{
	public:
		wxMiniMainFrame();
		~wxMiniMainFrame() override;

	private:
		void onAddHubTab(wxCommandEvent& p_event);
		void onCloseHubTab(wxCommandEvent& p_event);
		void onSaveConfig(wxCommandEvent& p_event);
		void onAddMagnet(wxCommandEvent& p_event);
		void onPickTorrent(wxCommandEvent& p_event);
		void onClose(wxCloseEvent& p_event);
		void onRenameTab(wxCommandEvent& p_event);
		void onConnectAll(wxCommandEvent& p_event);
		void onDisconnectAll(wxCommandEvent& p_event);
		void onManageHubs(wxCommandEvent& p_event);
		void pollTorrentAlerts();
		void loadConfig();
		void saveConfig();
		MiniHubPanel* addHubTab(const wxString& p_addr, const wxString& p_nick, const wxString& p_password, bool p_connect);

		wxNotebook* m_pNotebook = nullptr;
		wxTextCtrl* m_pMagnet = nullptr;
		wxTextCtrl* m_pSavePath = nullptr;
		wxTextCtrl* m_pTorrentStatus = nullptr;
		wxTimer m_timer;

#ifdef FLYLINKDC_WITH_LIBTORRENT
		std::unique_ptr<lt::session> m_pSession;
#endif
};

class wxMiniApp : public wxApp
{
	public:
		bool OnInit() override;
};

wxIMPLEMENT_APP(wxMiniApp);

bool wxMiniApp::OnInit()
{
	if (!wxApp::OnInit()) return false;
	sockpp::initialize();
	auto* l_pFrame = new wxMiniMainFrame();
	l_pFrame->Show(true);
	return true;
}

static constexpr int kIdAddHub = wxID_HIGHEST + 20;
static constexpr int kIdCloseHub = wxID_HIGHEST + 21;
static constexpr int kIdSaveConfig = wxID_HIGHEST + 22;
static constexpr int kIdAddMagnet = wxID_HIGHEST + 23;
static constexpr int kIdPickTorrent = wxID_HIGHEST + 24;
static constexpr int kIdTimer = wxID_HIGHEST + 25;
static constexpr int kIdRenameTab = wxID_HIGHEST + 26;
static constexpr int kIdConnectAll = wxID_HIGHEST + 27;
static constexpr int kIdDisconnectAll = wxID_HIGHEST + 28;
static constexpr int kIdManageHubs = wxID_HIGHEST + 29;

wxMiniMainFrame::wxMiniMainFrame()
	: wxFrame(nullptr, wxID_ANY, "FlylinkDC++ mini (macOS/Linux)", wxDefaultPosition, wxSize(1150, 800))
	, m_timer(this, kIdTimer)
{
	auto* l_pPanel = new wxPanel(this);
	auto* l_pRoot = new wxBoxSizer(wxVERTICAL);

	auto* l_pTop = new wxBoxSizer(wxHORIZONTAL);
	l_pTop->Add(new wxButton(l_pPanel, kIdAddHub, "+ Add hub tab"), 0, wxRIGHT, 6);
	l_pTop->Add(new wxButton(l_pPanel, kIdCloseHub, "Close current tab"), 0, wxRIGHT, 6);
	l_pTop->Add(new wxButton(l_pPanel, kIdSaveConfig, "Save settings"), 0, wxRIGHT, 6);
	l_pTop->Add(new wxButton(l_pPanel, kIdRenameTab, "Rename tab"), 0, wxRIGHT, 6);
	l_pTop->Add(new wxButton(l_pPanel, kIdConnectAll, "Connect all"), 0, wxRIGHT, 6);
	l_pTop->Add(new wxButton(l_pPanel, kIdDisconnectAll, "Disconnect all"), 0, wxRIGHT, 6);
	l_pTop->Add(new wxButton(l_pPanel, kIdManageHubs, "Manage hubs..."), 0);
	l_pRoot->Add(l_pTop, 0, wxALL, 8);

	m_pNotebook = new wxNotebook(l_pPanel, wxID_ANY);
	l_pRoot->Add(m_pNotebook, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

	l_pRoot->Add(new wxStaticLine(l_pPanel), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);
	l_pRoot->Add(new wxStaticText(l_pPanel, wxID_ANY, "Magnet / .torrent path (shared):"), 0, wxLEFT | wxRIGHT, 8);
	auto* l_pMagRow = new wxBoxSizer(wxHORIZONTAL);
	m_pMagnet = new wxTextCtrl(l_pPanel, wxID_ANY, "");
	l_pMagRow->Add(m_pMagnet, 1, wxRIGHT, 8);
	l_pMagRow->Add(new wxButton(l_pPanel, kIdPickTorrent, "Open .torrent..."), 0, wxRIGHT, 4);
	l_pMagRow->Add(new wxButton(l_pPanel, kIdAddMagnet, "Add torrent"), 0);
	l_pRoot->Add(l_pMagRow, 0, wxEXPAND | wxALL, 8);

	auto* l_pSaveRow = new wxBoxSizer(wxHORIZONTAL);
	l_pSaveRow->Add(new wxStaticText(l_pPanel, wxID_ANY, "Save path:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_pSavePath = new wxTextCtrl(l_pPanel, wxID_ANY, ".");
	l_pSaveRow->Add(m_pSavePath, 1);
	l_pRoot->Add(l_pSaveRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

	l_pRoot->Add(new wxStaticText(l_pPanel, wxID_ANY, "Torrent status:"), 0, wxLEFT | wxRIGHT, 8);
	m_pTorrentStatus = new wxTextCtrl(l_pPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(-1, 100),
		wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
	l_pRoot->Add(m_pTorrentStatus, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

	l_pPanel->SetSizer(l_pRoot);

	auto* l_pMenuFile = new wxMenu();
	l_pMenuFile->Append(kIdSaveConfig, "Save settings\tCtrl-S");
	l_pMenuFile->AppendSeparator();
	l_pMenuFile->Append(wxID_EXIT, "Exit");
	auto* l_pMenuBar = new wxMenuBar();
	l_pMenuBar->Append(l_pMenuFile, "&File");
	SetMenuBar(l_pMenuBar);
	CreateStatusBar();
	SetStatusText("Ready");

	Bind(wxEVT_BUTTON, &wxMiniMainFrame::onAddHubTab, this, kIdAddHub);
	Bind(wxEVT_BUTTON, &wxMiniMainFrame::onCloseHubTab, this, kIdCloseHub);
	Bind(wxEVT_BUTTON, &wxMiniMainFrame::onSaveConfig, this, kIdSaveConfig);
	Bind(wxEVT_MENU, &wxMiniMainFrame::onSaveConfig, this, kIdSaveConfig);
	Bind(wxEVT_BUTTON, &wxMiniMainFrame::onRenameTab, this, kIdRenameTab);
	Bind(wxEVT_BUTTON, &wxMiniMainFrame::onConnectAll, this, kIdConnectAll);
	Bind(wxEVT_BUTTON, &wxMiniMainFrame::onDisconnectAll, this, kIdDisconnectAll);
	Bind(wxEVT_BUTTON, &wxMiniMainFrame::onManageHubs, this, kIdManageHubs);
	Bind(wxEVT_BUTTON, &wxMiniMainFrame::onAddMagnet, this, kIdAddMagnet);
	Bind(wxEVT_BUTTON, &wxMiniMainFrame::onPickTorrent, this, kIdPickTorrent);
	Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
	Bind(wxEVT_CLOSE_WINDOW, &wxMiniMainFrame::onClose, this);
	Bind(wxEVT_TIMER, [this](wxTimerEvent&) { pollTorrentAlerts(); }, kIdTimer);

#ifdef FLYLINKDC_WITH_LIBTORRENT
	try {
		lt::settings_pack l_pack;
		l_pack.set_str(lt::settings_pack::listen_interfaces, "0.0.0.0:6881,[::]:6881");
		m_pSession = std::make_unique<lt::session>(l_pack);
	} catch (const std::exception& p_e) {
		if (m_pTorrentStatus) m_pTorrentStatus->SetValue(wxString::Format("libtorrent init error: %s", p_e.what()));
	}
#endif

	loadConfig();
	if (m_pNotebook->GetPageCount() == 0)
		addHubTab("127.0.0.1:411", "flylink_mini", "", false);

	m_timer.Start(1000);
}

wxMiniMainFrame::~wxMiniMainFrame()
{
#ifdef FLYLINKDC_WITH_LIBTORRENT
	m_pSession.reset();
#endif
}

MiniHubPanel* wxMiniMainFrame::addHubTab(const wxString& p_addr, const wxString& p_nick, const wxString& p_password, bool p_connect)
{
	auto* l_pPage = new MiniHubPanel(m_pNotebook);
	l_pPage->prefill(p_addr, p_nick, p_password);
	m_pNotebook->AddPage(l_pPage, p_addr.empty() ? wxString("Hub") : p_addr, true);
	if (p_connect)
		l_pPage->connectHub(p_addr, p_nick, p_password);
	return l_pPage;
}

void wxMiniMainFrame::onAddHubTab(wxCommandEvent& /*p_event*/)
{
	addHubTab("adc://hub.example.org:1511", "flylink_mini", "", false);
}

void wxMiniMainFrame::onCloseHubTab(wxCommandEvent& /*p_event*/)
{
	if (!m_pNotebook) return;
	const int l_sel = m_pNotebook->GetSelection();
	if (l_sel == wxNOT_FOUND) return;
	auto* l_page = dynamic_cast<MiniHubPanel*>(m_pNotebook->GetPage(l_sel));
	if (l_page) l_page->disconnectHub();
	m_pNotebook->DeletePage(l_sel);
	if (m_pNotebook->GetPageCount() == 0)
		addHubTab("127.0.0.1:411", "flylink_mini", "", false);
}

void wxMiniMainFrame::onClose(wxCloseEvent& p_event)
{
	m_timer.Stop();
	saveConfig();
	if (m_pNotebook)
	{
		for (size_t l_i = 0; l_i < m_pNotebook->GetPageCount(); ++l_i)
		{
			auto* l_page = dynamic_cast<MiniHubPanel*>(m_pNotebook->GetPage(l_i));
			if (l_page) l_page->disconnectHub();
		}
	}
	p_event.Skip();
}

void wxMiniMainFrame::loadConfig()
{
	std::ifstream l_in(g_toUtf8(g_configPath()));
	if (!l_in.is_open()) return;
	std::string l_line;
	std::map<std::string, std::string> l_kv;
	while (std::getline(l_in, l_line))
	{
		l_line = g_trimCrLf(l_line);
		const auto l_eq = l_line.find('=');
		if (l_eq == std::string::npos) continue;
		l_kv[l_line.substr(0, l_eq)] = l_line.substr(l_eq + 1);
	}
	if (m_pMagnet && l_kv.count("magnet")) m_pMagnet->SetValue(g_fromUtf8(l_kv["magnet"]));
	if (m_pSavePath && l_kv.count("save_path")) m_pSavePath->SetValue(g_fromUtf8(l_kv["save_path"]));

	int l_added = 0;
	for (int l_i = 0; l_i < 50; ++l_i)
	{
		const std::string l_hk = "hub" + std::to_string(l_i);
		if (!l_kv.count(l_hk)) continue;
		const std::string l_nk = "nick" + std::to_string(l_i);
		const std::string l_pk = "password" + std::to_string(l_i);
		const std::string l_ak = "autoconnect" + std::to_string(l_i);
		const std::string l_namek = "name" + std::to_string(l_i);
		const bool l_auto = (l_kv.count(l_ak) && l_kv[l_ak] == "1");
		auto* l_page = addHubTab(g_fromUtf8(l_kv[l_hk]), g_fromUtf8(l_kv.count(l_nk) ? l_kv[l_nk] : "flylink_mini"), g_fromUtf8(l_kv.count(l_pk) ? l_kv[l_pk] : ""), false);
		if (l_page) l_page->setAutoConnect(l_auto);
		if (l_kv.count(l_namek) && !l_kv[l_namek].empty() && m_pNotebook)
		{
			const int l_idx = m_pNotebook->FindPage(l_page);
			if (l_idx != wxNOT_FOUND) m_pNotebook->SetPageText(static_cast<size_t>(l_idx), g_fromUtf8(l_kv[l_namek]));
		}
		if (l_auto && l_page)
			l_page->connectHub(l_page->getAddress(), l_page->getNick(), l_page->getPassword());
		++l_added;
	}
	// backward compat: single hub
	if (l_added == 0 && l_kv.count("hub"))
	{
		addHubTab(g_fromUtf8(l_kv["hub"]), g_fromUtf8(l_kv.count("nick") ? l_kv["nick"] : "flylink_mini"), g_fromUtf8(l_kv.count("password") ? l_kv["password"] : ""), false);
	}
}

void wxMiniMainFrame::saveConfig()
{
	std::ofstream l_out(g_toUtf8(g_configPath()), std::ios::trunc);
	if (!l_out.is_open()) return;
	if (m_pMagnet) l_out << "magnet=" << g_toUtf8(m_pMagnet->GetValue()) << "\n";
	if (m_pSavePath) l_out << "save_path=" << g_toUtf8(m_pSavePath->GetValue()) << "\n";
	if (!m_pNotebook) return;
	int l_index = 0;
	for (size_t l_i = 0; l_i < m_pNotebook->GetPageCount(); ++l_i)
	{
		auto* l_page = dynamic_cast<MiniHubPanel*>(m_pNotebook->GetPage(l_i));
		if (!l_page) continue;
		l_page->saveToStream(l_out, l_index);
		l_out << "name" << l_index << "=" << g_toUtf8(m_pNotebook->GetPageText(l_i)) << "\n";
		l_out << "autoconnect" << l_index << "=" << ((l_page->getAutoConnect() || l_page->isConnected()) ? "1" : "0") << "\n";
		++l_index;
	}
}

void wxMiniMainFrame::onSaveConfig(wxCommandEvent& /*p_event*/)
{
	saveConfig();
	SetStatusText("Settings saved: " + g_configPath());
}

void wxMiniMainFrame::onRenameTab(wxCommandEvent& /*p_event*/)
{
	if (!m_pNotebook) return;
	const int l_sel = m_pNotebook->GetSelection();
	if (l_sel == wxNOT_FOUND) return;
	wxTextEntryDialog l_dlg(this, "Tab name:", "Rename hub tab", m_pNotebook->GetPageText(l_sel));
	if (l_dlg.ShowModal() != wxID_OK) return;
	const wxString l_name = l_dlg.GetValue();
	if (!l_name.empty())
		m_pNotebook->SetPageText(l_sel, l_name);
}

void wxMiniMainFrame::onConnectAll(wxCommandEvent& /*p_event*/)
{
	if (!m_pNotebook) return;
	for (size_t l_i = 0; l_i < m_pNotebook->GetPageCount(); ++l_i)
	{
		auto* l_page = dynamic_cast<MiniHubPanel*>(m_pNotebook->GetPage(l_i));
		if (l_page && !l_page->isConnected())
			l_page->connectHub(l_page->getAddress(), l_page->getNick(), l_page->getPassword());
	}
}

void wxMiniMainFrame::onDisconnectAll(wxCommandEvent& /*p_event*/)
{
	if (!m_pNotebook) return;
	for (size_t l_i = 0; l_i < m_pNotebook->GetPageCount(); ++l_i)
	{
		auto* l_page = dynamic_cast<MiniHubPanel*>(m_pNotebook->GetPage(l_i));
		if (l_page)
			l_page->disconnectHub();
	}
}

void wxMiniMainFrame::onManageHubs(wxCommandEvent& /*p_event*/)
{
	if (!m_pNotebook) return;
	wxDialog l_dlg(this, wxID_ANY, "Favorite hubs (tabs)", wxDefaultPosition, wxSize(800, 400));
	auto* l_root = new wxBoxSizer(wxVERTICAL);
	auto* l_list = new wxListCtrl(&l_dlg, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	l_list->InsertColumn(0, "Name", wxLIST_FORMAT_LEFT, 160);
	l_list->InsertColumn(1, "Address", wxLIST_FORMAT_LEFT, 260);
	l_list->InsertColumn(2, "Nick", wxLIST_FORMAT_LEFT, 120);
	l_list->InsertColumn(3, "Auto", wxLIST_FORMAT_LEFT, 60);
	l_list->InsertColumn(4, "Connected", wxLIST_FORMAT_LEFT, 80);
	l_root->Add(l_list, 1, wxEXPAND | wxALL, 8);

	auto l_refresh = [&]() {
		l_list->DeleteAllItems();
		for (size_t l_i = 0; l_i < m_pNotebook->GetPageCount(); ++l_i) {
			auto* l_page = dynamic_cast<MiniHubPanel*>(m_pNotebook->GetPage(l_i));
			if (!l_page) continue;
			const long l_row = l_list->InsertItem(l_list->GetItemCount(), m_pNotebook->GetPageText(l_i));
			l_list->SetItem(l_row, 1, l_page->getAddress());
			l_list->SetItem(l_row, 2, l_page->getNick());
			l_list->SetItem(l_row, 3, l_page->getAutoConnect() ? "yes" : "no");
			l_list->SetItem(l_row, 4, l_page->isConnected() ? "yes" : "no");
			l_list->SetItemData(l_row, static_cast<long>(l_i));
		}
	};
	l_refresh();

	auto* l_btns = new wxBoxSizer(wxHORIZONTAL);
	auto* l_add = new wxButton(&l_dlg, wxID_ANY, "Add tab");
	auto* l_remove = new wxButton(&l_dlg, wxID_ANY, "Remove");
	auto* l_toggle = new wxButton(&l_dlg, wxID_ANY, "Toggle auto-connect");
	auto* l_connect = new wxButton(&l_dlg, wxID_ANY, "Connect");
	auto* l_close = new wxButton(&l_dlg, wxID_OK, "Close");
	l_btns->Add(l_add, 0, wxRIGHT, 6);
	l_btns->Add(l_remove, 0, wxRIGHT, 6);
	l_btns->Add(l_toggle, 0, wxRIGHT, 6);
	l_btns->Add(l_connect, 0, wxRIGHT, 6);
	l_btns->AddStretchSpacer();
	l_btns->Add(l_close, 0);
	l_root->Add(l_btns, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);
	l_dlg.SetSizer(l_root);

	l_add->Bind(wxEVT_BUTTON, [&](wxCommandEvent&) {
		addHubTab("adc://hub.example.org:1511", "flylink_mini", "", false);
		l_refresh();
	});
	l_remove->Bind(wxEVT_BUTTON, [&](wxCommandEvent&) {
		long l_sel = l_list->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
		if (l_sel < 0) return;
		const int l_pageIdx = static_cast<int>(l_list->GetItemData(l_sel));
		if (l_pageIdx < 0 || l_pageIdx >= static_cast<int>(m_pNotebook->GetPageCount())) return;
		auto* l_page = dynamic_cast<MiniHubPanel*>(m_pNotebook->GetPage(static_cast<size_t>(l_pageIdx)));
		if (l_page) l_page->disconnectHub();
		m_pNotebook->DeletePage(static_cast<size_t>(l_pageIdx));
		if (m_pNotebook->GetPageCount() == 0) addHubTab("127.0.0.1:411", "flylink_mini", "", false);
		l_refresh();
	});
	l_toggle->Bind(wxEVT_BUTTON, [&](wxCommandEvent&) {
		long l_sel = l_list->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
		if (l_sel < 0) return;
		const int l_pageIdx = static_cast<int>(l_list->GetItemData(l_sel));
		if (l_pageIdx < 0 || l_pageIdx >= static_cast<int>(m_pNotebook->GetPageCount())) return;
		auto* l_page = dynamic_cast<MiniHubPanel*>(m_pNotebook->GetPage(static_cast<size_t>(l_pageIdx)));
		if (!l_page) return;
		l_page->setAutoConnect(!l_page->getAutoConnect());
		l_refresh();
	});
	l_connect->Bind(wxEVT_BUTTON, [&](wxCommandEvent&) {
		long l_sel = l_list->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
		if (l_sel < 0) return;
		const int l_pageIdx = static_cast<int>(l_list->GetItemData(l_sel));
		if (l_pageIdx < 0 || l_pageIdx >= static_cast<int>(m_pNotebook->GetPageCount())) return;
		auto* l_page = dynamic_cast<MiniHubPanel*>(m_pNotebook->GetPage(static_cast<size_t>(l_pageIdx)));
		if (!l_page) return;
		if (!l_page->isConnected()) l_page->connectHub(l_page->getAddress(), l_page->getNick(), l_page->getPassword());
		l_refresh();
	});

	l_dlg.ShowModal();
	saveConfig();
}

void wxMiniMainFrame::onPickTorrent(wxCommandEvent& /*p_event*/)
{
	wxFileDialog l_dlg(this, "Open .torrent", wxEmptyString, wxEmptyString,
		"Torrent files (*.torrent)|*.torrent|All files (*.*)|*.*",
		wxFD_OPEN | wxFD_FILE_MUST_EXIST);
	if (l_dlg.ShowModal() != wxID_OK) return;
	m_pMagnet->SetValue(l_dlg.GetPath());
}

void wxMiniMainFrame::onAddMagnet(wxCommandEvent& /*p_event*/)
{
	const std::string l_magnet = g_toUtf8(m_pMagnet->GetValue());
	if (l_magnet.empty()) { SetStatusText("Magnet/torrent path is empty."); return; }
#ifdef FLYLINKDC_WITH_LIBTORRENT
	if (!m_pSession) { SetStatusText("libtorrent session is not available."); return; }
	try {
		lt::add_torrent_params l_params;
		if (l_magnet.rfind("magnet:?", 0) == 0) l_params = lt::parse_magnet_uri(l_magnet);
		else l_params.ti = std::make_shared<lt::torrent_info>(l_magnet);
		l_params.save_path = g_toUtf8(m_pSavePath ? m_pSavePath->GetValue() : wxString("."));
		if (l_params.save_path.empty()) l_params.save_path = ".";
		(void)m_pSession->add_torrent(l_params);
		SetStatusText("Torrent/magnet added.");
	} catch (const std::exception& p_e) {
		SetStatusText(wxString::Format("Add torrent error: %s", p_e.what()));
	}
#else
	(void)l_magnet;
	SetStatusText("Built without libtorrent.");
#endif
}

void wxMiniMainFrame::pollTorrentAlerts()
{
#ifdef FLYLINKDC_WITH_LIBTORRENT
	if (!m_pSession) return;
	std::vector<lt::alert*> l_alerts;
	m_pSession->pop_alerts(&l_alerts);
	std::vector<lt::torrent_handle> l_torrents = m_pSession->get_torrents();
	wxString l_status;
	for (const auto& l_h : l_torrents)
	{
		if (!l_h.is_valid()) continue;
		const auto l_s = l_h.status();
		l_status += wxString::Format("%s | %.1f%% | down %.1f kB/s | up %.1f kB/s | peers %d\n",
			g_fromUtf8(l_s.name),
			static_cast<double>(l_s.progress_ppm) / 10000.0,
			l_s.download_payload_rate / 1024.0,
			l_s.upload_payload_rate / 1024.0,
			l_s.num_peers);
	}
	if (m_pTorrentStatus)
	{
		const wxString l_cur = m_pTorrentStatus->GetValue();
		if (l_cur != l_status)
			m_pTorrentStatus->ChangeValue(l_status);
	}
#else
	(void)this;
#endif
}
