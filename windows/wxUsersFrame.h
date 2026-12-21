#pragma once
#include <wx/wx.h>
#include <wx/listctrl.h>

class wxUsersFrame : public wxPanel
{
	public:
		explicit wxUsersFrame(wxWindow* p_parent);
	private:
		wxListCtrl* m_pList = nullptr;
};
