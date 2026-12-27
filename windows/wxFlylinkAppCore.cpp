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
	return wxEntry(p_hInstance, p_hPrevInstance, p_lpCmdLine, p_nCmdShow);
}

bool wxFlylinkApp::OnInit()
{
	if (!wxApp::OnInit())
		return false;
	try
	{
		::startup(progress, nullptr, guiInit, nullptr);
	}
	catch (...)
	{
	}
	m_pMainFrame = new wxMainFrame(wxString("FlylinkDC++ r6xx [wx mini]"));
	m_pMainFrame->Show(true);
	return true;
}

int wxFlylinkApp::OnExit()
{
	try
	{
		::preparingCoreToShutdown();
		::shutdown(guiInit, nullptr);
	}
	catch (...)
	{
	}
	return wxApp::OnExit();
}
