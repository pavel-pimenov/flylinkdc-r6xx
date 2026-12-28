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

#include "ClientManager.h"
#include "CompatibilityManager.h"
#include "ShareManager.h"
#include "../client/FlyFeatures/flyServer.h"
#ifdef _WIN32
#include <winioctl.h>
#endif
#include <mutex>
#include <map>


const string HashManager::StreamStore::g_streamName(".gltth");

#ifdef RIP_USE_STREAM_SUPPORT_DETECTION
void HashManager::StreamStore::SetFsDetectorNotifyWnd(HWND hWnd)
{
	m_FsDetect.SetNotifyWnd(hWnd);
}
#else
std::unordered_set<char> HashManager::StreamStore::g_error_tth_stream;
#endif

inline void HashManager::StreamStore::setCheckSum(TTHStreamHeader& p_header)
{
	p_header.magic = g_MAGIC;
	uint32_t l_sum = 0;
	for (size_t i = 0; i < sizeof(TTHStreamHeader) / sizeof(uint32_t); i++)
		l_sum ^= ((uint32_t*) & p_header)[i];
	p_header.checksum ^= l_sum;
}

inline bool HashManager::StreamStore::validateCheckSum(const TTHStreamHeader& p_header)
{
	if (p_header.magic != g_MAGIC)
		return false;
	uint32_t l_sum = 0;
	for (size_t i = 0; i < sizeof(TTHStreamHeader) / sizeof(uint32_t); i++)
		l_sum ^= ((uint32_t*) & p_header)[i];
	return (l_sum == 0);
}
void HashManager::addTree(const TigerTree& p_tree)
{
	CFlylinkDBManager::getInstance()->add_tree(p_tree);
}

bool HashManager::StreamStore::loadTree(const string& p_filePath, TigerTree& p_Tree, int64_t p_FileSize)
{
	try
	{
#ifdef RIP_USE_STREAM_SUPPORT_DETECTION
		if (!m_FsDetect.IsStreamSupported(p_filePath.c_str()))
#else
		if (isBan(p_filePath))
#endif
			return false;
		dcassert(p_FileSize > 0);
		const int64_t l_fileSize = p_FileSize == -1 ? File::getSize(p_filePath) : p_FileSize;
		if (l_fileSize < SETTING(SET_MIN_LENGHT_TTH_IN_NTFS_FILESTREAM) * 1048576)
			return false;
		const int64_t l_timeStamp = File::getTimeStamp(p_filePath);
		{
			File l_stream(p_filePath + ":" + g_streamName, File::READ, File::OPEN);
			size_t l_sz = sizeof(TTHStreamHeader);
			TTHStreamHeader h;
			if (l_stream.read(&h, l_sz) != sizeof(TTHStreamHeader))
				return false;
			if (uint64_t(l_fileSize) != h.fileSize || uint64_t(l_timeStamp) != uint64_t(h.timeStamp) || !validateCheckSum(h))
				return false;
			// the header is a file of the user: the block size must be sane, otherwise
			// the calculation below divides by zero or allocates a huge buffer
			if (h.blockSize <= 0 || h.fileSize <= 0)
				return false;
			const size_t l_datalen = TigerTree::calcBlocks(l_fileSize, h.blockSize) * TTHValue::BYTES;
			// the header is a file of the user: the size of the tree must be sane,
			// otherwise the allocation of the buffer fails with the bad_alloc
			if (l_datalen == 0 || l_datalen > 64 * 1024 * 1024)
				return false;
			l_sz = l_datalen;
			AutoArray<uint8_t> buf(l_datalen);
			if (l_stream.read((uint8_t*)buf, l_sz) != l_datalen)
				return false;
			p_Tree = TigerTree(l_fileSize, h.blockSize, buf, l_datalen);
			if (!(p_Tree.getRoot() == h.root))
				return false;
		}
	}
	catch (const std::bad_alloc& /*e*/)
	{
		// not enough memory for the tree of the file
		return false;
	}
	catch (const Exception& /*e*/)
	{
		// �������� ����
		// LogManager::message(STRING(ERROR_GET_TTH_STREAM) + ' ' + p_filePath + " Error = " + e.getError());
		return false;
	}
	/*
	if (speed > 0) {
	        LogManager::message(STRING(HASHING_FINISHED) + ' ' + fn + " (" + Util::formatBytes(speed) + "/s)");
	    } else {
	        LogManager::message(STRING(HASHING_FINISHED) + ' ' + fn);
	    }
	*/
	return true;
}

bool HashManager::StreamStore::saveTree(const string& p_filePath, const TigerTree& p_Tree)
{
#ifdef _WIN32
	if (CompatibilityManager::isWine() ||
	        !BOOLSETTING(SAVE_TTH_IN_NTFS_FILESTREAM))
		return false;
#else
	if (!BOOLSETTING(SAVE_TTH_IN_NTFS_FILESTREAM))
		return false;
#endif
#ifdef RIP_USE_STREAM_SUPPORT_DETECTION
	if (!m_FsDetect.IsStreamSupported(p_filePath.c_str()))
#else
	if (isBan(p_filePath))
#endif
		return false;
	try
	{
		TTHStreamHeader h;
		h.fileSize = File::getSize(p_filePath);
		if (h.fileSize < (SETTING(SET_MIN_LENGHT_TTH_IN_NTFS_FILESTREAM) * 1048576) || h.fileSize != (uint64_t)p_Tree.getFileSize())
			return false;
		h.timeStamp = File::getTimeStamp(p_filePath);
		h.root = p_Tree.getRoot();
		h.blockSize = p_Tree.getBlockSize();
		setCheckSum(h);
		{
			// the file can be smaller than the block size: there is no leaf then
			const auto& l_leaves = p_Tree.getLeaves();
			if (l_leaves.empty())
				return false;
			File stream(p_filePath + ":" + g_streamName, File::WRITE, File::CREATE | File::TRUNCATE);
			stream.write(&h, sizeof(TTHStreamHeader));
			stream.write(l_leaves[0].data, l_leaves.size() * TTHValue::BYTES);
		}
		File::setTimeStamp(p_filePath, h.timeStamp);
	}
	catch (const Exception& e)
	{
#ifndef RIP_USE_STREAM_SUPPORT_DETECTION
		addBan(p_filePath);
#endif
		LogManager::message(STRING(ERROR_ADD_TTH_STREAM) + ' ' + p_filePath + " : " + e.getError());
		return false;
	}
	return true;
}

void HashManager::StreamStore::deleteStream(const string& p_filePath)
{
	try
	{
		File::deleteFile(p_filePath + ":" + g_streamName);
	}
	catch (const FileException& e)
	{
		LogManager::message(STRING(ERROR_DELETE_TTH_STREAM) + ' ' + p_filePath + " : " + e.getError());
	}
}

#ifdef RIP_USE_STREAM_SUPPORT_DETECTION
void HashManager::SetFsDetectorNotifyWnd(HWND hWnd)
{
	m_streamstore.SetFsDetectorNotifyWnd(hWnd);
}
#endif

void HashManager::addFileFromStream(int64_t p_path_id, const string& p_name, const TigerTree& p_TT, int64_t p_size)
{
	const int64_t l_TimeStamp = File::getTimeStamp(p_name);
	CFlyMediaInfo l_out_media;
	addFile(p_path_id, p_name, l_TimeStamp, p_TT, p_size, l_out_media);
}


#if 0
bool HashManager::checkTTH(const string& fname, const string& fpath, int64_t p_path_id, int64_t aSize, int64_t aTimeStamp, TTHValue& p_out_tth)
{
	const bool l_db = CFlylinkDBManager::getInstance()->check_tth(fname, p_path_id, aSize, aTimeStamp, p_out_tth);
	const string name = fpath + fname;
	if (!l_db)
	{
		TigerTree l_TT;
		if (m_streamstore.loadTree(name, l_TT))
		{
			addFileFromStream(p_path_id, name, l_TT, aSize);
		}
		else
		{
			hasher.hashFile(p_path_id, name, aSize);
			return false;
			
		}
	}
	else
	{
		if (File::isExist(name))
		{
			TigerTree l_TT;
			int64_t l_block_size;
			if (CFlylinkDBManager::getInstance()->get_tree(p_out_tth, l_TT, l_block_size))
			{
				m_streamstore.saveTree(name, l_TT);
			}
		}
	}
	return true;
}
#endif

void HashManager::hashDone(int64_t p_path_id, const string& aFileName, int64_t aTimeStamp, const TigerTree& tth, int64_t speed,
                           bool p_is_ntfs, int64_t p_size)
{
	dcassert(!aFileName.empty());
	if (aFileName.empty())
	{
		LogManager::message("HashManager::hashDone - aFileName.empty()");
		return;
	}
	CFlyMediaInfo l_out_media;
	try
	{
		addFile(p_path_id, aFileName, aTimeStamp, tth, p_size, l_out_media);
		if (BOOLSETTING(SAVE_TTH_IN_NTFS_FILESTREAM))
		{
			if (!p_is_ntfs)
			{
				HashManager::getInstance()->m_streamstore.saveTree(aFileName, tth);
			}
		}
		else
		{
			HashManager::getInstance()->m_streamstore.deleteStream(aFileName);
		}
	}
	catch (const Exception& e)
	{
		LogManager::message(STRING(HASHING_FAILED) + ' ' + aFileName + e.getError());
		return;
	}
	fly_fire5(HashManagerListener::TTHDone(), aFileName, tth.getRoot(), aTimeStamp, l_out_media, p_size);
	CFlylinkDBManager::getInstance()->push_add_share_tth(tth.getRoot());
	
	string fn = aFileName;
	if (count(fn.begin(), fn.end(), PATH_SEPARATOR) >= 2)
	{
		string::size_type i = fn.rfind(PATH_SEPARATOR);
		i = fn.rfind(PATH_SEPARATOR, i - 1);
		fn.erase(0, i);
		fn.insert(0, "...");
	}
	if (speed > 0)
	{
		LogManager::message(STRING(HASHING_FINISHED) + ' ' + fn + " (" + Util::formatBytes(speed) + '/' + STRING(S) + ")");
	}
	else
	{
		LogManager::message(STRING(HASHING_FINISHED) + ' ' + fn);
	}
}


void HashManager::addFile(int64_t p_path_id, const string& p_file_name, int64_t p_time_stamp, const TigerTree& p_tth, int64_t p_size, CFlyMediaInfo& p_out_media)
{
	p_out_media.init();
	getMediaInfo(p_file_name, p_out_media, p_size, p_tth.getRoot());
	CFlylinkDBManager::getInstance()->add_file(p_path_id, p_file_name, p_time_stamp, p_tth, p_size, p_out_media);
}

void HashManager::Hasher::hashFile(int64_t p_path_id, const string& fileName, int64_t size)
{
	CFlyFastLock(cs);
	CFlyHashTaskItem l_task_item;
	l_task_item.m_file_size = size;
	l_task_item.m_path_id   = p_path_id;
	
	if (w.insert(make_pair(fileName, l_task_item)). second)
	{
		m_CurrentBytesLeft += size;
		if (m_paused > 0)
			m_paused++;
		else
			m_hash_semaphore.signal();
			
		int64_t bytesLeft;
		size_t filesLeft;
		getBytesAndFileLeft(bytesLeft, filesLeft);
		
		if (bytesLeft > iMaxBytes)
			iMaxBytes = bytesLeft;
			
		if (filesLeft > dwMaxFiles)
			dwMaxFiles = filesLeft;
	}
}

bool HashManager::Hasher::pause()
{
	CFlyFastLock(cs);
	return m_paused++ > 0;
}

void HashManager::Hasher::resume()
{
	CFlyFastLock(cs);
	while (--m_paused > 0)
	{
		m_hash_semaphore.signal();
	}
}

bool HashManager::Hasher::isPaused() const
{
	CFlyFastLock(cs);
	return m_paused > 0;
}

void HashManager::Hasher::stopHashing(const string& baseDir)
{
	CFlyFastLock(cs);
	if (baseDir.empty())
	{
		w.clear();
		m_CurrentBytesLeft = 0;
	}
	else
	{
		for (auto i = w.cbegin(); i != w.cend();)
		{
			if (strnicmp(baseDir, i->first, baseDir.length()) == 0) // TODO ���������� ID ���������?
			{
				m_CurrentBytesLeft -= i->second.m_file_size;
				w.erase(i++);
			}
			else
			{
				++i;
			}
		}
	}
	m_running = false;
	dwMaxFiles = 0;
	iMaxBytes = 0;
	m_fname.erase();
	m_currentSize = 0;
	m_path_id = 0;
}

void HashManager::Hasher::instantPause()
{
	bool wait = false;
	{
		CFlyFastLock(cs);
		if (m_paused > 0)
		{
			m_paused++;
			wait = true;
		}
	}
	if (wait)
	{
		m_hash_semaphore.wait();
	}
}

static size_t g_HashBufferSize = 16 * 1024 * 1024;

// the size of the sector of the volume: it is needed for the unbuffered reads
// (the size of the buffer and the offset of the file must be aligned to it)
static DWORD getSectorSize(const string& p_path) noexcept
{
#ifdef _WIN32
	// the value is cached: the query of the geometry is not free and it is called
	// for every file of the share
	static std::mutex g_cs_sector_size;
	static std::map<std::string, DWORD> g_sector_size;
	{
		std::lock_guard<std::mutex> l_lock(g_cs_sector_size);
		const auto i = g_sector_size.find(p_path);
		if (i != g_sector_size.end())
		{
			return i->second;
		}
	}
	HANDLE l_volume = ::CreateFileW(Text::toT(p_path).c_str(), GENERIC_READ,
	                                    FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
	                                    OPEN_EXISTING, 0, nullptr);
	if (l_volume == INVALID_HANDLE_VALUE)
	{
		return 0;
	}
	DISK_GEOMETRY l_geometry = {};
	DWORD l_returned = 0;
	const BOOL l_ok = ::DeviceIoControl(l_volume, IOCTL_DISK_GET_DRIVE_GEOMETRY, nullptr, 0,
	                                    &l_geometry, sizeof(l_geometry), &l_returned, nullptr);
	::CloseHandle(l_volume);
	if (!l_ok)
	{
		return 0;
	}
	{
		std::lock_guard<std::mutex> l_lock(g_cs_sector_size);
		g_sector_size[p_path] = l_geometry.BytesPerSector;
	}
	return l_geometry.BytesPerSector;
#else
	(void)p_path;
	return 0;
#endif
}

bool HashManager::Hasher::fastHash(const string& fname, uint8_t* buf, unsigned p_buf_size, TigerTree& tth, int64_t& p_size, bool p_is_link)
{
#ifndef _WIN32
	(void)fname; (void)buf; (void)p_buf_size; (void)tth; (void)p_size; (void)p_is_link;
	return false; // Win32 unbuffered/overlapped IO not available on Linux
#else
	int64_t l_size = p_size;
	HANDLE h = INVALID_HANDLE_VALUE;
	// the size of the sector of the volume: the third parameter of GetDiskFreeSpace is
	// the total size of the volume in bytes and not the size of the sector
	const DWORD l_sector_size = getSectorSize((fname.size() >= 3 && fname[1] == ':')
	                                      ? fname.substr(0, 3)
	                                      : Util::getFilePath(fname));
	// TODO - ������ ������� ���������� ���� ��� ��� ����� ����� ����� ������ �� A �� Z � �� ����� GetDiskFreeSpaceA
	// �� ������ ����
	//
	// TODO - ������ ����� ��� ������ ����������?
	// DONE: FILE_FLAG_NO_BUFFERING - ��������� ����������� ������\������ � �����\�� ����
	// ��� ���������� ������������������ ��������� �����\������.
	// ��� ���� ������\������ ����� (must) ���������.
	// ��� ��� ���� ��������� �� ����� (should) ����������� �� ������������ ������ � ������.
	// https://msdn.microsoft.com/en-us/library/windows/desktop/cc644950(v=vs.85).aspx
	
	if (l_sector_size == 0)
	{
		// the size of the sector is unknown: the unbuffered reads are not possible
		return false;
	}
	{
		if ((g_HashBufferSize % l_sector_size) != 0)
		{
			dcassert(0);
			return false;
		}
		else
		{
			h = ::CreateFile(File::formatPath(Text::toT(fname), true).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
			                 FILE_FLAG_NO_BUFFERING | FILE_FLAG_OVERLAPPED, nullptr);
			// TODO | FILE_FLAG_POSIX_SEMANTICS
			if (h == INVALID_HANDLE_VALUE)
			{
				dcassert(0);
				return false;
			}
			else
			{
				if (p_is_link && p_size == 0) // iSymLink?
				{
					LARGE_INTEGER x = {0};
					BOOL bRet = ::GetFileSizeEx(h, &x);
					if (bRet == FALSE)
					{
						dcassert(0);
						CloseHandle(h);
						return false;
					}
					p_size = x.QuadPart; // fix https://github.com/pavel-pimenov/flylinkdc-r5xx/issues/14
					l_size = p_size;
				}
			}
		}
	}
	DWORD hn = 0;
	DWORD rn = 0;
	// the buffer must be big enough for the two halves that are used below
	if (buf == nullptr || p_buf_size < g_HashBufferSize * 2)
	{
		dcassert(0);
		// the handle of the file must be closed here: the label "cleanup" is not
		// reached on this path
		if (h != INVALID_HANDLE_VALUE)
			::CloseHandle(h);
		return false;
	}
	uint8_t* hbuf = buf + g_HashBufferSize;
	uint8_t* rbuf = buf;
	
	OVERLAPPED over = { 0 };
	BOOL res = TRUE;
	over.hEvent = CreateEvent(NULL, FALSE, TRUE, NULL);
	
	bool ok = false;
	uint64_t lastRead = GET_TICK();
	
	if (l_size == 0)
	{
		ok = true;
		goto cleanup; // TODO  fix goto
	}
	
	if (!::ReadFile(h, hbuf, g_HashBufferSize, &hn, &over))
	{
		m_last_error =   GetLastError();
		if (m_last_error == ERROR_HANDLE_EOF)
		{
			hn = 0;
		}
		else if (m_last_error == ERROR_IO_PENDING)
		{
			if (!GetOverlappedResult(h, &over, &hn, TRUE))
			{
				m_last_error_overlapped =   GetLastError();
				if (m_last_error_overlapped == ERROR_HANDLE_EOF)
				{
					hn = 0;
				}
				else
				{
					goto cleanup;
				}
			}
		}
		else
		{
			goto cleanup;
		}
	}
	
	over.Offset = hn;
	l_size -= hn;
	dcassert(l_size >= 0);
	while (!isShutdown() && m_running && l_size >= 0)
	{
		if (l_size > 0)
		{
			// Start a new overlapped read
			ResetEvent(over.hEvent);
			if (GetMaxHashSpeed() > 0)
			{
				const uint64_t now = GET_TICK();
				const uint64_t minTime = hn * 1000LL / (GetMaxHashSpeed() * 1024LL * 1024LL);
				if (lastRead + minTime > now)
				{
					const uint64_t diff = now - lastRead;
					sleep(minTime - diff);
				}
				lastRead = lastRead + minTime;
			}
			else
			{
				lastRead = GET_TICK();
			}
			res = ReadFile(h, rbuf, g_HashBufferSize, &rn, &over);
		}
		else
		{
			rn = 0;
		}
		
		tth.update(hbuf, hn);
		
		{
			CFlyFastLock(cs);
			m_currentSize = std::max(m_currentSize - hn, _LL(0));
		}
		
		if (l_size == 0)
		{
			ok = true;
			break;
		}
		
		if (!res)
		{
			// deal with the error code
			switch (GetLastError())
			{
				case ERROR_IO_PENDING:
					if (!GetOverlappedResult(h, &over, &rn, TRUE))
					{
						dcdebug("Error 0x%x: %s\n", GetLastError(), Util::translateError().c_str());
						goto cleanup;
					}
					break;
				default:
					dcdebug("Error 0x%x: %s\n", GetLastError(), Util::translateError().c_str());
					goto cleanup;
			}
		}
		
		instantPause();
		
		*((uint64_t*)&over.Offset) += rn;
		l_size -= rn;
		
		std::swap(rbuf, hbuf);
		std::swap(rn, hn);
	}
	
cleanup:
	if (!::CloseHandle(over.hEvent))
	{
		LogManager::message("CloseHandle(over.hEvent) error: " + Util::translateError());
	}
	if (!::CloseHandle(h))
	{
		LogManager::message("CloseHandle(h) error: " + Util::translateError());
	}
	return ok;
#endif
}

int HashManager::Hasher::run()
{
	setThreadPriority(Thread::IDLE);
	
	uint8_t* l_buf = nullptr;
	unsigned l_buf_size = 0;
	bool l_is_virtualBuf = true;
	bool l_is_last = false;
	for (;;)
	{
		m_hash_semaphore.wait();
		if (isShutdown())
			break;
		if (m_rebuild)
		{
			HashManager::getInstance()->doRebuild();
			m_rebuild = false;
			LogManager::message(STRING(HASH_REBUILT));
			continue;
		}
		{
			CFlyFastLock(cs);
			if (!w.empty())
			{
				m_fname = w.begin()->first;
				m_currentSize = w.begin()->second.m_file_size;
				m_path_id = w.begin()->second.m_path_id;
				m_CurrentBytesLeft -= m_currentSize;
				w.erase(w.begin());
				l_is_last = w.empty();
				if (!m_running)
				{
					uiStartTime = GET_TICK();
					m_running = true;
				}
			}
			else
			{
				m_currentSize = 0;
				l_is_last = true;
				m_fname.clear();
				m_running = false;
				iMaxBytes = 0;
				dwMaxFiles = 0;
				m_CurrentBytesLeft = 0;
			}
		}
		string l_fname;
		{
			CFlyFastLock(cs);
			l_fname = m_fname;
		}
		if (!l_fname.empty())
		{
			int64_t l_size = 0;
			int64_t l_outFiletime = 0;
			bool l_is_link = false;
			File::isExist(l_fname, l_size, l_outFiletime, l_is_link); // TODO - ������� ������� isLink
			int64_t l_sizeLeft = l_size;
#ifdef _WIN32
			if (l_buf == NULL)
			{
				l_is_virtualBuf = true;
				l_buf_size = g_HashBufferSize * 2;
#ifdef _WIN32
				l_buf = (uint8_t*)VirtualAlloc(NULL, l_buf_size, MEM_COMMIT, PAGE_READWRITE);  // ������ ������� *2!
#else
				l_buf = new (std::nothrow) uint8_t[l_buf_size];
#endif
				// �����-�� %%% ������ ��� � fastHash
			}
#endif
			if (l_buf == NULL)
			{
				l_is_virtualBuf = false;
				bool l_is_bad_alloc;
				do
				{
					try
					{
						dcassert(g_HashBufferSize);
						l_is_bad_alloc = false;
						// fastHash() uses two buffers: the data is read into the second half
						// and processed into the first one
						l_buf = new uint8_t[g_HashBufferSize * 2];
					}
					catch (std::bad_alloc&)
					{
						ShareManager::tryFixBadAlloc();
						l_buf = nullptr;
						g_HashBufferSize /= 2;
						l_is_bad_alloc = g_HashBufferSize > 128;
						if (l_is_bad_alloc == false)
						{
							throw;
						}
					}
				}
				while (l_is_bad_alloc == true);
				l_buf_size = g_HashBufferSize * 2;
			}
			try
			{
				if (l_size == 0) //  && l_is_link - ��� ������ ��������� ���� aux.h
					// https://msdn.microsoft.com/en-us/library/aa365247.aspx����
					//������ ��������� = 0
				{
					File f(l_fname, File::READ, File::OPEN);
					l_size = f.getSize(); // fix https://github.com/pavel-pimenov/flylinkdc-r5xx/issues/15
				}
				const int64_t bs = TigerTree::getMaxBlockSize(l_size);
				const uint64_t start = GET_TICK();
				const int64_t timestamp = l_outFiletime;
				int64_t speed = 0;
				size_t n = 0;
				TigerTree fastTTH(bs);
				TigerTree slowTTH(bs);
				TigerTree* tth = &fastTTH;
				bool l_is_ntfs = false;
				if (l_size > 0 && HashManager::getInstance()->m_streamstore.loadTree(l_fname, fastTTH, l_size))
				{
					l_is_ntfs = true;
					LogManager::message(STRING(LOAD_TTH_FROM_NTFS) + ' ' + l_fname);
				}
				if (!l_is_ntfs)
				{
					if (l_is_virtualBuf == false || !BOOLSETTING(FAST_HASH) || !fastHash(l_fname, l_buf, l_buf_size, fastTTH, l_size, l_is_link))
					{
						if (m_running)
						{
							tth = &slowTTH;
							uint64_t lastRead = GET_TICK();
							File l_slow_file_reader(l_fname, File::READ, File::OPEN);
							do
							{
								size_t bufSize = g_HashBufferSize;
								
								if (GetMaxHashSpeed() > 0)
								{
									const uint64_t now = GET_TICK();
									const uint64_t minTime = n * 1000LL / (GetMaxHashSpeed() * 1024LL * 1024LL);
									if (lastRead + minTime > now)
									{
										sleep(minTime - (now - lastRead));
									}
									lastRead = lastRead + minTime;
								}
								else
								{
									lastRead = GET_TICK();
								}
								n = l_slow_file_reader.read(l_buf, bufSize);
								if (n > 0)
								{
									tth->update(l_buf, n);
									{
										CFlyFastLock(cs);
										m_currentSize = std::max(static_cast<uint64_t>(m_currentSize - n), static_cast<uint64_t>(0)); // TODO - max �� 0 ��� ������������?
									}
									l_sizeLeft -= n;
									
									instantPause();
								}
							}
							while (!isShutdown() && m_running && n > 0);
						}
						else
							tth = nullptr;
					}
					else
					{
						l_sizeLeft = 0; // Variable 'l_sizeLeft' is assigned a value that is never used.
					}
				}
				const uint64_t end = GET_TICK();
				if (end > start) // TODO: Why is not possible?
				{
					speed = l_size * _LL(1000) / (end - start);
				}
				if (m_running)
				{
					if (m_path_id == 0)
					{
						//dcassert(m_path_id);
						const auto l_path = Text::toLower(Util::getFilePath(l_fname));
						dcassert(!l_path.empty());
						bool l_is_no_mediainfo;
						m_path_id = CFlylinkDBManager::getInstance()->get_path_id(l_path, true, false, l_is_no_mediainfo, false);
						dcassert(m_path_id);
					}
					if (l_is_ntfs)
					{
						HashManager::getInstance()->hashDone(m_path_id, l_fname, timestamp, *tth, speed, l_is_ntfs, l_size);
					}
					else if (tth)
					{
						tth->finalize();
						HashManager::getInstance()->hashDone(m_path_id, l_fname, timestamp, *tth, speed, l_is_ntfs, l_size);
					}
				}
			}
			catch (const FileException& e)
			{
				LogManager::message(STRING(ERROR_HASHING) + ' ' + l_fname + ": " + e.getError());
			}
		}
		{
			CFlyFastLock(cs);
			m_fname.clear();
			m_currentSize = 0;
			m_path_id = 0;
			
			if (w.empty())
			{
				m_running = false;
				iMaxBytes = 0;
				dwMaxFiles = 0;
				m_CurrentBytesLeft = 0;
			}
		}
		
		if (l_buf != NULL && (l_is_last || isShutdown()))
		{
#ifdef _WIN32
			if (l_is_virtualBuf)
				VirtualFree(l_buf, 0, MEM_RELEASE);
			else
				delete [] l_buf;
#else
			delete [] l_buf;
#endif
			l_buf = nullptr;
		}
	}
	return 0;
}

HashManager::HashPauser::HashPauser()
{
	resume = !HashManager::getInstance()->pauseHashing();
}

HashManager::HashPauser::~HashPauser()
{
	if (resume)
	{
		HashManager::getInstance()->resumeHashing();
	}
}

bool HashManager::pauseHashing()
{
	return hasher.pause();
}

void HashManager::resumeHashing()
{
	hasher.resume();
}

bool HashManager::isHashingPaused() const
{
	return hasher.isPaused();
}

/**
 * @file
 * $Id: HashManager.cpp 568 2011-07-24 18:28:43Z bigmuscle $
 */
