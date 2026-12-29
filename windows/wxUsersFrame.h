#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <atomic>
#include <vector>
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/FavoriteManagerListener.h"
#include "../client/User.h"
#endif

class wxUsersFrame : public wxPanel
#ifdef FLYLINKDC_WITH_CORE
	, private FavoriteManagerListener
#endif
{
	public:
		explicit wxUsersFrame(wxWindow* p_parent);
		~wxUsersFrame() override;

	private:
		struct Row
		{
			wxString m_nick;
			wxString m_hub;
			wxString m_description;
			bool m_grantSlot = false;
#ifdef FLYLINKDC_WITH_CORE
			UserPtr m_user;
#endif
		};

		void reload();
		void rebuildList();
		int selectedRow() const;
		const Row* selectedSnapshot() const;
		void toggleGrantSlot();
		void removeSelected();
		void onFilterText(wxCommandEvent& p_event);

#ifdef FLYLINKDC_WITH_CORE
		void scheduleReload();
		void on(UserAdded, const FavoriteUser&) noexcept override;
		void on(UserRemoved, const FavoriteUser&) noexcept override;
#endif

		wxTextCtrl* m_pFilter = nullptr;
		wxListCtrl* m_pList = nullptr;
		wxStaticText* m_pSummary = nullptr;
		std::vector<Row> m_rows;
#ifdef FLYLINKDC_WITH_CORE
		std::atomic<bool> m_pendingReload{ false };
#endif
};
