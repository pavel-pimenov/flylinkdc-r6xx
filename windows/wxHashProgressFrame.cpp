#include <cstdint>
#include <exception>
#include "wxHashProgressFrame.h"
enum { ID_HASH_TIMER = wxID_HIGHEST + 700 };
wxBEGIN_EVENT_TABLE(wxHashProgressFrame, wxPanel)
	EVT_TIMER(ID_HASH_TIMER, wxHashProgressFrame::onTimer)
wxEND_EVENT_TABLE()

wxHashProgressFrame::wxHashProgressFrame(wxWindow* p_parent)
	: wxPanel(p_parent, wxID_ANY), m_timer(this, ID_HASH_TIMER)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "Hash progress (stub - core not wired)"), 0, wxALL, 8);
	m_pFile = new wxStaticText(this, wxID_ANY, "Current file: -");
	m_pStatus = new wxStaticText(this, wxID_ANY, "Idle");
	m_pSpeed = new wxStaticText(this, wxID_ANY, "Speed: 0 B/s");
	l_pSizer->Add(m_pFile, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	l_pSizer->Add(m_pStatus, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	l_pSizer->Add(m_pSpeed, 0, wxLEFT | wxRIGHT | wxBOTTOM, 8);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "File:"), 0, wxLEFT | wxRIGHT, 8);
	m_pFileGauge = new wxGauge(this, wxID_ANY, 100);
	l_pSizer->Add(m_pFileGauge, 0, wxEXPAND | wxALL, 8);
	l_pSizer->Add(new wxStaticText(this, wxID_ANY, "Total:"), 0, wxLEFT | wxRIGHT, 8);
	m_pTotalGauge = new wxGauge(this, wxID_ANY, 100);
	l_pSizer->Add(m_pTotalGauge, 0, wxEXPAND | wxALL, 8);
	wxBoxSizer* l_pBtns = new wxBoxSizer(wxHORIZONTAL);
	l_pBtns->Add(new wxButton(this, wxID_ANY, "Pause"), 0, wxRIGHT, 6);
	l_pBtns->Add(new wxButton(this, wxID_ANY, "Run in background"), 0);
	l_pSizer->Add(l_pBtns, 0, wxALL, 8);
	l_pSizer->AddStretchSpacer(1);
	SetSizer(l_pSizer);
}

void wxHashProgressFrame::onTimer(wxTimerEvent& /*p_event*/) {}
