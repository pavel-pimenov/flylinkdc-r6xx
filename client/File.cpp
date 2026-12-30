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
#include "File.h"
#ifndef _CONSOLE
#include "FilteredFile.h"
#include "BZUtils.h"
#include "../client/FlyFeatures/flyServer.h"
#include "ClientManager.h"
#include "CompatibilityManager.h"
#else
#include "BaseUtil.h"
#endif


#ifdef _WIN32
const FileFindIter FileFindIter::end;

void File::init(const tstring& aFileName, int access, int mode, bool isAbsolutePath)
{
	dcassert(access == static_cast<int>(WRITE) || access == static_cast<int>(READ) || access == static_cast<int>((READ | WRITE)));
	
	int m;
	if (mode & OPEN)
	{
		if (mode & CREATE)
		{
			m = (mode & TRUNCATE) ? CREATE_ALWAYS : OPEN_ALWAYS;
		}
		else
		{
			m = (mode & TRUNCATE) ? TRUNCATE_EXISTING : OPEN_EXISTING;
		}
	}
	else
	{
		if (mode & CREATE)
		{
			m = (mode & TRUNCATE) ? CREATE_ALWAYS : CREATE_NEW;
		}
		else
		{
			m = 0;
			dcassert(0);
		}
	}
#ifdef _DEBUG
	//if (Text::fromT(aFileName).find(".log") == string::npos)
	//{
	//  //LogManager::message("File::init - file: " + Text::fromT(aFileName));
	//}
#endif
	const DWORD shared = FILE_SHARE_READ | (mode & SHARED ? (FILE_SHARE_WRITE | FILE_SHARE_DELETE) : 0);
	
	const tstring outPath = isAbsolutePath ? formatPath(aFileName) : aFileName;
	
	h = ::CreateFile(outPath.c_str(), access, shared, nullptr, m, mode & NO_CACHE_HINT ? 0 : FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
	
	if (h == INVALID_HANDLE_VALUE)
	{
#ifdef _DEBUG
#if 0
		if (outPath.find(_T(".dctmp")) != tstring::npos)
		{
			int a;
			a++;
			dcassert(0);
		}
		std::ofstream l_fs;
		l_fs.open(_T("flylinkdc-file-error.log"), std::ifstream::out | std::ifstream::app);
		if (l_fs.good())
		{
			l_fs << Util::toString(GetLastError()) << " File = " << Text::fromT(outPath) << std::endl;
		}
#endif
#endif
		throw FileException(BaseUtil::translateError());
	}
}

int64_t File::getLastWriteTime()const noexcept
{
	FILETIME f = {0};
	::GetFileTime(h, NULL, NULL, &f);
	const int64_t l_res = (((int64_t)f.dwLowDateTime | ((int64_t)f.dwHighDateTime) << 32) - 116444736000000000LL) / (1000LL * 1000LL * 1000LL / 100LL); //1.1.1970
	return l_res;
}

int64_t File::getTimeStamp(const string& aFileName)
{
	WIN32_FIND_DATA fd;
	HANDLE hFind = FindFirstFileEx(Text::toT(formatPath(aFileName)).c_str(),
	                               FindExInfoBasic,
	                               &fd,
	                               FindExSearchNameMatch,
	                               NULL,
	                               0);
	if (hFind == INVALID_HANDLE_VALUE)
		throw FileException(BaseUtil::translateError() + ": " + aFileName);
	FindClose(hFind);
	return *(int64_t*)&fd.ftLastWriteTime;
}

void File::setTimeStamp(const string& aFileName, const uint64_t stamp)
{
	HANDLE hCreate = CreateFile(formatPath(Text::toT(aFileName)).c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
	if (hCreate == INVALID_HANDLE_VALUE)
		throw FileException(BaseUtil::translateError() + ": " + aFileName);
	if (!SetFileTime(hCreate, NULL, NULL, (FILETIME*)&stamp))
	{
		CloseHandle(hCreate);
		throw FileException(BaseUtil::translateError() + ": " + aFileName);
	}
	CloseHandle(hCreate);
}

uint64_t File::currentTime()
{
	static const SYSTEMTIME s = { 1970, 1, 0, 1, 0, 0, 0, 0 };
	static FILETIME f2 = {0, 0};
	FILETIME f;
	GetSystemTimeAsFileTime(&f);
	if (!f2.dwLowDateTime)
		::SystemTimeToFileTime(&s, &f2);
	ULARGE_INTEGER a, b;
	a.LowPart = f.dwLowDateTime;
	a.HighPart = f.dwHighDateTime;
	b.LowPart = f2.dwLowDateTime;
	b.HighPart = f2.dwHighDateTime;
	return (a.QuadPart - b.QuadPart) / (10000000LL); // 100ns > s
}

uint64_t File::convertTime(const FILETIME* f)
{
	static const SYSTEMTIME s = { 1970, 1, 0, 1, 0, 0, 0, 0 };
	static FILETIME f2 = {0, 0};
	if (!f2.dwLowDateTime)
		::SystemTimeToFileTime(&s, &f2);
	ULARGE_INTEGER a, b;
	a.LowPart = f->dwLowDateTime;
	a.HighPart = f->dwHighDateTime;
	b.LowPart = f2.dwLowDateTime;
	b.HighPart = f2.dwHighDateTime;
	return (a.QuadPart - b.QuadPart) / (10000000LL); // 100ns > s
}

bool File::isOpen() const noexcept
{
	return h != INVALID_HANDLE_VALUE;
}

void File::close() noexcept
{
	if (isOpen())
	{
		CloseHandle(h);
		h = INVALID_HANDLE_VALUE;
	}
}

int64_t File::getSize() const noexcept
{
	// http://msdn.microsoft.com/en-us/library/aa364957(v=VS.85).aspx
	LARGE_INTEGER x = {0};
	BOOL bRet = ::GetFileSizeEx(h, &x);
	
	if (bRet == FALSE)
		return -1;
		
	return x.QuadPart;
}
int64_t File::getPos() const noexcept
{
	// http://msdn.microsoft.com/en-us/library/aa365542(v=VS.85).aspx
	LARGE_INTEGER x = {0};
	BOOL bRet = ::SetFilePointerEx(h, x, &x, FILE_CURRENT);
	
	if (bRet == FALSE)
		return -1;
		
	return x.QuadPart;
}

void File::setSize(int64_t newSize)
{
	int64_t pos = getPos();
	setPos(newSize);
	setEOF();
	setPos(pos);
}
void File::setPos(int64_t pos)
{
	LARGE_INTEGER x = {0};
	x.QuadPart = pos;
	if (!::SetFilePointerEx(h, x, &x, FILE_BEGIN))
		throw(FileException(BaseUtil::translateError()));
}
int64_t File::setEndPos(int64_t pos)
{
	LARGE_INTEGER x = {0};
	x.QuadPart = pos;
	if (!::SetFilePointerEx(h, x, &x, FILE_END))
		throw(FileException(BaseUtil::translateError()));
	return x.QuadPart;
}

void File::movePos(int64_t pos)
{
	LARGE_INTEGER x = {0};
	x.QuadPart = pos;
	if (!::SetFilePointerEx(h, x, &x, FILE_CURRENT))
		throw(FileException(BaseUtil::translateError()));
}

size_t File::read(void* buf, size_t& len)
{
	DWORD x = 0;
	if (!::ReadFile(h, buf, (DWORD)len, &x, NULL))
	{
		throw (FileException(BaseUtil::translateError()));
	}
	len = x;
	return x;
}

size_t File::write(const void* buf, size_t len)
{
	DWORD x = 0;
	if (!::WriteFile(h, buf, (DWORD)len, &x, NULL))
	{
		throw FileException(BaseUtil::translateError());
	}
	if (x != len)
	{
		throw FileException("Error in File::write x != len");
	}
	return x;
}
void File::setEOF()
{
	dcassert(isOpen());
	if (!SetEndOfFile(h))
	{
		throw FileException(BaseUtil::translateError());
	}
}
#ifdef _DEBUG
/*
string File::getRealPath() const {
    TCHAR buf[MAX_PATH];
    auto ret = GetFinalPathNameByHandle(h, buf, MAX_PATH, FILE_NAME_OPENED);
    if (!ret) {
        throw FileException(Util::translateError(GetLastError()));
    }

    return Text::fromT(buf);
}
*/
#endif

size_t File::flushBuffers(bool aForce)
{
	/* TODO
	if (!aForce) {
	        return 0;
	    }
	*/
#ifndef _CONSOLE
#ifdef _DEBUG
	auto start = boost::posix_time::microsec_clock::universal_time();
#endif
	if (isOpen() && !ClientManager::isBeforeShutdown())
	{
		//static int g_count = 0;
		//LogManager::message("File::flush() count = " + Util::toString(++g_count));
		if (!FlushFileBuffers(h)) // TODO - похерить вообще  https://msdn.microsoft.com/ru-ru/library/windows/desktop/aa364439%28v=vs.85%29.aspx
			// и нужно юзать FILE_FLAG_NO_BUFFERING and FILE_FLAG_WRITE_THROUGH ?
			
		{
			string l_error = Util::translateError();
			l_error = "File::flush() error = " + l_error;
			LogManager::message(l_error);
			if (!ClientManager::isBeforeShutdown()) // fix https://drdump.com/Bug.aspx?ProblemID=135087
			{
				CFlyServerJSON::pushError(33, l_error);
				throw FileException(BaseUtil::translateError());
			}
		}
	}
#endif
#ifdef _DEBUG
	//dcdebug("File %s was flushed in " I64_FMT " ms\n", "File-x-todo"/*getRealPath().c_str() */, (boost::posix_time::microsec_clock::universal_time() - start).total_milliseconds());
#endif
	return 0;
}
bool File::deleteFileT(const tstring& aFileName) noexcept
{
#ifndef _CONSOLE
	//CFlyLog l_log("[Delete]");
#endif
#ifndef _CONSOLE
	//l_log.log("Start delete file: " + Text::fromT(aFileName));
#endif
	const auto l_result_delete = ::DeleteFile(formatPath(aFileName).c_str()) != NULL;
	if (l_result_delete == false)
	{
		dcassert(l_result_delete == true);
#ifndef _CONSOLE
		const string l_error = "Error delete file: " + Text::fromT(aFileName) + " code:" + Util::toString(GetLastError());
		LogManager::message(l_error);
#endif
	}
	return l_result_delete;
}

bool File::renameFile(const tstring& p_source, const tstring& p_target)
{
	bool l_res = true;
#ifndef _CONSOLE
	CFlyLog l_log("[Rename]");
#endif
	if (!::MoveFile(formatPath(p_source).c_str(), formatPath(p_target).c_str()))
	{
#ifndef _CONSOLE
		l_log.log("Start copy file: " + Text::fromT(p_source) + " -> " + Text::fromT(p_target) + " code:" + Util::toString(GetLastError()));
#endif
		//dcassert(0);
		try
		{
			copyFile(p_source, p_target);
		}
		catch (FileException & e)
		{
			(void)e;
			dcassert(0);
#ifndef _CONSOLE
			l_log.log("Error copy file: " + e.getError());
#endif
			throw;
		}
		if (!deleteFileT(p_source))
		{
			l_res = false;
		}
	}
	else
	{
#ifndef _CONSOLE
		l_log.log("MoveFile OK " + Text::fromT(p_source) + " -> " + Text::fromT(p_target));
#endif
	}
	return l_res;
}

void File::copyFile(const tstring & source, const tstring & target)
{
	if (!::CopyFile(formatPath(source).c_str(), formatPath(target).c_str(), FALSE))
	{
		throw FileException(BaseUtil::translateError());
	}
}
#ifndef _CONSOLE
size_t File::bz2CompressFile(const wstring & p_file, const wstring & p_file_bz2)
{
	size_t l_outSize = 0;
	int64_t l_size = File::getSize(p_file);
	if (l_size > 0)
	{
		unique_ptr<byte[]> l_inData(new byte[l_size]);
		File l_f(p_file, File::READ, File::OPEN, false);
		size_t l_read_size = l_size;
		l_f.read(l_inData.get(), l_read_size);
		if (l_read_size == static_cast<uint64_t>(l_size))
		{
			unique_ptr<OutputStream> l_outFilePtr(new File(p_file_bz2, File::WRITE, File::TRUNCATE | File::CREATE, false));
			FilteredOutputStream<BZFilter, false> l_outFile(l_outFilePtr.get());
			l_outSize += l_outFile.write(l_inData.get(), l_size);
			l_outSize += l_outFile.flushBuffers(true);
		}
	}
	return l_outSize;
}
#endif // _CONSOLE

int64_t File::getSize(const tstring & aFileName) noexcept
{
	auto i = FileFindIter(aFileName);
	return i != FileFindIter::end ? i->getSize() : -1; // -1 не менять!
}

bool File::isExist(const tstring & aFileName) noexcept
{
	const DWORD attr = GetFileAttributes(formatPath(aFileName).c_str());
	return (attr != INVALID_FILE_ATTRIBUTES);
}

bool File::isExist(const tstring & filename, int64_t & outFileSize, int64_t & outFiletime, bool& p_is_link)
{
	dcassert(!filename.empty());
	
	if (filename.empty())
		return false;
		
	FileFindIter i(filename); // TODO - formatPath ?
	p_is_link = false;
	if (i != FileFindIter::end)
	{
		p_is_link = i->isLink();
		outFileSize = i->getSize();
		outFiletime = i->getLastWriteTime();
		return true;
	}
	return false;
}

string File::formatPath(const string & path, bool p_is_force_unc /*= false*/)
{
	//dcassert( filename.find(_T("\\\\")) == tstring.npos && filename.find(_T("//")) == tstring.npos));
	if (p_is_force_unc == false && path.size() < (MAX_PATH / 2) - 2)
		return path;
		
	if (path.size() >= 2 && path[1] == '\\' && path[0] == '\\')
		return "\\\\?\\UNC\\" + path.substr(2);
	else
		return "\\\\?\\" + path;
}

tstring File::formatPath(const tstring & path, bool p_is_force_unc /*= false*/)
{
	dcassert(std::count(path.cbegin(), path.cend(), L'/') == 0);
	if (p_is_force_unc == false && path.size() < (MAX_PATH / 2) - 2)
		return path;
		
	if (path.size() >= 2 && path[1] == _T('\\') && path[0] == _T('\\'))
		return _T("\\\\?\\UNC\\") + path.substr(2);
	else
		return _T("\\\\?\\") + path;
}

void File::addTrailingSlash(string & p_path)
{
	dcassert(!p_path.empty());
	if (!p_path.empty())
	{
		if (p_path[p_path.size() - 1] != '\\' && p_path[p_path.size() - 1] != '/')
		{
			p_path += '\\';
		}
	}
}

void File::ensureDirectory(const tstring & aFile)
{
	dcassert(!aFile.empty());
	// Skip the first dir...
	tstring::size_type start = aFile.find_first_of(_T("\\/"));
	if (start == tstring::npos)
		return;
	start++;
	while ((start = aFile.find_first_of(_T("\\/"), start)) != tstring::npos)
	{
		const auto l_dir = formatPath(aFile.substr(0, start + 1));
		const BOOL result = ::CreateDirectory(l_dir.c_str(), NULL);
		(void)result;
#if 0
		const auto l_last_error_code = GetLastError();
		string l_error;
		if (result == FALSE)
		{
			l_error = "[!!!!] Error File::ensureDirectory: " + Text::fromT(l_dir) + " error = " + Util::translateError(l_last_error_code);
		}
		else
		{
			l_error = "[!!!!] OK File::ensureDirectory: " + Text::fromT(l_dir) + " error = " + Util::translateError(l_last_error_code);
		}
		{
			std::ofstream l_fs;
			l_fs.open(_T("flylinkdc-file-error.log"), std::ifstream::out | std::ifstream::app);
			if (l_fs.good())
			{
				l_fs << l_error << std::endl;
			}
			
		}
#endif
		++start;
	}
}

#if 0
void File::ensureDirectory(tstring aFile)
{
	dcassert(!aFile.empty());
	// dcassert(aFile[aFile.size()-1] == _T('\\') || aFile[aFile.size()-1] == _T('/'));
	// addTrailingSlash(aFile);
	// Skip the first dir...
	// aFile = _T("D:\\TempDC\\gta4_complete_dvd2.iso.FD3FBG7AR4MJZYATYNW2EV3BJPGRRLKK6TX4UTA.dctmp");
	tstring::size_type start = 0;
	if (aFile.size() > 2 && aFile[0] == L'\\' && aFile[1] == L'\\')
		start++;
	else
		start = aFile.find_first_of(_T("\\/"), start);
	if (start == tstring::npos)
		return;
	start++;
	while ((start = aFile.find_first_of(_T("\\/"), start)) != tstring::npos)
	{
		const auto l_dir = aFile.substr(0, start + 1);
		const BOOL result = ::CreateDirectory(formatPath(l_dir).c_str(), NULL);
		if (result == FALSE)
		{
			const auto l_last_error_code = GetLastError();
			if (l_last_error_code != ERROR_ALREADY_EXISTS)
			{
				const string l_error = "Error File::ensureDirectory: " +  Text::fromT(aFile) + " error = " + Util::translateError(l_last_error_code);
				const tstring l_email_message = Text::toT(l_error + "\r\nSend screenshot (or text - press ctrl+c for copy to clipboard) e-mail ppa74@ya.ru for diagnostic error!");
				// ::MessageBox(NULL, l_email_message.c_str() , getFlylinkDCAppCaptionWithVersionT().c_str()  , MB_OK | MB_ICONERROR);
				// Отрубил месаагу - глючит сетевом диске
				// Error File::ensureDirectory: \\FLYLINKDC-SERV\video\Metallica_-_Sad_But_True.mpg.KMTY5VOGVN7YESAWLKR7FKJPXQT5J5B2PYEFDGY.dctmp error = Синтаксическая ошибка в имени файла, имени папки или метке тома.[error: 123]
				if (LogManager::isValidInstance())
				{
					CFlyServerJSON::pushError(10, l_error);
					LogManager::message(l_error);
				}
				// TODO - исключить выброс исключения - пусть дальше ковыляет
				// throw FileException(l_error);
			}
		}
		start++;
	}
}
#endif

string File::read(size_t len)
{
	string s(len, 0);
	size_t x = read(&s[0], len);
	if (x != s.size())
		s.resize(x);
	return s;
}

string File::read()
{
	setPos(0);
	int64_t sz = getSize();
	if (sz <= 0)
		return string();
	// the size of the file is not limited by 4 GB - the truncation of the value
	// silently cut off the tail of the file
	return read(static_cast<size_t>(sz));
}
uint64_t File::calcFilesSize(const string& path, const string& pattern)
{
	uint64_t l_size = 0;
	WIN32_FIND_DATA data;
	HANDLE hFind = FindFirstFileEx(formatPath(Text::toT(path + pattern)).c_str(),
	                               FindExInfoBasic,
	                               &data,
	                               FindExSearchNameMatch,
	                               NULL,
	                               0);
	if (hFind != INVALID_HANDLE_VALUE)
	{
		do
		{
			if (!(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
			{
				l_size += (int64_t)data.nFileSizeLow | ((int64_t)data.nFileSizeHigh) << 32;
			}
		}
		while (FindNextFile(hFind, &data));
		FindClose(hFind);
	}
	return l_size;
}

void File::deleteFiles(const string& path, const string& pattern)
{
	WIN32_FIND_DATAA find_data;
	HANDLE hFind = FindFirstFileA(string(path + pattern).c_str(), &find_data);
	if (hFind != INVALID_HANDLE_VALUE)
	{
		do
		{
			const string l_name = find_data.cFileName;
			if (l_name != "." && l_name != "..")
			{
				const string l_file_path = formatPath(path + "\\" + l_name);
				const auto l_result_delete = ::DeleteFileA(l_file_path.c_str()) != NULL;
				if (l_result_delete == false)
				{
					dcassert(l_result_delete == true);
#ifndef _CONSOLE
					const string l_error = "Error deleteFiles: " + l_file_path + " code:" + Util::toString(GetLastError());
					LogManager::message(l_error);
#endif
				}
			}
		}
		while (FindNextFileA(hFind, &find_data));
		FindClose(hFind);
	}
	else
	{
#ifndef _CONSOLE
		const string l_error = Util::translateError();
		LogManager::message("File::deleteFiles error [" + path + "] code:" + l_error);
#endif
	}
}
StringList File::findFiles(const string& path, const string& pattern, bool p_append_path /*= true */)
{
	StringList ret;
	
	auto appendToRet = [p_append_path, path](StringList & ret, const string & l_name, const char * extra) -> void
	{
		if (p_append_path)
			ret.push_back(path + l_name + extra);
		else
			ret.push_back(l_name + extra);
	};
	WIN32_FIND_DATA data;
	HANDLE hFind = FindFirstFileEx(formatPath(Text::toT(path + pattern)).c_str(),
	                               FindExInfoBasic,
	                               &data,
	                               FindExSearchNameMatch,
	                               NULL,
	                               0);
	if (hFind != INVALID_HANDLE_VALUE)
	{
		do
		{
			const char* extra = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? "\\" : "";
			const string l_name = Text::fromT(data.cFileName);
			if (l_name != "." && l_name != "..")
			{
				appendToRet(ret, l_name, extra);
			}
		}
		while (FindNextFile(hFind, &data));
		FindClose(hFind);
	}
	else
	{
		//dcassert(0);
#ifndef _CONSOLE
		const string l_error = Util::translateError();
		LogManager::message("File::findFiles error [" + path + "] code:" + l_error);
#endif
	}
	return ret;
}

void FileFindIter::init(const tstring & path)
{
	//WIN32_FIND_DATA l_init = {0};
	//m_data = l_init;
	m_handle = FindFirstFileEx(File::formatPath(path).c_str(),
	                           FindExInfoBasic,
	                           &m_data,
	                           FindExSearchNameMatch,
	                           NULL,
	                           FIND_FIRST_EX_LARGE_FETCH);
	if (m_handle == INVALID_HANDLE_VALUE)
	{
		// dcassert(0);
		// LogManager::message("FileFindIter::init path = " + Text::fromT(path) + " GetLastError() = " + Util::toString(GetLastError()));
	}
	// else
	// {
	//   if(m_data.isLink())
	//   {
	//     FindClose(m_handle);
	//     m_handle = FindFirstFile(File::formatPath(path).c_str(),&m_data);
	//   }
	// }
}

FileFindIter::~FileFindIter()
{
	if (m_handle != INVALID_HANDLE_VALUE)
	{
		FindClose(m_handle);
	}
}

FileFindIter& FileFindIter::operator++()
{
	if (m_handle != INVALID_HANDLE_VALUE)
	{
		if (::FindNextFile(m_handle, &m_data) == FALSE)
		{
			FindClose(m_handle);
			m_handle = INVALID_HANDLE_VALUE;
		}
	}
	return *this;
}

bool FileFindIter::operator!=(const FileFindIter & rhs) const
{
	return m_handle != rhs.m_handle;
}

FileFindIter::DirData::DirData()
{
// TODO   WIN32_FIND_DATA l_init = {0};
// TODO   *this = l_init;
}

string FileFindIter::DirData::getFileName() const
{
	return Text::fromT(cFileName);
}

bool FileFindIter::DirData::isDirectory() const
{
	return (dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) > 0;
}

#ifndef _CONSOLE
bool FileFindIter::DirData::isHidden() const
{
	return ((dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) > 0
	        || (CompatibilityManager::isWine() && cFileName[0] == L'.'));
}
#endif
bool FileFindIter::DirData::isLink() const
{
	return (dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) > 0;
}
int64_t FileFindIter::DirData::getSize() const
{
	return (int64_t)nFileSizeLow | ((int64_t)nFileSizeHigh) << 32;
}

int64_t FileFindIter::DirData::getLastWriteTime() const
{
	return File::convertTime(&ftLastWriteTime);
}


bool FileFindIter::DirData::isSystem() const
{
	return (dwFileAttributes & FILE_ATTRIBUTE_SYSTEM) > 0;
}

bool FileFindIter::DirData::isTemporary() const
{
	return (dwFileAttributes & FILE_ATTRIBUTE_TEMPORARY) > 0;
}

bool FileFindIter::DirData::isVirtual() const
{
	return (dwFileAttributes & FILE_ATTRIBUTE_VIRTUAL) > 0;
}

FILE* dcpp_fopen(const char* filename, const char* mode)
{
	return _wfopen(Text::toT(filename).c_str(), Text::toT(mode).c_str());
}

#else // !_WIN32

#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <sys/stat.h>
#include <unistd.h>
#include <filesystem>
#include <system_error>
#include <chrono>

namespace
{
string flyJoinPath(const string& p_dir, const string& p_name)
{
	if (p_dir.empty() || p_dir == ".")
		return p_dir == "." ? "./" + p_name : p_name;
	if (p_dir.back() == '/')
		return p_dir + p_name;
	return p_dir + "/" + p_name;
}

string flyNormalizePattern(const string& p_pattern)
{
	size_t l_pos = 0;
	while (l_pos < p_pattern.size() && (p_pattern[l_pos] == '/' || p_pattern[l_pos] == '\\'))
		++l_pos;
	string l_res = p_pattern.substr(l_pos);
	if (l_res.empty())
		l_res = "*";
	return l_res;
}

bool flyPatternMatch(const string& p_name, const string& p_pattern)
{
	if (p_pattern.empty() || p_pattern == "*" || p_pattern == "*.*")
		return true;
	// Windows wildcards are case-insensitive; keep POSIX globbing consistent
	// when scanning share directories or looking for *.xml* / *.log file lists.
	return ::fnmatch(p_pattern.c_str(), p_name.c_str(), FNM_CASEFOLD) == 0;
}

void flyFillDirData(const string& p_dir, const string& p_name, FileFindIter::DirData& p_data)
{
	p_data = FileFindIter::DirData();
	p_data.m_fileName = p_name;
	const string l_full = flyJoinPath(p_dir, p_name);
	struct stat l_lst;
	struct stat l_st;
	const bool l_have_lstat = (::lstat(l_full.c_str(), &l_lst) == 0);
	const bool l_have_stat = (::stat(l_full.c_str(), &l_st) == 0);
	p_data.m_isLink = l_have_lstat && S_ISLNK(l_lst.st_mode);
	if (l_have_stat)
	{
		p_data.m_isDirectory = S_ISDIR(l_st.st_mode);
		p_data.m_size = static_cast<int64_t>(l_st.st_size);
		p_data.m_lastWriteTime = static_cast<int64_t>(l_st.st_mtime);
	}
	else if (l_have_lstat)
	{
		p_data.m_isDirectory = S_ISDIR(l_lst.st_mode);
		// A dangling symlink must not expose the length of its target path as a file size.
		p_data.m_size = p_data.m_isLink ? 0 : static_cast<int64_t>(l_lst.st_size);
		p_data.m_lastWriteTime = static_cast<int64_t>(l_lst.st_mtime);
	}
	p_data.m_isHidden = !p_name.empty() && p_name[0] == '.';
}
} // namespace

void File::init(const tstring& p_fileName, int p_access, int p_mode, bool /*p_isAbsolutePath*/)
{
	int l_flags = 0;
	const bool l_read = (p_access & READ) == READ;
	const bool l_write = (p_access & WRITE) == WRITE;
	if (l_read && l_write) l_flags = O_RDWR;
	else if (l_write) l_flags = O_WRONLY;
	else l_flags = O_RDONLY;
	if (p_mode & CREATE)
	{
		l_flags |= O_CREAT;
		// CREATE without OPEN is CREATE_NEW on Windows unless TRUNCATE requests CREATE_ALWAYS.
		if (!(p_mode & OPEN) && !(p_mode & TRUNCATE))
			l_flags |= O_EXCL;
	}
	if (p_mode & TRUNCATE) l_flags |= O_TRUNC;
	const string l_path = Text::fromT(p_fileName);
	m_fd = ::open(l_path.c_str(), l_flags, 0644);
	if (m_fd < 0)
		throw FileException(BaseUtil::translateError(errno) + ": " + l_path);
}

bool File::isOpen() const noexcept { return m_fd >= 0; }
void File::close() noexcept { if (m_fd >= 0) { ::close(m_fd); m_fd = -1; } }

int64_t File::getSize() const noexcept
{
	struct stat l_st; if (m_fd < 0 || ::fstat(m_fd, &l_st) != 0) return -1; return l_st.st_size;
}
void File::setSize(int64_t p_newSize)
{
	if (m_fd < 0 || ::ftruncate(m_fd, p_newSize) != 0) throw FileException(BaseUtil::translateError(errno));
}
int64_t File::getPos() const noexcept { return m_fd < 0 ? -1 : ::lseek(m_fd, 0, SEEK_CUR); }
void File::setPos(int64_t p_pos) { if (m_fd < 0 || ::lseek(m_fd, p_pos, SEEK_SET) == (off_t)-1) throw FileException(BaseUtil::translateError(errno)); }
int64_t File::setEndPos(int64_t p_pos) { const int64_t l_res = ::lseek(m_fd, p_pos, SEEK_END); if (l_res == (off_t)-1) throw FileException(BaseUtil::translateError(errno)); return l_res; }
void File::movePos(int64_t p_pos) { if (m_fd < 0 || ::lseek(m_fd, p_pos, SEEK_CUR) == (off_t)-1) throw FileException(BaseUtil::translateError(errno)); }
void File::setEOF() { const int64_t l_pos = getPos(); if (l_pos >= 0) setSize(l_pos); }

size_t File::read(void* p_buf, size_t& p_len)
{
	if (m_fd < 0) throw FileException("File not open");
	const ssize_t l_read = ::read(m_fd, p_buf, p_len);
	if (l_read < 0) throw FileException(BaseUtil::translateError(errno));
	p_len = static_cast<size_t>(l_read);
	return p_len;
}
size_t File::write(const void* p_buf, size_t p_len)
{
	if (m_fd < 0) throw FileException("File not open");
	const ssize_t l_written = ::write(m_fd, p_buf, p_len);
	if (l_written < 0) throw FileException(BaseUtil::translateError(errno));
	if (static_cast<size_t>(l_written) != p_len) throw FileException("Incomplete write");
	return static_cast<size_t>(l_written);
}
size_t File::flushBuffers(bool /*p_force*/) { if (m_fd >= 0) ::fsync(m_fd); return 0; }

int64_t File::getLastWriteTime() const noexcept
{
	struct stat l_st; if (m_fd < 0 || ::fstat(m_fd, &l_st) != 0) return 0; return static_cast<int64_t>(l_st.st_mtime);
}

uint64_t File::convertTime(uint64_t p_time) { return p_time; }

void File::copyFile(const tstring& p_src, const tstring& p_target)
{
	std::error_code l_ec;
	std::filesystem::copy_file(Text::fromT(p_src), Text::fromT(p_target), std::filesystem::copy_options::overwrite_existing, l_ec);
	if (l_ec) throw FileException(l_ec.message());
}
bool File::renameFile(const tstring& p_source, const tstring& p_target)
{
	std::error_code l_ec;
	std::filesystem::rename(Text::fromT(p_source), Text::fromT(p_target), l_ec);
	if (!l_ec)
		return true;
	// Match the Windows implementation: fall back to copy + delete (also works across filesystems).
	copyFile(p_source, p_target);
	return deleteFileT(p_source);
}
bool File::deleteFileT(const tstring& p_fileName) noexcept
{
	return ::unlink(Text::fromT(p_fileName).c_str()) == 0;
}

int64_t File::getSize(const tstring& p_fileName) noexcept
{
	struct stat l_st;
	if (::stat(Text::fromT(p_fileName).c_str(), &l_st) != 0)
		return -1;
	return static_cast<int64_t>(l_st.st_size);
}
int64_t File::getTimeStamp(const string& p_fileName)
{
	struct stat l_st;
	if (::stat(p_fileName.c_str(), &l_st) != 0)
		throw FileException(BaseUtil::translateError(errno) + ": " + p_fileName);
	// Keep the Unix seconds used by getLastWriteTime()/isExist() on POSIX.
	return static_cast<int64_t>(l_st.st_mtime);
}
void File::setTimeStamp(const string& p_fileName, const uint64_t p_stamp)
{
	struct timespec l_times[2];
	l_times[0].tv_sec = static_cast<time_t>(p_stamp);
	l_times[0].tv_nsec = 0;
	l_times[1] = l_times[0];
	if (::utimensat(AT_FDCWD, p_fileName.c_str(), l_times, 0) != 0)
		throw FileException(BaseUtil::translateError(errno) + ": " + p_fileName);
}

bool File::isExist(const tstring& p_fileName) noexcept
{
	struct stat l_st;
	return ::lstat(Text::fromT(p_fileName).c_str(), &l_st) == 0;
}
bool File::isExist(const tstring& p_filename, int64_t& p_outFileSize, int64_t& p_outFiletime, bool& p_is_link)
{
	const string l_path = Text::fromT(p_filename);
	struct stat l_lst;
	if (::lstat(l_path.c_str(), &l_lst) != 0)
		return false;
	p_is_link = S_ISLNK(l_lst.st_mode);
	struct stat l_st;
	const struct stat* l_ref = &l_lst;
	if (::stat(l_path.c_str(), &l_st) == 0)
		l_ref = &l_st;
	p_outFileSize = p_is_link ? 0 : static_cast<int64_t>(l_ref->st_size);
	p_outFiletime = static_cast<int64_t>(l_ref->st_mtime);
	return true;
}

void File::ensureDirectory(const tstring& p_dir)
{
	// Mirror the Windows implementation: create every parent directory up to
	// the last separator, but never the final path component itself unless the
	// path ends with a separator. The function is also called with full file
	// paths (logs, downloads, certificates) and must not create a directory
	// with the file name.
	const string l_path = Text::fromT(p_dir);
	size_t l_pos = l_path.find_first_of("/\\");
	if (l_pos == string::npos)
		return;
	while (l_pos != string::npos)
	{
		std::error_code l_ec;
		std::filesystem::create_directories(l_path.substr(0, l_pos + 1), l_ec);
		l_pos = l_path.find_first_of("/\\", l_pos + 1);
	}
}
void File::addTrailingSlash(string& p_path)
{
	if (!p_path.empty() && p_path.back() != '/' && p_path.back() != '\\') p_path += '/';
}

string File::formatPath(const string& p_path, bool /*p_is_force_unc*/)
{
	return p_path;
}
tstring File::formatPath(const tstring& p_path, bool /*p_is_force_unc*/)
{
	return p_path;
}

string File::read(size_t p_len)
{
	string l_s(p_len, 0); size_t l_x = read(&l_s[0], p_len); if (l_x != p_len) l_s.resize(l_x); return l_s;
}
string File::read()
{
	setPos(0);
	const int64_t l_sz = getSize(); if (l_sz <= 0) return string(); return read(static_cast<size_t>(l_sz));
}

StringList File::findFiles(const string& p_path, const string& p_pattern, bool p_append_path /* = true */)
{
	StringList l_ret;
	string l_base = p_path;
	if (p_append_path)
		AppendPathSeparator(l_base);
	const string l_pattern = flyNormalizePattern(p_pattern);
	std::error_code l_ec;
	std::filesystem::directory_iterator l_it(p_path, l_ec);
	const std::filesystem::directory_iterator l_end;
	while (!l_ec && l_it != l_end)
	{
		const auto& l_path = l_it->path();
		const string l_name = l_path.filename().string();
		if (flyPatternMatch(l_name, l_pattern))
		{
			std::error_code l_dir_ec;
			const bool l_is_dir = l_it->is_directory(l_dir_ec);
			const char* l_extra = (!l_dir_ec && l_is_dir) ? "/" : "";
			if (p_append_path)
				l_ret.push_back(l_base + l_name + l_extra);
			else
				l_ret.push_back(l_name + l_extra);
		}
		l_it.increment(l_ec);
	}
	return l_ret;
}
void File::deleteFiles(const string& p_path, const string& p_pattern)
{
	const string l_pattern = flyNormalizePattern(p_pattern);
	std::error_code l_ec;
	std::filesystem::directory_iterator l_it(p_path, l_ec);
	const std::filesystem::directory_iterator l_end;
	while (!l_ec && l_it != l_end)
	{
		const auto& l_path = l_it->path();
		const string l_name = l_path.filename().string();
		if (flyPatternMatch(l_name, l_pattern))
		{
			std::error_code l_status_ec;
			const auto l_status = l_it->symlink_status(l_status_ec);
			if (!l_status_ec && l_status.type() != std::filesystem::file_type::directory)
			{
				std::error_code l_remove_ec;
				std::filesystem::remove(l_path, l_remove_ec);
			}
		}
		l_it.increment(l_ec);
	}
}
uint64_t File::calcFilesSize(const string& p_path, const string& p_pattern)
{
	uint64_t l_res = 0;
	const string l_pattern = flyNormalizePattern(p_pattern);
	std::error_code l_ec;
	std::filesystem::directory_iterator l_it(p_path, l_ec);
	const std::filesystem::directory_iterator l_end;
	while (!l_ec && l_it != l_end)
	{
		const auto& l_path = l_it->path();
		const string l_name = l_path.filename().string();
		if (flyPatternMatch(l_name, l_pattern))
		{
			std::error_code l_status_ec;
			const auto l_status = l_it->symlink_status(l_status_ec);
			if (!l_status_ec && l_status.type() != std::filesystem::file_type::directory)
			{
				std::error_code l_size_ec;
				const auto l_size = l_it->file_size(l_size_ec);
				if (!l_size_ec)
					l_res += static_cast<uint64_t>(l_size);
			}
		}
		l_it.increment(l_ec);
	}
	return l_res;
}
uint64_t File::currentTime()
{
	using namespace std::chrono;
	return static_cast<uint64_t>(duration_cast<seconds>(system_clock::now().time_since_epoch()).count());
}

#ifdef _DEBUG
string File::getRealPath() const { return string(); }
#endif

#ifndef _CONSOLE
size_t File::bz2CompressFile(const wstring& /*p_file*/, const wstring& /*p_file_bz2*/) { return 0; }
#endif

const FileFindIter FileFindIter::end;

FileFindIter::~FileFindIter()
{
	auto* l_dir = static_cast<DIR*>(m_handle);
	if (l_dir) ::closedir(l_dir);
}

void FileFindIter::init(const tstring& p_path)
{
	m_handle = nullptr;
	m_isSingle = false;
	m_basePath.clear();
	m_pattern.clear();
	m_data = DirData();

	string l_path = Text::fromT(p_path);
	if (l_path.empty())
		return;

	// A path ending with a separator lists the content of the directory, like "dir/*".
	if (l_path.back() == '/' || l_path.back() == '\\')
	{
		while (!l_path.empty() && (l_path.back() == '/' || l_path.back() == '\\'))
			l_path.pop_back();
		if (l_path.empty())
			l_path = "/";
		m_basePath = l_path;
		m_pattern = "*";
	}
	else
	{
		const size_t l_sep = l_path.find_last_of("/\\");
		if (l_sep == string::npos)
		{
			m_basePath = ".";
			m_pattern = l_path;
		}
		else
		{
			m_basePath = l_path.substr(0, l_sep);
			if (m_basePath.empty())
				m_basePath = "/";
			m_pattern = l_path.substr(l_sep + 1);
		}
	}
	if (m_pattern.empty())
		m_pattern = "*";

	if (m_pattern.find_first_of("*?[") != string::npos)
	{
		DIR* l_dir = ::opendir(m_basePath.c_str());
		m_handle = l_dir;
		if (!l_dir)
			return;
		++(*this);
		return;
	}

	// No wildcard: FindFirstFile-like semantics return the item itself, if it exists.
	const string l_full = flyJoinPath(m_basePath, m_pattern);
	struct stat l_st;
	if (::lstat(l_full.c_str(), &l_st) != 0)
		return;
	flyFillDirData(m_basePath, m_pattern, m_data);
	m_isSingle = true;
}

FileFindIter& FileFindIter::operator++()
{
	if (m_isSingle)
	{
		m_isSingle = false;
		m_data = DirData();
		return *this;
	}
	auto* l_dir = static_cast<DIR*>(m_handle);
	if (!l_dir)
		return *this;
	for (;;)
	{
		dirent* l_ent = ::readdir(l_dir);
		if (!l_ent)
		{
			::closedir(l_dir);
			m_handle = nullptr;
			m_data = DirData();
			return *this;
		}
		const string l_name = l_ent->d_name;
		if (l_name == "." || l_name == "..")
			continue;
		if (!flyPatternMatch(l_name, m_pattern))
			continue;
		flyFillDirData(m_basePath, l_name, m_data);
		return *this;
	}
}

bool FileFindIter::operator!=(const FileFindIter& p_rhs) const
{
	return m_handle != p_rhs.m_handle || m_isSingle != p_rhs.m_isSingle;
}

FileFindIter::DirData::DirData() {}

string FileFindIter::DirData::getFileName() const { return m_fileName; }
bool FileFindIter::DirData::isDirectory() const { return m_isDirectory; }
bool FileFindIter::DirData::isHidden() const { return m_isHidden; }
bool FileFindIter::DirData::isLink() const { return m_isLink; }
int64_t FileFindIter::DirData::getSize() const { return m_size; }
int64_t FileFindIter::DirData::getLastWriteTime() const { return m_lastWriteTime; }
bool FileFindIter::DirData::isSystem() const { return false; }
bool FileFindIter::DirData::isTemporary() const { return false; }
bool FileFindIter::DirData::isVirtual() const { return false; }

FILE* dcpp_fopen(const char* p_filename, const char* p_mode)
{
	return fopen(p_filename, p_mode);
}

#endif // _WIN32
