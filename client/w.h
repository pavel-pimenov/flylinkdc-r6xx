/*
 * Copyright (C) 2001-2017 Jacek Sieka, arnetheduck on gmail point com
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */

#pragma once

#ifndef DCPLUSPLUS_DCPP_W_H_
#define DCPLUSPLUS_DCPP_W_H_

#include "w_flylinkdc.h"

#ifdef _WIN32

#ifndef STRICT
#define STRICT 1
#endif


#define _ATL_NO_OPENGL
#define _ATL_NO_COM
#define _ATL_NO_OLD_NAMES
#define _ATL_NO_COM_SUPPORT
#define _ATL_NO_PERF_SUPPORT
#define _ATL_NO_SERVICE
#define _ATL_NO_DOCHOSTUIHANDLER

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX 1
#endif

#include <windows.h>

// http://msdn.microsoft.com/en-us/library/windows/desktop/ms644930(v=vs.85).aspx
// WM_USER through 0x7FFF
// Integer messages for use by private window classes.
// WM_APP through 0xBFFF
// Messages available for use by applications.

#define WM_SPEAKER (WM_APP + 500)
// #define WM_SPEAKER_UPDATE_USER (WM_USER + 1)
// #define WM_SPEAKER_CONNECTED (WM_USER + 2)
// #define WM_SPEAKER_DISCONNECTED (WM_USER + 3)
// #define WM_SPEAKER_CHEATING_USER  (WM_USER + 4) - ������. ������ ����
// #define WM_SPEAKER_USER_REPORT  (WM_USER + 5)

#define WM_SPEAKER_MERGE_FLY_SERVER  (WM_USER + 6)
// #define WM_SPEAKER_FIRST_USER_JOIN (WM_USER + 7)
#define WM_SPEAKER_AUTO_CONNECT  (WM_USER + 8)

#ifndef FLYLINKDC_ADD_CHAT_LINE_USE_WIN_MESSAGES_Q
#define WM_SPEAKER_ADD_CHAT_LINE  (WM_USER + x)
#endif

//#define WM_SPEAKER_BEGIN   WM_SPEAKER_CHEATING_USER
//#define WM_SPEAKER_END     WM_SPEAKER_USER_REPORT

class CFlyTickDelta
{
	private:
		DWORD& m_tc;
	public:
		explicit CFlyTickDelta(DWORD& p_tc): m_tc(p_tc)
		{
			m_tc = GetTickCount();
		}
		~CFlyTickDelta()
		{
			m_tc = GetTickCount() - m_tc;
		}
};

template <class T> class CFlySafeGuard
{
		T& m_counter;
	public:
		explicit CFlySafeGuard(T& p_counter) : m_counter(p_counter)
		{
			++m_counter;
		}
		~CFlySafeGuard()
		{
			--m_counter;
		}
};

template <class T> bool safe_post_message(HWND p_wnd, int p_x, T* p_ptr)
{
	if (::PostMessage(p_wnd, WM_SPEAKER, WPARAM(p_x), LPARAM(p_ptr)) == FALSE)
	{
		delete p_ptr;
		// TODO - LOG dcassert(0);
		//dcdebug("safe_post_message error %d\n", GetLastError());
		return false;
	}
	return true;
}

inline int WINAPI MessageBox(HWND hWnd, LPCWSTR lpText, LPCWSTR lpCaption, LPCWSTR /*lpQuestion*/, UINT uType, UINT& /*bCheck*/)
{
	return ::MessageBox(hWnd, lpText, lpCaption, uType);
}

#else // !_WIN32 — POSIX compatibility layer for the shared core

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cerrno>
#include <cwctype>
#include <strings.h>
#include <thread>

using ::towlower;
#define _strnicmp strncasecmp
#define _stricmp strcasecmp
#define _wcsicmp wcscasecmp
#define _wcsnicmp wcsncasecmp

#define THREAD_PRIORITY_IDLE (-15)
#define THREAD_PRIORITY_BELOW_NORMAL (-1)
#define THREAD_PRIORITY_NORMAL 0
#define THREAD_PRIORITY_ABOVE_NORMAL 1

inline long InterlockedExchange(volatile long* p_target, long p_value)
{
	return __atomic_exchange_n(p_target, p_value, __ATOMIC_SEQ_CST);
}

#define WINAPI
#define CALLBACK
#define PASCAL
#define __fastcall
#define __stdcall
#define _TRUNCATE ((size_t)-1)
#define _snprintf_s(buf, count, trunc, ...) snprintf((buf), (count), __VA_ARGS__)
#define _snwprintf_s(buf, count, trunc, ...) swprintf((buf), (count), __VA_ARGS__)
#ifndef _snprintf
#define _snprintf snprintf
#endif
#ifndef _snwprintf
#define _snwprintf swprintf
#endif
#ifndef _sntprintf
#ifdef UNICODE
#define _sntprintf swprintf
#else
#define _sntprintf snprintf
#endif
#endif
#ifndef sscanf_s
#define sscanf_s sscanf
#endif
#ifndef _atoi64
#define _atoi64(x) strtoll((x), nullptr, 10)
#endif
#ifndef sprintf_s
#define sprintf_s(buf, size, ...) snprintf((buf), (size), __VA_ARGS__)
#endif
#ifndef RGB
#define RGB(r,g,b) ((uint32_t)(((uint8_t)(r)) | (((uint32_t)(uint8_t)(g)) << 8) | (((uint32_t)(uint8_t)(b)) << 16)))
#endif
#if !defined(_WIN32) && !defined(Sleep)
#include <time.h>
inline void Sleep(uint32_t p_ms) { struct timespec l_ts; l_ts.tv_sec = (time_t)(p_ms / 1000); l_ts.tv_nsec = (long)((p_ms % 1000) * 1000000L); nanosleep(&l_ts, nullptr); }
#endif
#ifndef lstrcmpi
#define lstrcmpi wcscasecmp
#endif
#ifndef lstrcmp
#define lstrcmp wcscmp
#endif
#ifndef lstrcmpiA
#define lstrcmpiA strcasecmp
#endif
#ifndef lstrcmpA
#define lstrcmpA strcmp
#endif
#ifndef _totlower
#define _totlower towlower
#endif
#ifndef byte
typedef unsigned char byte;
#endif

using BYTE = uint8_t;
using WORD = uint16_t;
using DWORD = uint32_t;
using DWORD64 = uint64_t;
using UINT = unsigned int;
using UINT32 = uint32_t;
using BOOL = int;
using LONG = int32_t;
using ULONG = uint32_t;
using ULONGLONG = uint64_t;
using LONGLONG = int64_t;
using LPVOID = void*;
using LPCVOID = const void*;
using HWND = void*;
using HINSTANCE = void*;
using HMODULE = void*;
using HANDLE = void*;
using WPARAM = uintptr_t;
using LPARAM = intptr_t;
using LRESULT = intptr_t;
using UINT_PTR = uintptr_t;
using COLORREF = DWORD;
using LPWSTR = wchar_t*;
using LPCWSTR = const wchar_t*;
using LPSTR = char*;
using LPCSTR = const char*;
using TCHAR = wchar_t;
using LPTSTR = wchar_t*;
using LPCTSTR = const wchar_t*;

struct NUMBERFMT
{
	UINT NumDigits;
	UINT LeadingZero;
	UINT Grouping;
	LPTSTR lpDecimalSep;
	LPTSTR lpThousandSep;
	UINT NegativeOrder;
};

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#ifndef INFINITE
#define INFINITE 0xFFFFFFFFu
#endif
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#endif
#define WAIT_TIMEOUT 258
#define WAIT_OBJECT_0 0
#define MB_TOPMOST 0x00040000
#define _UI32_MAX UINT32_MAX
#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
#define FILE_ATTRIBUTE_DIRECTORY 0x10
typedef struct _FILETIME
{
	DWORD LowDateTime;
	DWORD HighDateTime;
} FILETIME;
typedef struct _WIN32_FIND_DATA
{
	DWORD dwFileAttributes;
} WIN32_FIND_DATA;
inline DWORD GetCurrentThreadId()
{
	return static_cast<DWORD>(std::hash<std::thread::id>()(std::this_thread::get_id()));
}
#ifndef _T
#define _T(x) L##x
#endif
#ifndef _countof
#define _countof(a) (sizeof(a) / sizeof((a)[0]))
#endif

#define WM_USER 0x0400
#define WM_APP 0x8000
#define WM_SPEAKER (WM_APP + 500)
#define WM_SPEAKER_MERGE_FLY_SERVER (WM_USER + 6)
#define WM_SPEAKER_AUTO_CONNECT (WM_USER + 8)
#define MB_OK 0
#define MB_ICONERROR 0x10
#define MB_ICONWARNING 0x30

inline DWORD GetTickCount()
{
	using namespace std::chrono;
	return static_cast<DWORD>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

inline int GetLastError()
{
	return errno;
}

inline void ZeroMemory(void* p_dst, size_t p_len)
{
	__builtin_memset(p_dst, 0, p_len);
}

class CFlyTickDelta
{
	private:
		DWORD& m_tc;
	public:
		explicit CFlyTickDelta(DWORD& p_tc): m_tc(p_tc)
		{
			m_tc = GetTickCount();
		}
		~CFlyTickDelta()
		{
			m_tc = GetTickCount() - m_tc;
		}
};

template <class T> class CFlySafeGuard
{
		T& m_counter;
	public:
		explicit CFlySafeGuard(T& p_counter) : m_counter(p_counter)
		{
			++m_counter;
		}
		~CFlySafeGuard()
		{
			--m_counter;
		}
};

template <class T> bool safe_post_message(HWND, int, T* p_ptr)
{
	delete p_ptr;
	return false;
}

inline int MessageBox(HWND, LPCWSTR, LPCWSTR, LPCWSTR, UINT, UINT&)
{
	return 0;
}

#endif // _WIN32

#endif /* W_H_ */
