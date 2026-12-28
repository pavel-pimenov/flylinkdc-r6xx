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

#include "stdinc.h"
#ifdef _WIN32
#include <process.h>
#include <tlhelp32.h>
#else
#include <dirent.h>
#include <pthread.h>
#endif

#include "ClientManager.h"
#ifdef _WIN32
#ifndef USE_FLY_CONSOLE_TEST
#include "ResourceManager.h"
#endif
#endif

//#define FLYLINKDC_USE_WIN_THREAD_NAME
#if defined(_WIN32) && defined(FLYLINKDC_USE_WIN_THREAD_NAME)

// (c) chromium\home\chrome-svn\tarball\chromium\src\third_party\webrtc\system_wrappers\source
// set_thread_name_win.h
const DWORD MS_VC_EXCEPTION = 0x406D1388;

#pragma pack(push,8)
typedef struct tagTHREADNAME_INFO
{
	DWORD dwType; // Must be 0x1000.
	LPCSTR szName; // Pointer to name (in user addr space).
	DWORD dwThreadID; // Thread ID (-1=caller thread).
	DWORD dwFlags; // Reserved for future use, must be zero.
} THREADNAME_INFO;
#pragma pack(pop)

static void SetThreadName(DWORD dwThreadID, const char* threadName)
{
	THREADNAME_INFO info;
	info.dwType = 0x1000;
	info.szName = threadName;
	info.dwThreadID = dwThreadID;
	info.dwFlags = 0;
	
	__try
	{
		RaiseException(MS_VC_EXCEPTION, 0, sizeof(info) / sizeof(ULONG_PTR), (ULONG_PTR*)&info);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
	}
}

#endif // FLYLINKDC_USE_WIN_THREAD_NAME
#ifdef _WIN32
void Thread::join(const DWORD dwMilliseconds /*= INFINITE*/)
{
	if (m_threadHandle != INVALID_HANDLE_VALUE)
	{
		WaitForSingleObject(m_threadHandle, dwMilliseconds);
		close_handle();
	}
}
bool Thread::is_active(int p_wait /* = 0 */) const
{
	if (m_threadHandle != INVALID_HANDLE_VALUE &&
	        WaitForSingleObject(m_threadHandle, p_wait) == WAIT_TIMEOUT)
	{
		return true; // Поток еще работает. пропустим...
	}
	else
	{
		return false;
	}
}

unsigned int WINAPI Thread::starter(void* p)
{
	if (Thread* t = reinterpret_cast<Thread*>(p))
	{
		try
		{
			t->run();
		}
		catch (const std::exception&)
		{
			// the exception of the thread must not kill the whole client
			dcdebug("Thread: the unhandled exception of the thread\n");
		}
		catch (...)
		{
			dcdebug("Thread: the unknown exception of the thread\n");
		}
	}
	return 0;
}

void Thread::close_handle()
{
	if (m_threadHandle != INVALID_HANDLE_VALUE)
	{
		HANDLE l_thread = m_threadHandle;
		m_threadHandle = INVALID_HANDLE_VALUE;
		CloseHandle(l_thread);
	}
}
void Thread::setThreadPriority(Priority p)
{
	if (m_threadHandle != INVALID_HANDLE_VALUE)
	{
		const BOOL l_res = ::SetThreadPriority(m_threadHandle, p);
		dcassert(l_res);
		if (!l_res)
		{
#if defined (_CONSOLE)
			dcdebug("Error setThreadPriority = %s", GetLastError());
#else
			dcdebug("Error setThreadPriority = %s", Util::translateError().c_str());
#endif
		}
	}
	else
	{
		dcassert(m_threadHandle != INVALID_HANDLE_VALUE);
	}
}

void Thread::start(unsigned int p_stack_size, const char* p_name /* = nullptr */)
{
	//dcassert(!ClientManager::isBeforeShutdown());
	join();
	//dcassert(!ClientManager::isBeforeShutdown());
	p_stack_size *= 1024;
	//dcassert(!ClientManager::isBeforeShutdown());
	HANDLE h = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, p_stack_size, &starter, this, 0, nullptr));
	if (h == nullptr || h == INVALID_HANDLE_VALUE)
	{
		h = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, p_stack_size ? p_stack_size / 2 : 64 * 1024, &starter, this, 0, nullptr));
		if (h == nullptr || h == INVALID_HANDLE_VALUE)
		{
			const auto l_last_error = GetLastError();
#ifdef USE_FLY_CONSOLE_TEST
			throw ThreadException("UNABLE_TO_CREATE_THREAD");
#else                   // TODO - отметить маркером для передачи на флай сервер факта падения. ошибка странная и плохая.
			const string l_error = "Error create thread: " + Util::toString(errno) +
			                       " GetLastError() = " + Util::toString(l_last_error) +
			                       " Send screenshot of the error to developers: ppa74@ya.ru";
			// https://www.crash-server.com/DumpGroup.aspx?ClientID=guest&Login=Guest&DumpGroupID=97752
#ifdef _DEBUG
			MessageBox(NULL, Text::toT(l_error).c_str(), getFlylinkDCAppCaptionWithVersionT().c_str(), MB_OK | MB_ICONERROR | MB_TOPMOST);
#endif
			throw ThreadException(l_error);
#endif
		}
	}
	// the handle must be saved in both cases: when the first attempt fails and
	// the second one succeeds, the handle of the thread was lost - the thread
	// was never joined and its handle was leaked
	m_threadHandle = h;
#ifdef FLYLINKDC_USE_WIN_THREAD_NAME
	if (p_name)
	{
		//SetThreadName(-1, p_name);
	}
	// TODO - SetThreadName http://msdn.microsoft.com/en-us/library/xcb2z8hs.aspx
#endif
}

int Thread::getThreadsCount()
{
	int l_count = 0;
	const DWORD l_currentProcessId = GetCurrentProcessId();
	const HANDLE l_h = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	if (l_h != INVALID_HANDLE_VALUE)
	{
		THREADENTRY32 l_te;
		l_te.dwSize = sizeof(l_te);
		if (Thread32First(l_h, &l_te))
		{
			do
			{
				if (l_te.th32OwnerProcessID == l_currentProcessId)
				{
					++l_count;
				}
			}
			while (Thread32Next(l_h, &l_te));
		}
		CloseHandle(l_h);
	}
	return l_count;
}

/**
 * @file
 * $Id: Thread.cpp 568 2011-07-24 18:28:43Z bigmuscle $
 */
#else // !_WIN32
unsigned int WINAPI Thread::starter(void* p)
{
	if (Thread* t = reinterpret_cast<Thread*>(p))
	{
		try
		{
			t->run();
		}
		catch (const std::exception&)
		{
			dcdebug("Thread: the unhandled exception of the thread\n");
		}
		catch (...)
		{
			dcdebug("Thread: the unknown exception of the thread\n");
		}
		{
			std::lock_guard<std::mutex> l_lock(t->m_stateMutex);
			t->m_isFinished = true;
		}
		t->m_stateCv.notify_all();
	}
	return 0;
}

void Thread::close_handle()
{
	join(INFINITE);
}

void Thread::join(const DWORD dwMilliseconds /*= INFINITE*/)
{
	if (!m_isStarted)
		return;
	if (dwMilliseconds == INFINITE)
	{
		if (m_thread.joinable())
			m_thread.join();
	}
	else
	{
		std::unique_lock<std::mutex> l_lock(m_stateMutex);
		const bool l_done = m_stateCv.wait_for(l_lock, std::chrono::milliseconds(dwMilliseconds),
		                                       [this] { return m_isFinished; });
		if (l_done && m_thread.joinable())
		{
			l_lock.unlock();
			m_thread.join();
		}
	}
}

bool Thread::is_active(int p_wait /* = 0 */) const
{
	if (!m_isStarted)
		return false;
	std::unique_lock<std::mutex> l_lock(m_stateMutex);
	if (p_wait > 0)
		m_stateCv.wait_for(l_lock, std::chrono::milliseconds(p_wait), [this] { return m_isFinished; });
	return !m_isFinished;
}

void Thread::setThreadPriority(Priority)
{
	// POSIX thread priorities require realtime scheduling privileges; ignore.
}

void Thread::start(unsigned int, const char* /* p_name */)
{
	join();
	{
		std::lock_guard<std::mutex> l_lock(m_stateMutex);
		m_isFinished = false;
		m_isStarted = true;
	}
	try
	{
		m_thread = std::thread(&Thread::starter, this);
	}
	catch (const std::exception&)
	{
		std::lock_guard<std::mutex> l_lock(m_stateMutex);
		m_isFinished = true;
		m_isStarted = false;
		throw ThreadException("UNABLE_TO_CREATE_THREAD");
	}
}

int Thread::getThreadsCount()
{
	int l_count = 0;
	if (DIR* l_dir = opendir("/proc/self/task"))
	{
		while (dirent* l_entry = readdir(l_dir))
		{
			if (l_entry->d_name[0] >= '0' && l_entry->d_name[0] <= '9')
				++l_count;
		}
		closedir(l_dir);
	}
	return l_count;
}
#endif // _WIN32

/**
 * @file
 * $Id: Thread.cpp 568 2011-07-24 18:28:43Z bigmuscle $
 */
