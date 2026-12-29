#include <cstdint>
#include <exception>
#include "wxSearchFrame.h"
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/ClientManager.h"
#include "../client/QueueManager.h"
#include "../client/SearchManager.h"
#include "../client/Text.h"
#include "../client/Util.h"
#include "../client/SettingsManager.h"
#endif
#include <wx/filename.h>

enum { ID_SEARCH_BTN = wxID_HIGHEST + 400, ID_SEARCH_RESULTS };

wxBEGIN_EVENT_TABLE(wxSearchFrame, wxPanel)
	EVT_BUTTON(ID_SEARCH_BTN, wxSearchFrame::onSearch)
	EVT_TEXT_ENTER(wxID_ANY, wxSearchFrame::onSearch)
	EVT_LIST_ITEM_ACTIVATED(ID_SEARCH_RESULTS, wxSearchFrame::onItemActivated)
wxEND_EVENT_TABLE()

wxSearchFrame::wxSearchFrame(wxWindow* p_parent, const wxString& p_initialQuery)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	wxBoxSizer* l_pTop = new wxBoxSizer(wxHORIZONTAL);
	l_pTop->Add(new wxStaticText(this, wxID_ANY, "Search:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_pSearchCtrl = new wxTextCtrl(this, wxID_ANY, p_initialQuery, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
	l_pTop->Add(m_pSearchCtrl, 2, wxEXPAND | wxRIGHT, 8);
	l_pTop->Add(new wxButton(this, ID_SEARCH_BTN, "Search"), 0, wxRIGHT, 4);
	l_pSizer->Add(l_pTop, 0, wxEXPAND | wxALL, 6);

	m_pResults = new wxListCtrl(this, ID_SEARCH_RESULTS, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pResults->InsertColumn(0, "Filename", wxLIST_FORMAT_LEFT, 320);
	m_pResults->InsertColumn(1, "Size", wxLIST_FORMAT_RIGHT, 90);
	m_pResults->InsertColumn(2, "TTH", wxLIST_FORMAT_LEFT, 260);
	m_pResults->InsertColumn(3, "Hub", wxLIST_FORMAT_LEFT, 180);
	m_pResults->InsertColumn(4, "Slots", wxLIST_FORMAT_LEFT, 70);
	l_pSizer->Add(m_pResults, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);

	m_pStatus = new wxStaticText(this, wxID_ANY, "Ready");
	l_pSizer->Add(m_pStatus, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);

#ifdef FLYLINKDC_WITH_CORE
	SearchManager::getInstance()->addListener(this);
#endif
}

wxSearchFrame::~wxSearchFrame()
{
#ifdef FLYLINKDC_WITH_CORE
	SearchManager::getInstance()->removeListener(this);
#endif
}

void wxSearchFrame::onSearch(wxCommandEvent& /*p_event*/)
{
	search();
}

void wxSearchFrame::search()
{
	const wxString l_q = m_pSearchCtrl ? m_pSearchCtrl->GetValue() : wxString();
	if (l_q.empty()) return;
#ifndef FLYLINKDC_WITH_CORE
	m_pStatus->SetLabel("Search requires core build (FLYLINKDC_WITH_CORE)");
	return;
#else
	m_results.clear();
	m_pResults->DeleteAllItems();
	m_token = (uint64_t)Util::rand() | ((uint64_t)Util::rand() << 16);
	try
	{
		SearchParamOwner l_sp;
		l_sp.m_filter = Text::fromT(l_q.ToStdWstring());
		l_sp.normalize_whitespace();
		l_sp.m_token = static_cast<uint32_t>(m_token & 0xFFFFFFFF);
		l_sp.m_owner = this;
		l_sp.m_file_type = Search::TYPE_ANY;
		l_sp.m_size_mode = Search::SIZE_DONTCARE;
		l_sp.m_size = 0;
		l_sp.m_max_results = 50;
		l_sp.m_is_force_passive_searh = false;
		ClientManager::search(l_sp);
		m_pStatus->SetLabel("Searching...");
	}
	catch (const std::exception& e)
	{
		m_pStatus->SetLabel(wxString::Format("Search error: %s", e.what()));
	}
#endif
}

#ifdef FLYLINKDC_WITH_CORE
void wxSearchFrame::on(SR, const std::unique_ptr<SearchResult>& p_result) noexcept
{
	if (!p_result) return;
	if (m_token != 0 && p_result->getToken() != (uint32_t)(m_token & 0xFFFFFFFF)) return;
	auto l_copy = std::shared_ptr<SearchResult>(new SearchResult(*p_result));
	CallAfter([this, l_copy]() { addResult(l_copy); });
}

void wxSearchFrame::addResult(const std::shared_ptr<SearchResult>& p_result)
{
	if (!p_result) return;
	long i = m_pResults->InsertItem(m_pResults->GetItemCount(), wxString::FromUTF8(p_result->getFileName().c_str()));
	m_pResults->SetItem(i, 1, wxString::FromUTF8(Util::formatBytes(p_result->getSize()).c_str()));
	m_pResults->SetItem(i, 2, wxString::FromUTF8(p_result->getTTH().toBase32().c_str()));
	m_pResults->SetItem(i, 3, wxString::FromUTF8(p_result->getHubUrl().c_str()));
	m_pResults->SetItem(i, 4, wxString::FromUTF8(p_result->getSlotString().c_str()));
	m_results.push_back(std::shared_ptr<SearchResult>(new SearchResult(*p_result)));
	m_pStatus->SetLabel(wxString::Format("%zu results", m_results.size()));
}

#endif

void wxSearchFrame::onItemActivated(wxListEvent& p_event)
{
	doDownload(p_event.GetIndex());
}

void wxSearchFrame::doDownload(long p_index)
{
#ifdef FLYLINKDC_WITH_CORE
	if (p_index < 0 || (size_t)p_index >= m_results.size()) return;
	const auto& sr = m_results[(size_t)p_index];
	try
	{
		string l_target = SETTING(DOWNLOAD_DIRECTORY);
		AppendPathSeparator(l_target);
		l_target += sr->getFileName();
		QueueManager::getInstance()->add(0, l_target, sr->getSize(), sr->getTTH(), sr->getHintedUser(), 0);
		m_pStatus->SetLabel("Queued: " + wxString::FromUTF8(sr->getFileName().c_str()));
	}
	catch (const std::exception& e)
	{
		m_pStatus->SetLabel(wxString::Format("Queue error: %s", e.what()));
	}
#endif
}
