#include "wxFlylinkApp.h"
#include "wxMainFrame.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include "../client/DCPlusPlus.h"
#include <cstring>

wxIMPLEMENT_APP_NO_MAIN(wxFlylinkApp);

static void guiInit(void*) {}
static void progress(void*, const tstring&) {}

int APIENTRY WinMain(HINSTANCE p_hInstance, HINSTANCE p_hPrevInstance, char* p_lpCmdLine, int p_nCmdShow)
{
	wxDISABLE_DEBUG_SUPPORT();
	const char* l_cmd = p_lpCmdLine ? p_lpCmdLine : "";
	const bool l_initCore = (std::strstr(l_cmd, "--init-core") != nullptr);
	if (l_initCore)
	{
		try
		{
			::startup(progress, nullptr, guiInit, nullptr);
		}
		catch (...)
		{
		}
	}

	const int l_rc = wxEntry(p_hInstance, p_hPrevInstance, p_lpCmdLine, p_nCmdShow);

	if (l_initCore)
	{
		try
		{
			::preparingCoreToShutdown();
			::shutdown(guiInit, nullptr);
		}
		catch (...)
		{
		}
	}
	return l_rc;
}

bool wxFlylinkApp::OnInit()
{
	if (!wxApp::OnInit())
		return false;

	m_pMainFrame = new wxMainFrame(wxString("FlylinkDC++ r6xx [wxWidgets + core link]"));
	m_pMainFrame->Show(true);
	return true;
}

int wxFlylinkApp::OnExit()
{
	return wxApp::OnExit();
}
