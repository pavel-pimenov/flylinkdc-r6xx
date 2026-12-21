#pragma once

#include <wx/wx.h>

class wxTransfersPane : public wxPanel
{
	public:
		explicit wxTransfersPane(wxWindow* p_parent);

	private:
		class wxListCtrl* m_pList = nullptr;
};
