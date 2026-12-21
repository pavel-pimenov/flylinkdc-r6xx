#pragma once

#include <wx/wx.h>

class wxMainFrame;

class wxFlylinkApp : public wxApp
{
	public:
		bool OnInit() override;
		int OnExit() override;

	private:
		wxMainFrame* m_pMainFrame = nullptr;
};
