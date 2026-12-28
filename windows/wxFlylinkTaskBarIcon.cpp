#include <cstdint>
#include <exception>
#include "wxFlylinkTaskBarIcon.h"
#include "wxMainFrame.h"
#include <wx/artprov.h>

enum { ID_TRAY_RESTORE = wxID_HIGHEST + 600, ID_TRAY_EXIT };

wxBEGIN_EVENT_TABLE(wxFlylinkTaskBarIcon, wxTaskBarIcon)
	EVT_MENU(ID_TRAY_RESTORE, wxFlylinkTaskBarIcon::onRestore)
	EVT_MENU(ID_TRAY_EXIT, wxFlylinkTaskBarIcon::onExit)
	EVT_TASKBAR_LEFT_DCLICK(wxFlylinkTaskBarIcon::onLeftDClick)
wxEND_EVENT_TABLE()

wxFlylinkTaskBarIcon::wxFlylinkTaskBarIcon(wxMainFrame* p_pFrame)
	: m_pFrame(p_pFrame)
{
}

wxMenu* wxFlylinkTaskBarIcon::CreatePopupMenu()
{
	wxMenu* l_pMenu = new wxMenu();
	l_pMenu->Append(ID_TRAY_RESTORE, "Restore");
	l_pMenu->AppendSeparator();
	l_pMenu->Append(ID_TRAY_EXIT, "Exit");
	return l_pMenu;
}

void wxFlylinkTaskBarIcon::onRestore(wxCommandEvent& /*p_event*/)
{
	if (!m_pFrame) return;
	m_pFrame->Show();
	m_pFrame->Iconize(false);
	m_pFrame->Raise();
}

void wxFlylinkTaskBarIcon::onExit(wxCommandEvent& /*p_event*/)
{
	if (m_pFrame) m_pFrame->Close(true);
}

void wxFlylinkTaskBarIcon::onLeftDClick(wxTaskBarIconEvent& /*p_event*/)
{
	if (!m_pFrame) return;
	if (m_pFrame->IsShown()) { m_pFrame->Hide(); }
	else { m_pFrame->Show(); m_pFrame->Iconize(false); m_pFrame->Raise(); }
}
