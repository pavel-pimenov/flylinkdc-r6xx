#pragma once
#include <wx/wx.h>
class wxTextFrame : public wxPanel {
public:
	wxTextFrame(wxWindow* p_parent, const wxString& p_title, const wxString& p_initialText, bool p_editable);
};
