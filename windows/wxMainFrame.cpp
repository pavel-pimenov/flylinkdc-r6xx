#include <cstdint>
#include <exception>
#include "wxMainFrame.h"
#include "wxFavHubsFrame.h"
#include "wxSearchFrame.h"
#include "wxHubFrame.h"
#include "wxQueueFrame.h"
#include "wxTransfersPane.h"
#include "wxUsersFrame.h"
#include "wxFinishedFrame.h"
#include "wxADLSearchFrame.h"
#include "wxTextFrame.h"
#include "wxSettingsDialog.h"
#include "wxPublicHubsFrame.h"
#include "wxWaitingUsersFrame.h"
#include "wxFlylinkTaskBarIcon.h"
#include "wxHashProgressFrame.h"
#include "wxCDMDebugFrame.h"

#ifdef FLYLINKDC_WITH_CORE
#include "../client/stdinc.h"
#include "../client/version.h"
#include "../client/Util.h"
#endif
#include <wx/textdlg.h>
#include <wx/splitter.h>
#include <wx/artprov.h>
#include <wx/notebook.h>
#include <wx/aboutdlg.h>

enum
{
	ID_QUICK_CONNECT = wxID_HIGHEST + 1,
	ID_OPEN_SETTINGS,
	ID_OPEN_FAV_HUBS,
	ID_OPEN_PUBLIC_HUBS,
	ID_OPEN_WAITING_USERS,
	ID_OPEN_HASH_PROGRESS,
	ID_OPEN_CDM_DEBUG,
	ID_OPEN_SEARCH,
	ID_OPEN_QUEUE,
	ID_OPEN_FINISHED,
	ID_OPEN_USERS,
	ID_OPEN_STATS,
	ID_OPEN_ADL,
	ID_OPEN_NOTEPAD,
	ID_TOGGLE_LOG,
	ID_TOGGLE_TRANSFERS,
	ID_REFRESH_SHARE,
	ID_QUICK_SEARCH,
	ID_TIMER_UI
};

wxBEGIN_EVENT_TABLE(wxMainFrame, wxFrame)
	EVT_MENU(wxID_EXIT, wxMainFrame::onExit)
	EVT_MENU(wxID_ABOUT, wxMainFrame::onAbout)
	EVT_MENU(ID_QUICK_CONNECT, wxMainFrame::onQuickConnect)
	EVT_MENU(ID_OPEN_SETTINGS, wxMainFrame::onOpenSettings)
	EVT_MENU(ID_OPEN_FAV_HUBS, wxMainFrame::onOpenFavoriteHubs)
	EVT_MENU(ID_OPEN_PUBLIC_HUBS, wxMainFrame::onOpenPublicHubs)
	EVT_MENU(ID_OPEN_WAITING_USERS, wxMainFrame::onOpenWaitingUsers)
	EVT_MENU(ID_OPEN_HASH_PROGRESS, wxMainFrame::onOpenHashProgress)
	EVT_MENU(ID_OPEN_CDM_DEBUG, wxMainFrame::onOpenCDMDebug)
	EVT_MENU(ID_OPEN_SEARCH, wxMainFrame::onOpenSearch)
	EVT_MENU(ID_OPEN_QUEUE, wxMainFrame::onOpenQueue)
	EVT_MENU(ID_OPEN_FINISHED, wxMainFrame::onOpenFinished)
	EVT_MENU(ID_OPEN_USERS, wxMainFrame::onOpenUsers)
	EVT_MENU(ID_OPEN_STATS, wxMainFrame::onOpenStats)
	EVT_MENU(ID_OPEN_ADL, wxMainFrame::onOpenADL)
	EVT_MENU(ID_OPEN_NOTEPAD, wxMainFrame::onOpenNotepad)
	EVT_MENU(ID_TOGGLE_LOG, wxMainFrame::onToggleLog)
	EVT_MENU(ID_TOGGLE_TRANSFERS, wxMainFrame::onToggleTransfers)
	EVT_MENU(ID_REFRESH_SHARE, wxMainFrame::onRefreshShare)
	EVT_TIMER(ID_TIMER_UI, wxMainFrame::onUiTimer)
	EVT_AUINOTEBOOK_PAGE_CLOSE(wxID_ANY, wxMainFrame::onCloseTab)
wxEND_EVENT_TABLE()

wxMainFrame::wxMainFrame(const wxString& p_title)
	: wxFrame(nullptr, wxID_ANY, p_title, wxDefaultPosition, wxSize(1280, 800))
{
	m_aui.SetManagedWindow(this);
	createMenus();
	createToolBar();
	createMainArea();
	createStatus();
	m_uiTimer.SetOwner(this, ID_TIMER_UI);
	m_uiTimer.Start(1000);

	m_pTray = new wxFlylinkTaskBarIcon(this);
	wxIcon l_icon(wxArtProvider::GetIcon(wxART_INFORMATION, wxART_FRAME_ICON));
	if (l_icon.IsOk())
		m_pTray->SetIcon(l_icon, "FlylinkDC++ (wxWidgets)");

	m_aui.Update();
}

wxMainFrame::~wxMainFrame()
{
	m_uiTimer.Stop();
	if (m_pTray)
	{
		m_pTray->RemoveIcon();
		delete m_pTray;
		m_pTray = nullptr;
	}
	m_aui.UnInit();
}

void wxMainFrame::createMenus()
{
	wxMenu* l_pFile = new wxMenu();
	l_pFile->Append(ID_QUICK_CONNECT, "Quick Connect...\tCtrl+Q");
	l_pFile->Append(ID_REFRESH_SHARE, "Refresh file list\tCtrl+E");
	l_pFile->Append(ID_OPEN_SETTINGS, "Settings...\tCtrl+P");
	l_pFile->AppendSeparator();
	l_pFile->Append(wxID_EXIT, "Exit\tAlt+F4");

	wxMenu* l_pView = new wxMenu();
	l_pView->Append(ID_OPEN_FAV_HUBS, "Favorite Hubs\tCtrl+H");
	l_pView->Append(ID_OPEN_PUBLIC_HUBS, "Public Hubs");
	l_pView->Append(ID_OPEN_WAITING_USERS, "Waiting Users");
	l_pView->Append(ID_OPEN_HASH_PROGRESS, "Indexing progress");
	l_pView->Append(ID_OPEN_CDM_DEBUG, "CDM Debug");
	l_pView->Append(ID_OPEN_USERS, "Favorite Users\tCtrl+U");
	l_pView->Append(ID_OPEN_QUEUE, "Download Queue\tCtrl+D");
	l_pView->Append(ID_OPEN_FINISHED, "Finished Transfers");
	l_pView->Append(ID_OPEN_SEARCH, "Search\tCtrl+S");
	l_pView->Append(ID_OPEN_ADL, "ADL Search");
	l_pView->Append(ID_OPEN_NOTEPAD, "Notepad");
	l_pView->Append(ID_OPEN_STATS, "Network Statistics");
	l_pView->AppendSeparator();
	l_pView->AppendCheckItem(ID_TOGGLE_LOG, "Log pane")->Check(true);
	l_pView->AppendCheckItem(ID_TOGGLE_TRANSFERS, "Transfers pane")->Check(true);

	wxMenu* l_pHelp = new wxMenu();
	l_pHelp->Append(wxID_ABOUT, "About");

	wxMenuBar* l_pBar = new wxMenuBar();
	l_pBar->Append(l_pFile, "&File");
	l_pBar->Append(l_pView, "&View");
	l_pBar->Append(l_pHelp, "&Help");
	SetMenuBar(l_pBar);
}

void wxMainFrame::createToolBar()
{
	wxToolBar* l_pToolBar = CreateToolBar(wxTB_HORIZONTAL | wxTB_FLAT | wxTB_TEXT);
	l_pToolBar->AddTool(ID_QUICK_CONNECT, "Quick Connect", wxArtProvider::GetBitmap(wxART_PLUS, wxART_TOOLBAR));
	l_pToolBar->AddTool(ID_REFRESH_SHARE, "Refresh", wxArtProvider::GetBitmap(wxART_REDO, wxART_TOOLBAR));
	l_pToolBar->AddTool(ID_OPEN_FAV_HUBS, "Fav Hubs", wxArtProvider::GetBitmap(wxART_FOLDER_OPEN, wxART_TOOLBAR));
	l_pToolBar->AddTool(ID_OPEN_USERS, "Users", wxArtProvider::GetBitmap(wxART_HELP_BOOK, wxART_TOOLBAR));
	l_pToolBar->AddTool(ID_OPEN_SEARCH, "Search", wxArtProvider::GetBitmap(wxART_FIND, wxART_TOOLBAR));
	l_pToolBar->AddTool(ID_OPEN_QUEUE, "Queue", wxArtProvider::GetBitmap(wxART_GO_DOWN, wxART_TOOLBAR));
	l_pToolBar->AddSeparator();
	l_pToolBar->AddTool(ID_OPEN_SETTINGS, "Settings", wxArtProvider::GetBitmap(wxART_EXECUTABLE_FILE, wxART_TOOLBAR));
	l_pToolBar->AddTool(wxID_ABOUT, "About", wxArtProvider::GetBitmap(wxART_INFORMATION, wxART_TOOLBAR));
	l_pToolBar->AddSeparator();
	l_pToolBar->AddControl(new wxStaticText(l_pToolBar, wxID_ANY, " Quick search: "));
	m_pQuickSearch = new wxTextCtrl(l_pToolBar, ID_QUICK_SEARCH, "", wxDefaultPosition, wxSize(220, -1), wxTE_PROCESS_ENTER);
	m_pQuickSearch->SetHint("type and press Enter");
	l_pToolBar->AddControl(m_pQuickSearch);
	l_pToolBar->Realize();
}

void wxMainFrame::createStatus()
{
	CreateStatusBar(5);
	const int l_widths[] = { -1, 150, 160, 160, 140 };
	SetStatusWidths(5, l_widths);
	SetStatusText("Ready - wxWidgets migration shell", 0);
	SetStatusText("H:0/0 S:0/0", 1);
	SetStatusText("D: 0 B/s  U: 0 B/s", 2);
	SetStatusText("Slots: 0/0", 3);
	SetStatusText("0 B shared", 4);
}

void wxMainFrame::createMainArea()
{
	m_pNotebook = new wxAuiNotebook(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
		wxAUI_NB_TOP | wxAUI_NB_TAB_SPLIT | wxAUI_NB_TAB_MOVE | wxAUI_NB_CLOSE_ON_ACTIVE_TAB |
		wxAUI_NB_SCROLL_BUTTONS | wxAUI_NB_WINDOWLIST_BUTTON | wxAUI_NB_TAB_EXTERNAL_MOVE);

	wxPanel* l_pStart = new wxPanel(m_pNotebook);
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	wxStaticText* l_pTitle = new wxStaticText(l_pStart, wxID_ANY, "FlylinkDC++ - wxWidgets port");
	wxFont l_font = l_pTitle->GetFont();
	l_font.MakeBold();
	l_font.SetPointSize(l_font.GetPointSize() + 4);
	l_pTitle->SetFont(l_font);
	l_pSizer->Add(l_pTitle, 0, wxALL, 12);

	wxTextCtrl* l_pInfo = new wxTextCtrl(l_pStart, wxID_ANY,
		"Migration status (autonomous session):\n"
		"- [x] wxWidgets static x64 libs built (F:\\src-git\\wxWidgets\\lib\\vc_x64_lib, v143 /MT)\n"
		"- [x] wx scaffold project builds and runs (compiled/FlylinkDC_wx_x64.exe)\n"
		"- [x] AUI main frame shell (menus, toolbar, tabs, log pane, transfers pane, status bar)\n"
		"- [x] Stub windows: Favorite Hubs / Search / Queue / Finished / Users / ADL / Notepad / Stats\n"
		"- [x] Hub tab stub (chat/input/filter/users list) via Quick Connect\n"
		"- [x] Settings dialog with tree + pages (stub)\n"
		"- [ ] Port real MainFrame logic from WTL (windows/MainFrm.*)\n"
		"- [ ] Port Hub/PM/Search/Queue windows to wx\n"
		"- [ ] Port settings dialogs/pages to wx\n"
		"- [ ] Wire full dcpp startup/shutdown and event bridge (needs ABI-compatible build)\n"
		"- [ ] Replace WinMain/MDI flow with wx entry in main project\n",
		wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY | wxTE_RICH2);
	l_pSizer->Add(l_pInfo, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 12);
	l_pStart->SetSizer(l_pSizer);
	m_pNotebook->AddPage(l_pStart, "Start", true);

	m_pLog = new wxTextCtrl(this, wxID_ANY, "Ready.\nCore not wired yet (standalone wx scaffold).\n", wxDefaultPosition, wxSize(-1, 140), wxTE_MULTILINE | wxTE_READONLY);
	m_pTransfers = new wxTransfersPane(this);

	m_aui.AddPane(m_pNotebook, wxAuiPaneInfo().CenterPane().Name("main").CaptionVisible(false));
	m_aui.AddPane(m_pTransfers, wxAuiPaneInfo().Bottom().Caption("Transfers").BestSize(-1, 160).Name("transfers").Show(true));
	m_aui.AddPane(m_pLog, wxAuiPaneInfo().Bottom().Caption("Log").BestSize(-1, 140).Name("log").Show(true).Layer(1));
}

void wxMainFrame::addTextPage(const wxString& p_title, const wxString& p_text)
{
	wxTextCtrl* l_pText = new wxTextCtrl(m_pNotebook, wxID_ANY, p_text, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY);
	m_pNotebook->AddPage(l_pText, p_title, true);
}

void wxMainFrame::activateOrAddPage(wxWindow* p_page, const wxString& p_title, bool p_singleton)
{
	if (p_singleton)
	{
		for (size_t i = 0; i < m_pNotebook->GetPageCount(); ++i)
		{
			if (m_pNotebook->GetPageText(i) == p_title)
			{
				m_pNotebook->SetSelection(i);
				p_page->Destroy();
				return;
			}
		}
	}
	m_pNotebook->AddPage(p_page, p_title, true);
}

void wxMainFrame::onExit(wxCommandEvent& /*p_event*/) { Close(true); }

void wxMainFrame::onAbout(wxCommandEvent& /*p_event*/)
{
	wxAboutDialogInfo l_info;
	l_info.SetName("FlylinkDC++");
	l_info.SetVersion("r6xx (wxWidgets migration)");
	l_info.SetDescription("Incremental migration from WTL/Win32 to wxWidgets.\nStandalone scaffold build; core integration pending.");
	l_info.SetWebSite("https://github.com/pavel-pimenov/flylinkdc-r6xx");
	l_info.AddDeveloper("FlylinkDC++ team / pavel-pimenov");
	wxAboutBox(l_info, this);
}

void wxMainFrame::onQuickConnect(wxCommandEvent& /*p_event*/)
{
	wxTextEntryDialog l_dlg(this, "Hub address:", "Quick Connect", "adc://");
	if (l_dlg.ShowModal() == wxID_OK)
	{
		const wxString l_addr = l_dlg.GetValue();
		if (!l_addr.empty())
		{
			m_pNotebook->AddPage(new wxHubFrame(m_pNotebook, l_addr), l_addr, true);
			if (m_pLog) m_pLog->AppendText("Quick connect requested: " + l_addr + "\n");
			SetStatusText("Hub tab created: " + l_addr, 0);
		}
	}
}

void wxMainFrame::onOpenSettings(wxCommandEvent& /*p_event*/)
{
	wxSettingsDialog l_dlg(this);
	l_dlg.ShowModal();
}

void wxMainFrame::onOpenFavoriteHubs(wxCommandEvent& /*p_event*/) { activateOrAddPage(new wxFavHubsFrame(m_pNotebook), "Favorite Hubs", true); }
void wxMainFrame::onOpenPublicHubs(wxCommandEvent& /*p_event*/) { activateOrAddPage(new wxPublicHubsFrame(m_pNotebook), "Public Hubs", true); }
void wxMainFrame::onOpenWaitingUsers(wxCommandEvent& /*p_event*/) { activateOrAddPage(new wxWaitingUsersFrame(m_pNotebook), "Waiting Users", true); }
void wxMainFrame::onOpenHashProgress(wxCommandEvent& /*p_event*/) { activateOrAddPage(new wxHashProgressFrame(m_pNotebook), "Indexing progress", true); }
void wxMainFrame::onOpenCDMDebug(wxCommandEvent& /*p_event*/) { activateOrAddPage(new wxCDMDebugFrame(m_pNotebook), "CDM Debug", true); }
void wxMainFrame::onOpenSearch(wxCommandEvent& /*p_event*/) { m_pNotebook->AddPage(new wxSearchFrame(m_pNotebook), "Search", true); }
void wxMainFrame::onOpenQueue(wxCommandEvent& /*p_event*/) { activateOrAddPage(new wxQueueFrame(m_pNotebook), "Download Queue", true); }
void wxMainFrame::onOpenFinished(wxCommandEvent& /*p_event*/) { m_pNotebook->AddPage(new wxFinishedFrame(m_pNotebook, false), "Finished Downloads", true); m_pNotebook->AddPage(new wxFinishedFrame(m_pNotebook, true), "Finished Uploads", true); }
void wxMainFrame::onOpenUsers(wxCommandEvent& /*p_event*/) { activateOrAddPage(new wxUsersFrame(m_pNotebook), "Favorite Users", true); }
void wxMainFrame::onOpenStats(wxCommandEvent& /*p_event*/) { activateOrAddPage(new wxTextFrame(m_pNotebook, "Network Statistics", "Network statistics view (to be ported from windows/NetworkStatistics.* / StatsFrame.*)", false), "Network Statistics", true); }
void wxMainFrame::onOpenADL(wxCommandEvent& /*p_event*/) { activateOrAddPage(new wxADLSearchFrame(m_pNotebook), "ADL Search", true); }
void wxMainFrame::onOpenNotepad(wxCommandEvent& /*p_event*/) { activateOrAddPage(new wxTextFrame(m_pNotebook, "Notepad", "", true), "Notepad", true); }

void wxMainFrame::onToggleLog(wxCommandEvent& /*p_event*/)
{
	wxAuiPaneInfo& l_pane = m_aui.GetPane("log");
	if (l_pane.IsOk()) { l_pane.Show(!l_pane.IsShown()); m_aui.Update(); }
}

void wxMainFrame::onToggleTransfers(wxCommandEvent& /*p_event*/)
{
	wxAuiPaneInfo& l_pane = m_aui.GetPane("transfers");
	if (l_pane.IsOk()) { l_pane.Show(!l_pane.IsShown()); m_aui.Update(); }
}

void wxMainFrame::onRefreshShare(wxCommandEvent& /*p_event*/)
{
	if (m_pLog) m_pLog->AppendText("Refresh file list requested (core not wired).\n");
	SetStatusText("Refresh requested", 0);
}

void wxMainFrame::onQuickSearch(wxCommandEvent& /*p_event*/)
{
	if (!m_pQuickSearch) return;
	const wxString l_text = m_pQuickSearch->GetValue();
	if (l_text.empty()) return;
	wxSearchFrame* l_pSearch = new wxSearchFrame(m_pNotebook);
	m_pNotebook->AddPage(l_pSearch, "Search: " + l_text, true);
	if (m_pLog) m_pLog->AppendText("Quick search: " + l_text + " (core not wired)\n");
}

void wxMainFrame::onUiTimer(wxTimerEvent& /*p_event*/)
{
	// Placeholder: real app updates speeds/slots/shared bytes from core.
	static unsigned long l_ticks = 0;
	++l_ticks;
	if ((l_ticks % 5) == 0)
		SetStatusText(wxString::Format("Uptime: %lus (stub)", l_ticks), 0);
}

void wxMainFrame::onCloseTab(wxAuiNotebookEvent& /*p_event*/) { /* allow close */ }
