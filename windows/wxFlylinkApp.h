#pragma once

#include <wx/wx.h>

class wxMainFrame;

class wxFlylinkApp : public wxApp
{
	public:
		bool OnInit() override;
		int OnExit() override;
		wxMainFrame* getMainFrame() const { return m_pMainFrame; }

	private:
		wxMainFrame* m_pMainFrame = nullptr;
};
