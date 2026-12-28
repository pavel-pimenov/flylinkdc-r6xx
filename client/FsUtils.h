
#pragma once

#ifndef FS_UTILS_H
#define FS_UTILS_H

#include <unordered_map>
#include "CFlyThread.h"

namespace FsUtils
{

//#define FS_UTILS_UNICODE

#ifdef FS_UTILS_UNICODE
#define FsUtils_LPCtSTR LPCWSTR
#define FsUtils_str std::wstring
#define FsUtils_slen wcslen
#define FsUtils_sncmp wcsncmp
#define FsUtils_schr wcschr
#define FsUtils_L(a) L##a
#define FsUtils_CHAR WCHAR
#define FsUtils_GetVolumeInformation GetVolumeInformationW
#define FsUtils_CreateFile CreateFileW
#else
#define FsUtils_LPCtSTR LPCSTR
#define FsUtils_str std::string
#define FsUtils_slen strlen
#define FsUtils_sncmp strncmp
#define FsUtils_schr strchr
#define FsUtils_L(a) a
#define FsUtils_CHAR CHAR
#define FsUtils_GetVolumeInformation GetVolumeInformationA
#define FsUtils_CreateFile CreateFileA
#endif

#ifdef _WIN32
class CFsTypeDetector
{
	public:
		explicit CFsTypeDetector(HWND hWnd = NULL):
			m_hWnd(hWnd)
		{
		}
		
		bool IsStreamSupported(FsUtils_LPCtSTR pwcFileName);
		LRESULT OnDeviceChange(LPARAM lParam, WPARAM wParam);
		void SetNotifyWnd(HWND hWnd)
		{
			m_hWnd = hWnd;
		}
		
		// Follow function work only since Vista.
		// Can implement it dynamically, if needed
		// bool IsStreamSupported(HANDLE hFile);
		
	private:
		struct VOL_STRUCT
		{
			bool bSupportStream;
			HDEVNOTIFY hNotify;
			explicit VOL_STRUCT(bool p_SupportStream = false): bSupportStream(p_SupportStream), hNotify(nullptr)
			{
			}
		};
		
		typedef std::unordered_map<FsUtils_str, VOL_STRUCT> tCACHE;
		
		// the cache is used from the thread of the hashing and from the thread of
		// the window: it must be protected by the lock
		FastCriticalSection m_cs;
		tCACHE m_cache;
		HWND m_hWnd;
};
#else
class CFsTypeDetector
{
	public:
		explicit CFsTypeDetector(HWND hWnd = nullptr): m_hWnd(hWnd) {}
		bool IsStreamSupported(FsUtils_LPCtSTR /*pwcFileName*/) { return false; }
		LRESULT OnDeviceChange(LPARAM /*lParam*/, WPARAM /*wParam*/) { return 0; }
		void SetNotifyWnd(HWND hWnd) { m_hWnd = hWnd; }
	private:
		HWND m_hWnd = nullptr;
};
#endif
#endif

} // FsUtils