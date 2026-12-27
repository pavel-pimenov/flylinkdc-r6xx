#include "../client/stdinc.h"
class SimpleXML;
class SettingsManager;

int g_RAM_WorkingSetSize = 0;
int g_RAM_PeakWorkingSetSize = 0;
bool g_is_auto_open_queue = false;
bool g_DisableTestPort = false;
SettingsManager* g_settings = nullptr;

class ToolbarManager {
public:
	static void load(SimpleXML& p_xml);
	static void save(SimpleXML& p_xml);
	static void shutdown();
};

void ToolbarManager::load(SimpleXML& /*p_xml*/) {}
void ToolbarManager::save(SimpleXML& /*p_xml*/) {}
void ToolbarManager::shutdown() {}
