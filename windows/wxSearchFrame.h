#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include "../client/SearchManagerListener.h"
#include "../client/SearchResult.h"
#include "../client/SearchQueue.h"

class wxSearchFrame : public wxPanel, private SearchManagerListener
{
	public:
		explicit wxSearchFrame(wxWindow* p_parent, const wxString& p_initialQuery = wxEmptyString);
		~wxSearchFrame() override;

	private:
		void onSearch(wxCommandEvent& p_event);
		void onItemActivated(wxListEvent& p_event);
		void doDownload(long p_index);
		void addResult(const std::shared_ptr<SearchResult>& p_result);

		void on(SR, const std::unique_ptr<SearchResult>&) noexcept override;

		wxTextCtrl* m_pSearchCtrl = nullptr;
		wxListCtrl* m_pResults = nullptr;
		wxStaticText* m_pStatus = nullptr;
		std::vector<std::shared_ptr<SearchResult>> m_results;
		uint64_t m_token = 0;

		wxDECLARE_EVENT_TABLE();
};
