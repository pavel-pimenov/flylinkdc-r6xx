#include <cstdint>
#include <exception>
#include "wxQueueFrame.h"
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/QueueManager.h"
#include "../client/QueueItem.h"
#include "../client/Util.h"
#endif

namespace {

wxString priorityLabel(int p_priority)
{
	switch (p_priority)
	{
#ifdef FLYLINKDC_WITH_CORE
		case QueueItem::PAUSED: return "Paused";
		case QueueItem::LOWEST: return "Lowest";
		case QueueItem::LOW: return "Low";
		case QueueItem::NORMAL: return "Normal";
		case QueueItem::HIGH: return "High";
		case QueueItem::HIGHEST: return "Highest";
#endif
		default: return "Default";
	}
}

} // namespace

wxQueueFrame::wxQueueFrame(wxWindow* p_parent)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* l_pButtons = new wxBoxSizer(wxHORIZONTAL);
	wxButton* l_pRemove = new wxButton(this, wxID_ANY, "Remove");
	wxButton* l_pRemoveAll = new wxButton(this, wxID_ANY, "Remove all");
	wxButton* l_pPause = new wxButton(this, wxID_ANY, "Pause");
	wxButton* l_pResume = new wxButton(this, wxID_ANY, "Resume");
	wxButton* l_pAutoPriority = new wxButton(this, wxID_ANY, "Auto priority");
	l_pButtons->Add(l_pRemove, 0, wxRIGHT, 6);
	l_pButtons->Add(l_pRemoveAll, 0, wxRIGHT, 6);
	l_pButtons->Add(l_pPause, 0, wxRIGHT, 6);
	l_pButtons->Add(l_pResume, 0, wxRIGHT, 6);
	l_pButtons->Add(l_pAutoPriority, 0);
	l_pSizer->Add(l_pButtons, 0, wxALL, 6);

	wxBoxSizer* l_pTop = new wxBoxSizer(wxHORIZONTAL);
	l_pTop->Add(new wxStaticText(this, wxID_ANY, "Filter:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_pFilter = new wxTextCtrl(this, wxID_ANY);
	l_pTop->Add(m_pFilter, 1, wxEXPAND | wxRIGHT, 8);
	m_pShowFinished = new wxCheckBox(this, wxID_ANY, "Show finished");
	l_pTop->Add(m_pShowFinished, 0, wxALIGN_CENTER_VERTICAL);
	l_pSizer->Add(l_pTop, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);

	m_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pList->InsertColumn(0, "Filename", wxLIST_FORMAT_LEFT, 340);
	m_pList->InsertColumn(1, "Path", wxLIST_FORMAT_LEFT, 260);
	m_pList->InsertColumn(2, "Size", wxLIST_FORMAT_RIGHT, 90);
	m_pList->InsertColumn(3, "Priority", wxLIST_FORMAT_LEFT, 90);
	m_pList->InsertColumn(4, "Users", wxLIST_FORMAT_RIGHT, 70);
	m_pList->InsertColumn(5, "Status", wxLIST_FORMAT_LEFT, 170);
	m_pList->InsertColumn(6, "TTH", wxLIST_FORMAT_LEFT, 240);
	l_pSizer->Add(m_pList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);

	m_pSummary = new wxStaticText(this, wxID_ANY, "Queue: 0 items");
	l_pSizer->Add(m_pSummary, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);

	l_pRemove->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { removeSelected(); });
	l_pRemoveAll->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { removeAll(); });
	l_pPause->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
#ifdef FLYLINKDC_WITH_CORE
		setSelectedPriority(QueueItem::PAUSED);
#endif
	});
	l_pResume->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
#ifdef FLYLINKDC_WITH_CORE
		setSelectedPriority(QueueItem::NORMAL);
#endif
	});
	l_pAutoPriority->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { toggleAutoPriority(); });
	m_pFilter->Bind(wxEVT_TEXT, &wxQueueFrame::onFilterText, this);
	m_pShowFinished->Bind(wxEVT_CHECKBOX, &wxQueueFrame::onShowFinished, this);
	m_pList->Bind(wxEVT_LIST_ITEM_ACTIVATED, [this](wxListEvent&) { toggleAutoPriority(); });

#ifdef FLYLINKDC_WITH_CORE
	QueueManager::getInstance()->addListener(this);
	reload();
#else
	m_pSummary->SetLabel("Queue requires core build (FLYLINKDC_WITH_CORE)");
#endif
}

wxQueueFrame::~wxQueueFrame()
{
#ifdef FLYLINKDC_WITH_CORE
	QueueManager::getInstance()->removeListener(this);
#endif
}

#ifdef FLYLINKDC_WITH_CORE
void wxQueueFrame::reload()
{
	const wxString l_oldSelection = selectedTarget();
	std::vector<Row> l_rows;
	{
		QueueManager::LockFileQueueShared l_lock;
		const auto& l_queue = l_lock.getQueueL();
		l_rows.reserve(l_queue.size());
		for (const auto& l_pair : l_queue)
		{
			const auto& l_qi = l_pair.second;
			if (!l_qi)
				continue;
			Row l_row;
			l_row.m_target = wxString::FromUTF8(l_qi->getTarget().c_str());
			l_row.m_size = l_qi->getSize();
			l_row.m_downloaded = (int64_t)l_qi->getDownloadedBytes();
			l_row.m_priorityValue = (int)l_qi->getPriority();
			l_row.m_priority = priorityLabel(l_row.m_priorityValue);
			l_row.m_sources = l_qi->getSourcesCount();
			UserList l_online;
			l_qi->getOnlineUsers(l_online);
			l_row.m_onlineSources = l_online.size();
			l_row.m_running = l_qi->isRunning();
			l_row.m_finished = l_qi->isFinished();
			l_row.m_autoPriority = l_qi->getAutoPriority();
			l_row.m_tth = wxString::FromUTF8(l_qi->getTTH().toBase32().c_str());
			l_rows.push_back(std::move(l_row));
		}
	}
	m_rows = std::move(l_rows);
	rebuildList();
	updateSummary();
	restoreSelection(l_oldSelection);
}
#endif

void wxQueueFrame::rebuildList()
{
#ifdef FLYLINKDC_WITH_CORE
	wxString l_filter = m_pFilter ? m_pFilter->GetValue().Trim(true).Trim(false) : wxString();
	l_filter.MakeLower();
	const bool l_showFinished = m_pShowFinished && m_pShowFinished->GetValue();

	m_pList->Freeze();
	m_pList->DeleteAllItems();
	long l_idx = 0;
	for (const auto& l_row : m_rows)
	{
		if (l_row.m_finished && !l_showFinished)
			continue;
		if (!l_filter.empty())
		{
			wxString l_name = l_row.m_target;
			l_name.MakeLower();
			if (!l_name.Contains(l_filter))
				continue;
		}

		const wxString l_path = wxString::FromUTF8(Util::getFilePath(Text::fromT(l_row.m_target.ToStdWstring())).c_str());
		const wxString l_name = wxString::FromUTF8(Util::getFileName(Text::fromT(l_row.m_target.ToStdWstring())).c_str());
		wxString l_status;
		if (l_row.m_finished)
			l_status = "Finished";
		else if (l_row.m_priorityValue == QueueItem::PAUSED)
			l_status = "Paused";
		else if (l_row.m_running)
		{
			const int l_percent = l_row.m_size > 0
				? (int)((l_row.m_downloaded * 100) / l_row.m_size) : 0;
			l_status = wxString::Format("%d%% (%s)", l_percent,
				wxString::FromUTF8(Util::formatBytes(l_row.m_downloaded).c_str()));
		}
		else
			l_status = "Waiting";

		long i = m_pList->InsertItem(l_idx++, l_name);
		m_pList->SetItem(i, 1, l_path);
		m_pList->SetItem(i, 2, wxString::FromUTF8(Util::formatBytes(l_row.m_size).c_str()));
		m_pList->SetItem(i, 3, l_row.m_priority + (l_row.m_autoPriority ? " (auto)" : ""));
		m_pList->SetItem(i, 4, wxString::Format("%zu/%zu", l_row.m_onlineSources, l_row.m_sources));
		m_pList->SetItem(i, 5, l_status);
		m_pList->SetItem(i, 6, l_row.m_tth);
	}
	m_pList->Thaw();
#else
	m_pList->DeleteAllItems();
#endif
}

void wxQueueFrame::updateSummary()
{
#ifdef FLYLINKDC_WITH_CORE
	int64_t l_total = 0;
	size_t l_running = 0;
	size_t l_finished = 0;
	for (const auto& l_row : m_rows)
	{
		l_total += l_row.m_size;
		if (l_row.m_running) ++l_running;
		if (l_row.m_finished) ++l_finished;
	}
	m_pSummary->SetLabel(wxString::Format("Queue: %d items, %s total (%zu running, %zu finished)",
		(int)m_rows.size(), wxString::FromUTF8(Util::formatBytes(l_total).c_str()), l_running, l_finished));
#endif
}

int wxQueueFrame::selectedRow() const
{
	return m_pList ? (int)m_pList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED) : -1;
}

wxString wxQueueFrame::selectedTarget() const
{
	const int l_sel = selectedRow();
	if (l_sel < 0 || (size_t)l_sel >= m_rows.size())
		return wxEmptyString;
	const wxString l_filter = m_pFilter ? m_pFilter->GetValue().Trim(true).Trim(false) : wxString();
	const bool l_showFinished = m_pShowFinished && m_pShowFinished->GetValue();
	long l_idx = 0;
	for (const auto& l_row : m_rows)
	{
		if (l_row.m_finished && !l_showFinished)
			continue;
		if (!l_filter.empty())
		{
			wxString l_name = l_row.m_target;
			l_name.MakeLower();
			wxString l_lower = l_filter;
			l_lower.MakeLower();
			if (!l_name.Contains(l_lower))
				continue;
		}
		if (l_idx++ == l_sel)
			return l_row.m_target;
	}
	return wxEmptyString;
}

void wxQueueFrame::restoreSelection(const wxString& p_target)
{
#ifdef FLYLINKDC_WITH_CORE
	if (p_target.empty())
		return;
	for (long i = 0; i < m_pList->GetItemCount(); ++i)
	{
		for (const auto& l_row : m_rows)
		{
			if (l_row.m_target == p_target)
			{
				const wxString l_path = wxString::FromUTF8(Util::getFilePath(Text::fromT(l_row.m_target.ToStdWstring())).c_str());
				const wxString l_name = wxString::FromUTF8(Util::getFileName(Text::fromT(l_row.m_target.ToStdWstring())).c_str());
				if (m_pList->GetItemText(i) == l_name && m_pList->GetItemText(i, 1) == l_path)
				{
					m_pList->SetItemState(i, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
					return;
				}
			}
		}
	}
#else
	(void)p_target;
#endif
}

void wxQueueFrame::removeSelected()
{
#ifndef FLYLINKDC_WITH_CORE
	wxMessageBox("Queue requires core build (FLYLINKDC_WITH_CORE)", "Download Queue", wxOK | wxICON_INFORMATION, this);
#else
	const wxString l_target = selectedTarget();
	if (l_target.empty())
		return;
	if (wxMessageBox("Remove from queue?\n" + l_target, "Download Queue", wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION, this) != wxYES)
		return;
	try
	{
		QueueManager::getInstance()->removeTarget(Text::fromT(l_target.ToStdWstring()), false);
		reload();
	}
	catch (const std::exception& e)
	{
		wxMessageBox("Failed to remove queue item: " + wxString::FromUTF8(e.what()), "Download Queue", wxOK | wxICON_ERROR, this);
	}
#endif
}

void wxQueueFrame::removeAll()
{
#ifndef FLYLINKDC_WITH_CORE
	wxMessageBox("Queue requires core build (FLYLINKDC_WITH_CORE)", "Download Queue", wxOK | wxICON_INFORMATION, this);
#else
	if (m_rows.empty())
		return;
	if (wxMessageBox("Remove all items from the download queue?", "Download Queue", wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION, this) != wxYES)
		return;
	try
	{
		QueueManager::getInstance()->removeAll();
		reload();
	}
	catch (const std::exception& e)
	{
		wxMessageBox("Failed to clear queue: " + wxString::FromUTF8(e.what()), "Download Queue", wxOK | wxICON_ERROR, this);
	}
#endif
}

void wxQueueFrame::setSelectedPriority(int p_priority)
{
#ifndef FLYLINKDC_WITH_CORE
	wxMessageBox("Queue requires core build (FLYLINKDC_WITH_CORE)", "Download Queue", wxOK | wxICON_INFORMATION, this);
#else
	const wxString l_target = selectedTarget();
	if (l_target.empty())
		return;
	try
	{
		QueueManager::getInstance()->setPriority(Text::fromT(l_target.ToStdWstring()), (QueueItem::Priority)p_priority);
		reload();
	}
	catch (const std::exception& e)
	{
		wxMessageBox("Failed to change priority: " + wxString::FromUTF8(e.what()), "Download Queue", wxOK | wxICON_ERROR, this);
	}
#endif
}

void wxQueueFrame::toggleAutoPriority()
{
#ifndef FLYLINKDC_WITH_CORE
	wxMessageBox("Queue requires core build (FLYLINKDC_WITH_CORE)", "Download Queue", wxOK | wxICON_INFORMATION, this);
#else
	const wxString l_target = selectedTarget();
	if (l_target.empty())
		return;
	bool l_enabled = false;
	{
		QueueManager::LockFileQueueShared l_lock;
		if (auto l_qi = QueueManager::FileQueue::find_target(Text::fromT(l_target.ToStdWstring())))
			l_enabled = !l_qi->getAutoPriority();
	}
	try
	{
		QueueManager::getInstance()->setAutoPriority(Text::fromT(l_target.ToStdWstring()), l_enabled);
		reload();
	}
	catch (const std::exception& e)
	{
		wxMessageBox("Failed to change auto priority: " + wxString::FromUTF8(e.what()), "Download Queue", wxOK | wxICON_ERROR, this);
	}
#endif
}

void wxQueueFrame::onFilterText(wxCommandEvent& /*p_event*/)
{
	rebuildList();
}

void wxQueueFrame::onShowFinished(wxCommandEvent& /*p_event*/)
{
	rebuildList();
}

#ifdef FLYLINKDC_WITH_CORE
void wxQueueFrame::scheduleReload()
{
	if (m_pendingReload.exchange(true))
		return;
	CallAfter([this]()
	{
		m_pendingReload.store(false);
		reload();
	});
}

void wxQueueFrame::on(Added, const QueueItemPtr&) noexcept { scheduleReload(); }
void wxQueueFrame::on(AddedArray, const std::vector<QueueItemPtr>&) noexcept { scheduleReload(); }
void wxQueueFrame::on(Removed, const QueueItemPtr&) noexcept { scheduleReload(); }
void wxQueueFrame::on(RemovedArray, const std::vector<string>&) noexcept { scheduleReload(); }
void wxQueueFrame::on(Finished, const QueueItemPtr&, const string&, const DownloadPtr&) noexcept { scheduleReload(); }
void wxQueueFrame::on(StatusUpdated, const QueueItemPtr&) noexcept { scheduleReload(); }
void wxQueueFrame::on(Tick, const QueueItemList&) noexcept { scheduleReload(); }
#endif
