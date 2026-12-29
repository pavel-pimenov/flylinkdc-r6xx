#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <cstdint>
#include <memory>
#include <vector>
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/SearchManagerListener.h"
#include "../client/SearchResult.h"
#include "../client/SearchQueue.h"
#endif

class wxSearchFrame : public wxPanel
#ifdef FLYLINKDC_WITH_CORE
	, private SearchManagerListener
#endif
{
	public:
		explicit wxSearchFrame(wxWindow* p_parent, const wxString& p_initialQuery = wxEmptyString);
		~wxSearchFrame() override;

		void search();

	private:
		void onSearch(wxCommandEvent& p_event);
		void onItemActivated(wxListEvent& p_event);
		void doDownload(long p_index);
#ifdef FLYLINKDC_WITH_CORE
		void addResult(const std::shared_ptr<SearchResult>& p_result);
		void on(SR, const std::unique_ptr<SearchResult>&) noexcept override;
		std::vector<std::shared_ptr<SearchResult>> m_results;
		uint64_t m_token = 0;
#endif

		wxTextCtrl* m_pSearchCtrl = nullptr;
		wxListCtrl* m_pResults = nullptr;
		wxStaticText* m_pStatus = nullptr;

		wxDECLARE_EVENT_TABLE();
};
