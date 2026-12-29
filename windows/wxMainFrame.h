#pragma once

#include <wx/wx.h>
#include <string>
#include <wx/aui/aui.h>
#include <wx/listctrl.h>
#include <wx/timer.h>
#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/HintedUser.h"
#endif

class wxFlylinkTaskBarIcon;

class wxMainFrame : public wxFrame
{
	public:
		explicit wxMainFrame(const wxString& p_title);
		~wxMainFrame() override;

		void logLine(const wxString& p_line);
		void connectAutoFavorites();
#ifdef FLYLINKDC_WITH_CORE
		void showPrivateMessage(const HintedUser& p_user, const wxString& p_nick,
			const wxString& p_text, bool p_thirdPerson);
#endif

	private:
#ifdef FLYLINKDC_WITH_CORE
#if !defined(_WIN32)
		static void onCoreLogMessage(const std::string& p_msg);
#endif
#endif

		void createMenus();
		void createToolBar();
		void createStatus();
		void createMainArea();

		void onExit(wxCommandEvent& p_event);
		void onAbout(wxCommandEvent& p_event);
		void onQuickConnect(wxCommandEvent& p_event);
		void onOpenSettings(wxCommandEvent& p_event);
		void onOpenFavoriteHubs(wxCommandEvent& p_event);
		void onOpenPublicHubs(wxCommandEvent& p_event);
		void onOpenWaitingUsers(wxCommandEvent& p_event);
		void onOpenHashProgress(wxCommandEvent& p_event);
		void onOpenCDMDebug(wxCommandEvent& p_event);
		void onOpenSearch(wxCommandEvent& p_event);
		void onOpenQueue(wxCommandEvent& p_event);
		void onOpenFinished(wxCommandEvent& p_event);
		void onOpenUsers(wxCommandEvent& p_event);
		void onOpenStats(wxCommandEvent& p_event);
		void onOpenADL(wxCommandEvent& p_event);
		void onOpenNotepad(wxCommandEvent& p_event);
		void onToggleLog(wxCommandEvent& p_event);
		void onToggleTransfers(wxCommandEvent& p_event);
		void onRefreshShare(wxCommandEvent& p_event);
		void onQuickSearch(wxCommandEvent& p_event);
		void onUiTimer(wxTimerEvent& p_event);
		void onCloseTab(wxAuiNotebookEvent& p_event);

		void addTextPage(const wxString& p_title, const wxString& p_text);
		void activateOrAddPage(wxWindow* p_page, const wxString& p_title, bool p_singleton = false);

		wxAuiManager m_aui;
		wxAuiNotebook* m_pNotebook = nullptr;
		wxPanel* m_pTransfers = nullptr;
		wxTextCtrl* m_pLog = nullptr;
		wxTextCtrl* m_pQuickSearch = nullptr;
		wxTimer m_uiTimer;
		wxFlylinkTaskBarIcon* m_pTray = nullptr;

		wxDECLARE_EVENT_TABLE();
};
