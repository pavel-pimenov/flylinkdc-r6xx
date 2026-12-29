#include <cstdint>
#include <exception>
#include "wxTransfersPane.h"
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/DownloadManager.h"
#include "../client/UploadManager.h"
#include "../client/ClientManager.h"
#include "../client/Text.h"
#include "../client/Util.h"
#endif

wxTransfersPane::wxTransfersPane(wxWindow* p_parent)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pList->InsertColumn(0, "User", wxLIST_FORMAT_LEFT, 160);
	m_pList->InsertColumn(1, "Hub", wxLIST_FORMAT_LEFT, 160);
	m_pList->InsertColumn(2, "Status", wxLIST_FORMAT_LEFT, 240);
	m_pList->InsertColumn(3, "Speed", wxLIST_FORMAT_RIGHT, 90);
	m_pList->InsertColumn(4, "Size", wxLIST_FORMAT_RIGHT, 90);
	m_pList->InsertColumn(5, "Path", wxLIST_FORMAT_LEFT, 360);
	l_pSizer->Add(m_pList, 1, wxEXPAND);
	m_pSummary = new wxStaticText(this, wxID_ANY, "Transfers: 0 downloads, 0 uploads");
	l_pSizer->Add(m_pSummary, 0, wxLEFT | wxRIGHT | wxBOTTOM, 6);
	SetSizer(l_pSizer);

#ifdef FLYLINKDC_WITH_CORE
	DownloadManager::getInstance()->addListener(this);
	UploadManager::getInstance()->addListener(this);
#endif
	refreshList();
}

wxTransfersPane::~wxTransfersPane()
{
#ifdef FLYLINKDC_WITH_CORE
	DownloadManager::getInstance()->removeListener(this);
	UploadManager::getInstance()->removeListener(this);
#endif
}

#ifdef FLYLINKDC_WITH_CORE
wxTransfersPane::Row wxTransfersPane::makeRow(const TransferData& p_data)
{
	Row l_row;
	if (p_data.m_hinted_user.user)
	{
		l_row.m_user = wxString::FromUTF8(p_data.m_hinted_user.user->getLastNick().c_str());
		const auto l_hubs = ClientManager::getHubNames(p_data.m_hinted_user);
		for (const auto& l_hub : l_hubs)
		{
			if (!l_row.m_hub.empty())
				l_row.m_hub += ", ";
			l_row.m_hub += wxString::FromUTF8(l_hub.c_str());
		}
	}
	if (l_row.m_hub.empty())
		l_row.m_hub = wxString::FromUTF8(p_data.m_hinted_user.hint.c_str());
	l_row.m_status = wxString::FromUTF8(Text::fromT(p_data.m_status_string).c_str());
	l_row.m_speed = wxString::FromUTF8(Util::formatBytes(p_data.m_running_average ? p_data.m_running_average : p_data.m_speed).c_str()) + "/s";
	l_row.m_size = wxString::FromUTF8(Util::formatBytes(p_data.m_size).c_str());
	l_row.m_path = wxString::FromUTF8(p_data.m_path.c_str());
	return l_row;
}
#endif

void wxTransfersPane::refreshList()
{
	m_pList->Freeze();
	m_pList->DeleteAllItems();
	long l_idx = 0;
	const auto l_append = [this, &l_idx](const Row& l_row)
	{
		long i = m_pList->InsertItem(l_idx++, l_row.m_user);
		m_pList->SetItem(i, 1, l_row.m_hub);
		m_pList->SetItem(i, 2, l_row.m_status);
		m_pList->SetItem(i, 3, l_row.m_speed);
		m_pList->SetItem(i, 4, l_row.m_size);
		m_pList->SetItem(i, 5, l_row.m_path);
	};
	for (const auto& l_row : m_downloadRows)
		l_append(l_row);
	for (const auto& l_row : m_uploadRows)
		l_append(l_row);
	m_pList->Thaw();

#ifdef FLYLINKDC_WITH_CORE
	m_pSummary->SetLabel(wxString::Format("Transfers: %d downloads, %d uploads (D: %s/s, U: %s/s)",
		(int)m_downloadRows.size(), (int)m_uploadRows.size(),
		wxString::FromUTF8(Util::formatBytes(DownloadManager::getRunningAverage()).c_str()),
		wxString::FromUTF8(Util::formatBytes(UploadManager::getRunningAverage()).c_str())));
#endif
}

#ifdef FLYLINKDC_WITH_CORE
void wxTransfersPane::on(DownloadManagerListener::Tick, const DownloadArray& p_downloads) noexcept
{
	std::vector<Row> l_rows;
	l_rows.reserve(p_downloads.size());
	for (const auto& l_data : p_downloads)
		l_rows.push_back(makeRow(l_data));
	CallAfter([this, l_rows = std::move(l_rows)]()
	{
		m_downloadRows = l_rows;
		refreshList();
	});
}

void wxTransfersPane::on(UploadManagerListener::Tick, const UploadArray& p_uploads) noexcept
{
	std::vector<Row> l_rows;
	l_rows.reserve(p_uploads.size());
	for (const auto& l_data : p_uploads)
		l_rows.push_back(makeRow(l_data));
	CallAfter([this, l_rows = std::move(l_rows)]()
	{
		m_uploadRows = l_rows;
		refreshList();
	});
}
#endif
