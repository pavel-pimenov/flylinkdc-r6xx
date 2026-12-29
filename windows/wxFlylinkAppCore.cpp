#include "../client/stdinc.h"
#include "wxFlylinkApp.h"
#include "wxMainFrame.h"
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#endif
#include "../client/DCPlusPlus.h"
#include "../client/Util.h"
#include "../client/ThrottleManager.h"
#include "../client/SettingsManager.h"
#include "../client/LogManager.h"
#include "../client/ResourceManager.h"
#include "../client/TimerManager.h"
#include "../client/ClientManager.h"
#include "../client/CompatibilityManager.h"
#include "../client/ConnectivityManager.h"
#include "../client/FlyFeatures/flyServer.h"
#include <cstring>

#ifdef _WIN32
wxIMPLEMENT_APP_NO_MAIN(wxFlylinkApp);

static void guiInit(void*) {}
static void progress(void*, const tstring&) {}

int APIENTRY WinMain(HINSTANCE p_hInstance, HINSTANCE p_hPrevInstance, char* p_lpCmdLine, int p_nCmdShow)
{
	wxDISABLE_DEBUG_SUPPORT();
	return wxEntry(p_hInstance, p_hPrevInstance, p_lpCmdLine, p_nCmdShow);
}
#else
wxIMPLEMENT_APP(wxFlylinkApp);

static void guiInit(void*) {}
static void progress(void*, const tstring&) {}
#endif

bool wxFlylinkApp::OnInit()
{
	if (!wxApp::OnInit())
		return false;
	wxString l_startupError;
	try
	{
		Util::initialize();
		ThrottleManager::newInstance();
		SettingsManager::newInstance();
		SettingsManager::getInstance()->load();
		LogManager::init();
		const bool l_is_create_wide = SettingsManager::LoadLanguage();
		ResourceManager::startup(l_is_create_wide);
		SettingsManager::getInstance()->setDefaults();
		g_fly_server_config.loadConfig();
		TimerManager::newInstance();
		ClientManager::newInstance();
#ifdef _WIN32
		CompatibilityManager::detectUncompatibleSoftware();
#endif
		ThrottleManager::getInstance()->startup();
#ifdef _WIN32
		CompatibilityManager::caclPhysMemoryStat();
#endif
		::startup(progress, nullptr, guiInit, nullptr);
		try { ConnectivityManager::getInstance()->setup_connections(false); }
		catch (const std::exception& e) { LogManager::message(std::string("ConnectivityManager setup failed: ") + e.what()); }
		catch (...) {}
	}
	catch (const std::exception& e)
	{
		l_startupError = wxString::FromUTF8(e.what());
	}
	catch (...)
	{
		l_startupError = "unknown error";
	}
	m_pMainFrame = new wxMainFrame(wxString("FlylinkDC++ r6xx [wx]"));
	m_pMainFrame->Show(true);
	m_pMainFrame->connectAutoFavorites();
	if (!l_startupError.empty())
		wxMessageBox("Core startup failed: " + l_startupError, "FlylinkDC++ wx", wxICON_ERROR | wxOK, m_pMainFrame);
	return true;
}

int wxFlylinkApp::OnExit()
{
	try
	{
		try { ConnectivityManager::getInstance()->setup_connections(false); } catch (...) {}
		::preparingCoreToShutdown();
		::shutdown(guiInit, nullptr);
	}
	catch (...)
	{
	}
	return wxApp::OnExit();
}

