#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <atomic>
#include <cstdint>
#include <vector>
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/QueueManagerListener.h"
#endif

class wxQueueFrame : public wxPanel
#ifdef FLYLINKDC_WITH_CORE
	, private QueueManagerListener
#endif
{
	public:
		explicit wxQueueFrame(wxWindow* p_parent);
		~wxQueueFrame() override;

	private:
		struct Row
		{
			wxString m_target;
			int64_t m_size = 0;
			int64_t m_downloaded = 0;
			wxString m_priority;
			int m_priorityValue = 0;
			size_t m_sources = 0;
			size_t m_onlineSources = 0;
			bool m_running = false;
			bool m_finished = false;
			bool m_autoPriority = false;
			wxString m_tth;
		};

		void reload();
		void rebuildList();
		void updateSummary();
		int selectedRow() const;
		wxString selectedTarget() const;
		void restoreSelection(const wxString& p_target);
		void removeSelected();
		void removeAll();
		void setSelectedPriority(int p_priority);
		void toggleAutoPriority();
		void onFilterText(wxCommandEvent& p_event);
		void onShowFinished(wxCommandEvent& p_event);

#ifdef FLYLINKDC_WITH_CORE
		void scheduleReload();
		void on(Added, const QueueItemPtr&) noexcept override;
		void on(AddedArray, const std::vector<QueueItemPtr>&) noexcept override;
		void on(Removed, const QueueItemPtr&) noexcept override;
		void on(RemovedArray, const std::vector<string>&) noexcept override;
		void on(Finished, const QueueItemPtr&, const string&, const DownloadPtr&) noexcept override;
		void on(StatusUpdated, const QueueItemPtr&) noexcept override;
		void on(Tick, const QueueItemList&) noexcept override;
#endif

		wxTextCtrl* m_pFilter = nullptr;
		wxCheckBox* m_pShowFinished = nullptr;
		wxListCtrl* m_pList = nullptr;
		wxStaticText* m_pSummary = nullptr;
		std::vector<Row> m_rows;
#ifdef FLYLINKDC_WITH_CORE
		std::atomic<bool> m_pendingReload{ false };
#endif
};
