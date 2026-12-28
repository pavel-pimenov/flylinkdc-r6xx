#include <wx/wx.h>

class wxFlylinkMacSmokeApp : public wxApp
{
	public:
		bool OnInit() override;
};

class wxFlylinkMacSmokeFrame : public wxFrame
{
	public:
		explicit wxFlylinkMacSmokeFrame(const wxString& p_title);

	private:
		void onAbout(wxCommandEvent& p_event);
		void onExit(wxCommandEvent& p_event);
};

wxIMPLEMENT_APP(wxFlylinkMacSmokeApp);

bool wxFlylinkMacSmokeApp::OnInit()
{
	if (!wxApp::OnInit())
		return false;

	auto* l_pFrame = new wxFlylinkMacSmokeFrame("FlylinkDC++ r6xx [wxWidgets macOS smoke]");
	l_pFrame->Show(true);
	return true;
}

wxFlylinkMacSmokeFrame::wxFlylinkMacSmokeFrame(const wxString& p_title)
	: wxFrame(nullptr, wxID_ANY, p_title, wxDefaultPosition, wxSize(900, 600))
{
	auto* l_pMenuFile = new wxMenu();
	l_pMenuFile->Append(wxID_EXIT, "Exit\tCtrl-Q");

	auto* l_pMenuHelp = new wxMenu();
	l_pMenuHelp->Append(wxID_ABOUT, "About");

	auto* l_pMenuBar = new wxMenuBar();
	l_pMenuBar->Append(l_pMenuFile, "&File");
	l_pMenuBar->Append(l_pMenuHelp, "&Help");
	SetMenuBar(l_pMenuBar);
	CreateStatusBar();
	SetStatusText("wxWidgets macOS smoke build (FlylinkDC++ wxWidget branch)");

	Bind(wxEVT_MENU, &wxFlylinkMacSmokeFrame::onAbout, this, wxID_ABOUT);
	Bind(wxEVT_MENU, &wxFlylinkMacSmokeFrame::onExit, this, wxID_EXIT);
}

void wxFlylinkMacSmokeFrame::onAbout(wxCommandEvent& /*p_event*/)
{
	wxMessageBox(
		"FlylinkDC++ wxWidgets macOS smoke build.\n\n"
		"This confirms the wxWidgets toolchain works on macOS (arm64).\n"
		"Full FlylinkDC client UI port is still Windows-dependent.",
		"About FlylinkDC++ wx smoke",
		wxOK | wxICON_INFORMATION,
		this);
}

void wxFlylinkMacSmokeFrame::onExit(wxCommandEvent& /*p_event*/)
{
	Close(true);
}
