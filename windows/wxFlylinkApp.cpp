#include "wxFlylinkApp.h"
#include "wxMainFrame.h"

#ifdef _WIN32
#include <windows.h>
wxIMPLEMENT_APP_NO_MAIN(wxFlylinkApp);

int APIENTRY WinMain(HINSTANCE p_hInstance, HINSTANCE p_hPrevInstance, char* p_lpCmdLine, int p_nCmdShow)
{
	wxDISABLE_DEBUG_SUPPORT();
	return wxEntry(p_hInstance, p_hPrevInstance, p_lpCmdLine, p_nCmdShow);
}
#else
wxIMPLEMENT_APP(wxFlylinkApp);
#endif

bool wxFlylinkApp::OnInit()
{
	if (!wxApp::OnInit())
		return false;

	m_pMainFrame = new wxMainFrame(wxString("FlylinkDC++ r6xx [wxWidgets migration]"));
	m_pMainFrame->Show(true);
	return true;
}

int wxFlylinkApp::OnExit()
{
	return wxApp::OnExit();
}
