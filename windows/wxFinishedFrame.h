#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <atomic>
#include <vector>
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/FinishedManagerListener.h"
#include "../client/FinishedManager.h"
#endif

class wxFinishedFrame : public wxPanel
#ifdef FLYLINKDC_WITH_CORE
	, private FinishedManagerListener
#endif
{
	public:
		explicit wxFinishedFrame(wxWindow* p_parent, bool p_isUploads);
		~wxFinishedFrame() override;

	private:
		struct Row
		{
			wxString m_time;
			wxString m_file;
			wxString m_pathUser;
			wxString m_size;
			wxString m_speed;
#ifdef FLYLINKDC_WITH_CORE
			FinishedItemPtr m_item;
#endif
		};

		void reload();
		void rebuildList();
		int selectedRow() const;
		void removeSelected();
		void removeAll();
		void onFilterText(wxCommandEvent& p_event);

#ifdef FLYLINKDC_WITH_CORE
		void scheduleReload();
		FinishedManager::eType getType() const { return m_isUploads ? FinishedManager::e_Upload : FinishedManager::e_Download; }
		void on(AddedDl, const FinishedItemPtr&, bool) noexcept override;
		void on(AddedUl, const FinishedItemPtr&, bool) noexcept override;
		void on(RemovedDl, const FinishedItemPtr&) noexcept override;
		void on(RemovedUl, const FinishedItemPtr&) noexcept override;
		void on(UpdateStatus) noexcept override;
#endif

		bool m_isUploads = false;
		wxTextCtrl* m_pFilter = nullptr;
		wxListCtrl* m_pList = nullptr;
		wxStaticText* m_pSummary = nullptr;
		std::vector<Row> m_rows;
#ifdef FLYLINKDC_WITH_CORE
		std::atomic<bool> m_pendingReload{ false };
#endif
};
