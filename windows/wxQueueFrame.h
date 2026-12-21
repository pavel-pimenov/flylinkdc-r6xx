#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>

class wxQueueFrame : public wxPanel
{
	public:
		explicit wxQueueFrame(wxWindow* p_parent);

	private:
		wxListCtrl* m_pList = nullptr;
		wxStaticText* m_pSummary = nullptr;
};
