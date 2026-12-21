#pragma once
#include <wx/wx.h>
#include <wx/gauge.h>
class wxHashProgressFrame : public wxPanel {
public:
	explicit wxHashProgressFrame(wxWindow* p_parent);
private:
	wxGauge* m_pFileGauge = nullptr;
	wxGauge* m_pTotalGauge = nullptr;
	wxStaticText* m_pStatus = nullptr;
	wxStaticText* m_pFile = nullptr;
	wxStaticText* m_pSpeed = nullptr;
	wxTimer m_timer;
	void onTimer(wxTimerEvent& p_event);
	wxDECLARE_EVENT_TABLE();
};
