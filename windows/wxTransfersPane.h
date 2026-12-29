#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <vector>
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/DownloadManagerListener.h"
#include "../client/UploadManagerListener.h"
#endif

class wxTransfersPane : public wxPanel
#ifdef FLYLINKDC_WITH_CORE
	, private DownloadManagerListener
	, private UploadManagerListener
#endif
{
	public:
		explicit wxTransfersPane(wxWindow* p_parent);
		~wxTransfersPane() override;

	private:
		struct Row
		{
			wxString m_user;
			wxString m_hub;
			wxString m_status;
			wxString m_speed;
			wxString m_size;
			wxString m_path;
		};

		void refreshList();
#ifdef FLYLINKDC_WITH_CORE
		static Row makeRow(const TransferData& p_data);
		void on(DownloadManagerListener::Tick, const DownloadArray&) noexcept override;
		void on(UploadManagerListener::Tick, const UploadArray&) noexcept override;
#endif

		wxListCtrl* m_pList = nullptr;
		wxStaticText* m_pSummary = nullptr;
		std::vector<Row> m_downloadRows;
		std::vector<Row> m_uploadRows;
};
