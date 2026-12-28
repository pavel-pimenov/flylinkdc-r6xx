#include <cstdint>
#include <exception>
#include "wxTextFrame.h"
wxTextFrame::wxTextFrame(wxWindow* p_parent, const wxString& /*p_title*/, const wxString& p_initialText, bool p_editable)
	: wxPanel(p_parent, wxID_ANY)
{
	wxBoxSizer* l_pSizer = new wxBoxSizer(wxVERTICAL);
	long l_style = wxTE_MULTILINE | wxTE_RICH2;
	if (!p_editable) l_style |= wxTE_READONLY;
	wxTextCtrl* l_pText = new wxTextCtrl(this, wxID_ANY, p_initialText, wxDefaultPosition, wxDefaultSize, l_style);
	l_pSizer->Add(l_pText, 1, wxEXPAND | wxALL, 6);
	SetSizer(l_pSizer);
}
