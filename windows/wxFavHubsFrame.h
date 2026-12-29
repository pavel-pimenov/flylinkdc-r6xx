#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/FavoriteManagerListener.h"
#endif
#include <vector>

class wxFavHubsFrame : public wxPanel
#ifdef FLYLINKDC_WITH_CORE
	, private FavoriteManagerListener
#endif
{
	public:
		explicit wxFavHubsFrame(wxWindow* p_parent);
		~wxFavHubsFrame() override;

	private:
		struct HubRow
		{
			wxString m_name;
			wxString m_description;
			wxString m_server;
			wxString m_nick;
			bool m_autoConnect = false;
		};

		void reload();
		int selectedRow() const;
		void connectSelected();
		void editSelected(bool p_new);
		void removeSelected();
		void openHubTab(const wxString& p_address);

#ifdef FLYLINKDC_WITH_CORE
		void on(FavoriteAdded, const FavoriteHubEntry*) noexcept override;
		void on(FavoriteRemoved, const FavoriteHubEntry*) noexcept override;
#endif

		wxListCtrl* m_pList = nullptr;
		wxStaticText* m_pStatus = nullptr;
		std::vector<HubRow> m_rows;
};
