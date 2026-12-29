#include <cstdint>
#include <exception>
#include "wxFinishedFrame.h"
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/Text.h"
#include "../client/Util.h"
#endif

wxFinishedFrame::wxFinishedFrame(wxWindow* p_parent, bool p_isUploads)
	: wxPanel(p_parent, wxID_ANY), m_isUploads(p_isUploads)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* l_pButtons = new wxBoxSizer(wxHORIZONTAL);
	l_pButtons->Add(new wxStaticText(this, wxID_ANY, "Filter:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_pFilter = new wxTextCtrl(this, wxID_ANY);
	l_pButtons->Add(m_pFilter, 1, wxEXPAND | wxRIGHT, 8);
	wxButton* l_pRemove = new wxButton(this, wxID_ANY, "Remove");
	wxButton* l_pClear = new wxButton(this, wxID_ANY, "Clear list");
	l_pButtons->Add(l_pRemove, 0, wxRIGHT, 6);
	l_pButtons->Add(l_pClear, 0);
	l_pSizer->Add(l_pButtons, 0, wxEXPAND | wxALL, 6);

	m_pList = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	m_pList->InsertColumn(0, "Time", wxLIST_FORMAT_LEFT, 150);
	m_pList->InsertColumn(1, "File", wxLIST_FORMAT_LEFT, 320);
	m_pList->InsertColumn(2, "Path/User", wxLIST_FORMAT_LEFT, 280);
	m_pList->InsertColumn(3, "Size", wxLIST_FORMAT_RIGHT, 90);
	m_pList->InsertColumn(4, "Speed", wxLIST_FORMAT_RIGHT, 100);
	l_pSizer->Add(m_pList, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);

	m_pSummary = new wxStaticText(this, wxID_ANY, m_isUploads ? "Finished uploads: 0" : "Finished downloads: 0");
	l_pSizer->Add(m_pSummary, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	SetSizer(l_pSizer);

	m_pFilter->Bind(wxEVT_TEXT, &wxFinishedFrame::onFilterText, this);
	l_pRemove->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { removeSelected(); });
	l_pClear->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { removeAll(); });

#ifdef FLYLINKDC_WITH_CORE
	FinishedManager::getInstance()->addListener(this);
	reload();
#else
	m_pSummary->SetLabel(m_isUploads ? "Finished uploads require core build (FLYLINKDC_WITH_CORE)"
		: "Finished downloads require core build (FLYLINKDC_WITH_CORE)");
#endif
}

wxFinishedFrame::~wxFinishedFrame()
{
#ifdef FLYLINKDC_WITH_CORE
	FinishedManager::getInstance()->removeListener(this);
#endif
}

#ifdef FLYLINKDC_WITH_CORE
namespace {
wxString itemText(const FinishedItemPtr& p_item, int p_col)
{
	return wxString::FromUTF8(Text::fromT(p_item->getText(p_col)).c_str());
}
} // namespace

void wxFinishedFrame::reload()
{
	std::vector<Row> l_rows;
	const auto& l_list = FinishedManager::lockList(getType());
	l_rows.reserve(l_list.size());
	for (const auto& l_item : l_list)
	{
		if (!l_item)
			continue;
		Row l_row;
		l_row.m_time = itemText(l_item, FinishedItem::COLUMN_DONE);
		l_row.m_file = itemText(l_item, FinishedItem::COLUMN_FILE);
		l_row.m_pathUser = m_isUploads
			? itemText(l_item, FinishedItem::COLUMN_NICK) + " (" + itemText(l_item, FinishedItem::COLUMN_HUB) + ")"
			: itemText(l_item, FinishedItem::COLUMN_PATH);
		l_row.m_size = itemText(l_item, FinishedItem::COLUMN_SIZE);
		l_row.m_speed = itemText(l_item, FinishedItem::COLUMN_SPEED);
		l_row.m_item = l_item;
		l_rows.push_back(std::move(l_row));
	}
	FinishedManager::unlockList(getType());
	m_rows = std::move(l_rows);
	rebuildList();
}
#endif

void wxFinishedFrame::rebuildList()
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
			wxString l_haystack = l_row.m_file + " " + l_row.m_pathUser + " " + l_row.m_size;
			l_haystack.MakeLower();
			if (!l_haystack.Contains(l_filter))
				continue;
		}
		long i = m_pList->InsertItem(l_idx++, l_row.m_time);
		m_pList->SetItem(i, 1, l_row.m_file);
		m_pList->SetItem(i, 2, l_row.m_pathUser);
		m_pList->SetItem(i, 3, l_row.m_size);
		m_pList->SetItem(i, 4, l_row.m_speed);
	}
	m_pList->Thaw();
	m_pSummary->SetLabel(wxString::Format("%s: %d item(s)",
		m_isUploads ? "Finished uploads" : "Finished downloads", (int)m_rows.size()));
#else
	m_pList->DeleteAllItems();
#endif
}

int wxFinishedFrame::selectedRow() const
{
	return m_pList ? (int)m_pList->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED) : -1;
}

void wxFinishedFrame::removeSelected()
{
#ifndef FLYLINKDC_WITH_CORE
	wxMessageBox("Finished list requires core build (FLYLINKDC_WITH_CORE)", "Finished", wxOK | wxICON_INFORMATION, this);
#else
	const int l_sel = selectedRow();
	if (l_sel < 0)
		return;
	wxString l_filter = m_pFilter ? m_pFilter->GetValue().Trim(true).Trim(false) : wxString();
	l_filter.MakeLower();
	int l_visible = 0;
	for (size_t i = 0; i < m_rows.size(); ++i)
	{
		const auto& l_row = m_rows[i];
		if (!l_filter.empty())
		{
			wxString l_haystack = l_row.m_file + " " + l_row.m_pathUser + " " + l_row.m_size;
			l_haystack.MakeLower();
			if (!l_haystack.Contains(l_filter))
				continue;
		}
		if (l_visible++ == l_sel)
		{
			FinishedManager::removeItem(l_row.m_item, getType());
			m_rows.erase(m_rows.begin() + i);
			rebuildList();
			return;
		}
	}
#endif
}

void wxFinishedFrame::removeAll()
{
#ifndef FLYLINKDC_WITH_CORE
	wxMessageBox("Finished list requires core build (FLYLINKDC_WITH_CORE)", "Finished", wxOK | wxICON_INFORMATION, this);
#else
	if (m_rows.empty())
		return;
	if (wxMessageBox("Clear the finished list?", "Finished", wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION, this) != wxYES)
		return;
	FinishedManager::removeAll(getType());
	m_rows.clear();
	rebuildList();
#endif
}

void wxFinishedFrame::onFilterText(wxCommandEvent& /*p_event*/)
{
	rebuildList();
}

#ifdef FLYLINKDC_WITH_CORE
void wxFinishedFrame::scheduleReload()
{
	if (m_pendingReload.exchange(true))
		return;
	CallAfter([this]()
	{
		m_pendingReload.store(false);
		reload();
	});
}

void wxFinishedFrame::on(AddedDl, const FinishedItemPtr&, bool) noexcept
{
	if (!m_isUploads) scheduleReload();
}
void wxFinishedFrame::on(AddedUl, const FinishedItemPtr&, bool) noexcept
{
	if (m_isUploads) scheduleReload();
}
void wxFinishedFrame::on(RemovedDl, const FinishedItemPtr&) noexcept
{
	if (!m_isUploads) scheduleReload();
}
void wxFinishedFrame::on(RemovedUl, const FinishedItemPtr&) noexcept
{
	if (m_isUploads) scheduleReload();
}
void wxFinishedFrame::on(UpdateStatus) noexcept
{
	scheduleReload();
}
#endif
