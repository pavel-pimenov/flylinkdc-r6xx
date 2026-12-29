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
//#include "SearchResult.h"
#include "UploadManager.h"
#include "User.h"
#include "ClientManager.h"
#include "Client.h"
#include "CFlylinkDBManager.h"
#include "ShareManager.h"
#include "QueueManager.h"

SearchResultBaseTTH::SearchResultBaseTTH(Types aType, int64_t aSize, const string& aFile, const TTHValue& aTTH, uint8_t aSlots /* = 0 */, uint8_t aFreeSlots /* = 0 */):
	m_file(aFile),
	m_size(aSize),
	m_tth(aTTH),
	m_slots(aSlots),
	m_freeSlots(aFreeSlots),
	m_type(aType)
{
}

void SearchResultBaseTTH::initSlot()
{
	const int l_slots     = UploadManager::getSlots();
	const int l_freeSlots = UploadManager::getFreeSlots();
	m_slots     = static_cast<uint8_t>(l_slots < 0 ? 0 : (l_slots > 255 ? 255 : l_slots));
	m_freeSlots = static_cast<uint8_t>(l_freeSlots < 0 ? 0 : (l_freeSlots > 255 ? 255 : l_freeSlots));
}

string SearchResultBaseTTH::toSR(const Client& c) const
{
	// File:        "$SR %s %s%c%s %d/%d%c%s (%s)|"
	// Directory:   "$SR %s %s %d/%d%c%s (%s)|"
	string tmp;
	tmp.reserve(128 + getFile().size());
	tmp.append("$SR ", 4);
	tmp.append(Text::fromUtf8(c.getMyNick(), c.getEncoding()));
	tmp.append(1, ' ');
	const string acpFile = Text::fromUtf8(getFile(), c.getEncoding());
	if (m_type == TYPE_FILE)
	{
		tmp.append(acpFile);
		tmp.append(1, '\x05');
		tmp.append(Util::toString(getSize()));
	}
	else
	{
		tmp.append(acpFile, 0, acpFile.length() - 1);
	}
	//dcassert(getFreeSlots() != 0 && getSlots() != 0);
	tmp.append(1, ' ');
	tmp.append(Util::toString(getFreeSlots()));
	tmp.append(1, '/');
	tmp.append(Util::toString(getSlots()));
	tmp.append(1, '\x05');
	tmp.append(g_tth + getTTH().toBase32());
	tmp.append(" (", 2);
	tmp.append(c.getIpPort());
	tmp.append(")|", 2);
	return tmp;
}
void SearchResultBaseTTH::toRES(AdcCommand& cmd, char p_type) const
{
	cmd.addParam("SI", Util::toString(getSize()));
	cmd.addParam("SL", Util::toString(getFreeSlots()));
	cmd.addParam("FN", Util::toAdcFile(getFile()));
	cmd.addParam("TR", getTTH().toBase32());
}

SearchResult::SearchResult(Types aType, int64_t aSize, const string& aFile, const TTHValue& aTTH, uint32_t aToken) :
	SearchResultCore(aType, aSize, aFile, aTTH),
	m_search_user(ClientManager::getMe_UseOnlyForNonHubSpecifiedTasks()),
	m_is_tth_remembrance(false),
	m_is_tth_download(false),
	m_is_virus(false),
	m_is_tth_check(false),
	m_token(aToken),
	m_virus_level(0),
	m_is_tth_queue(false)
{
	initSlot();
	m_is_tth_share = aType == TYPE_FILE; // Constructor for ShareManager
}

SearchResult::SearchResult(const UserPtr& aUser, Types aType, uint8_t aSlots, uint8_t aFreeSlots,
                           int64_t aSize, const string& aFile, const string& aHubName,
                           const string& aHubURL, const boost::asio::ip::address_v4& aIP4, const TTHValue& aTTH, uint32_t aToken) :
	SearchResultCore(aType, aSize, aFile, aTTH, aSlots, aFreeSlots),
	m_hubName(aHubName),
	m_hubURL(aHubURL),
	m_search_user(aUser),
	m_search_ip4(aIP4),
	m_token(aToken),
	m_is_tth_share(false),
	m_is_tth_remembrance(false),
	m_is_tth_download(false),
	m_is_virus(false),
	m_is_tth_check(false),
	m_virus_level(0),
	m_is_tth_queue(false)
{
	if (m_search_user)
	{
		m_search_nicks = Util::toString(ClientManager::getNicks(m_search_user->getCID(), getHubUrl(), false));
	}
}

void SearchResult::calcP2PGuard()
{
#ifdef FLYLINKDC_USE_P2P_GUARD
	if (m_is_p2p_guard_calc == false)
	{
		if (m_search_ip4.to_ulong())
		{
			m_p2p_guard_text = CFlylinkDBManager::getInstance()->is_p2p_guard(m_search_ip4.to_ulong());
			m_is_p2p_guard_calc = true;
		}
	}
#endif
}

void SearchResult::calcHubName()
{
	if (m_hubName.empty() && getUser())
	{
		const StringList names = ClientManager::getHubNames(getUser()->getCID(), BaseUtil::emptyString);
		m_hubName = names.empty() ? STRING(OFFLINE) : Util::toString(names);
	}
}
void SearchResult::checkTTH()
{
	if (m_is_tth_check == false)
	{
		if (m_type == TYPE_FILE)
		{
			m_is_tth_share = ShareManager::isTTHShared(getTTH());
			if (m_is_tth_share == false)
			{
				const auto l_status_file = CFlylinkDBManager::getInstance()->get_status_file(getTTH());
				if (l_status_file & CFlylinkDBManager::PREVIOUSLY_DOWNLOADED)
					m_is_tth_download = true;
				if (l_status_file & CFlylinkDBManager::VIRUS_FILE_KNOWN)
					m_is_virus = true;
				if (l_status_file & CFlylinkDBManager::PREVIOUSLY_BEEN_IN_SHARE)
					m_is_tth_remembrance = true;
				if (QueueManager::is_queue_tth(getTTH()))
					m_is_tth_queue = true;
			}
			else
				m_is_tth_remembrance = true;
		}
		m_is_tth_check = true;
	}
}

string SearchResult::getFilePath() const
{
	// getFile() is a DC protocol path (NMDC/ADC normalized) that uses '\\' separators.
	const string& l_file = getFile();
	const string::size_type i = l_file.rfind('\\');
	if (getType() == TYPE_FILE)
	{
		return (i != string::npos) ? l_file.substr(0, i + 1) : BaseUtil::emptyString;
	}
	// For directories return the directory path itself (including trailing separator when present).
	return (i != string::npos) ? l_file.substr(0, i + 1) : l_file;
}

string SearchResult::getFileName() const
{
	const string& l_file = getFile();
	if (getType() == TYPE_FILE)
	{
		const string::size_type i = l_file.rfind('\\');
		return (i != string::npos) ? l_file.substr(i + 1) : l_file;
	}

	if (l_file.size() < 2)
		return l_file;

	const string::size_type i = l_file.rfind('\\', l_file.length() - 2);
	if (i == string::npos)
		return l_file;

	return l_file.substr(i + 1);
}
