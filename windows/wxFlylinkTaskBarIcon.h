#pragma once
#include <wx/wx.h>
#include <wx/taskbar.h>

class wxMainFrame;

class wxFlylinkTaskBarIcon : public wxTaskBarIcon
{
	public:
		explicit wxFlylinkTaskBarIcon(wxMainFrame* p_pFrame);

	protected:
		wxMenu* CreatePopupMenu() override;

	private:
		void onRestore(wxCommandEvent& p_event);
		void onExit(wxCommandEvent& p_event);
		void onLeftDClick(wxTaskBarIconEvent& p_event);

		wxMainFrame* m_pFrame = nullptr;
		wxDECLARE_EVENT_TABLE();
};
