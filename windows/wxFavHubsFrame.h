#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>

class wxFavHubsFrame : public wxPanel
{
	public:
		explicit wxFavHubsFrame(wxWindow* p_parent);

	private:
		wxListCtrl* m_pList = nullptr;
};
