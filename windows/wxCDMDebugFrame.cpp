#include <cstdint>
#include <exception>
#include "wxCDMDebugFrame.h"
wxCDMDebugFrame::wxCDMDebugFrame(wxWindow* p_parent) : wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	wxBoxSizer* l_pTop = new wxBoxSizer(wxHORIZONTAL);
	l_pTop->Add(new wxCheckBox(this, wxID_ANY, "Show commands"), 0, wxRIGHT, 8);
	l_pTop->Add(new wxCheckBox(this, wxID_ANY, "Show hub messages"), 0, wxRIGHT, 8);
	l_pTop->Add(new wxCheckBox(this, wxID_ANY, "Detection"), 0, wxRIGHT, 8);
	l_pTop->AddStretchSpacer(1);
	l_pTop->Add(new wxButton(this, wxID_ANY, "Clear"), 0);
	l_pSizer->Add(l_pTop, 0, wxEXPAND | wxALL, 6);
	wxTextCtrl* l_pText = new wxTextCtrl(this, wxID_ANY, "CDM Debug (stub - to be ported from windows/CDMDebugFrame.*)\n", wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY | wxTE_RICH2);
	l_pSizer->Add(l_pText, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);
	SetSizer(l_pSizer);
}
