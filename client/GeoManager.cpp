/*
 * Copyright (C) 2001-2021 Jacek Sieka, arnetheduck on gmail point com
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
#include "GeoManager.h"

#include "GeoIP.h"
#include "Util.h"

namespace dcpp {

void GeoManager::init() {
	std::lock_guard<std::mutex> l_lock(m_cs);
	m_geo = std::make_unique<GeoIP>(getDbPath());
}

void GeoManager::update() {
	std::lock_guard<std::mutex> l_lock(m_cs);
	if (m_geo) {
		m_geo->update();
		//m_geo->rebuild();
	}
}

void GeoManager::close() {
	std::lock_guard<std::mutex> l_lock(m_cs);
	m_geo.reset();
}

string GeoManager::getCountry(const string& p_ip) const {
	if (p_ip.empty()) {
		return Util::emptyString;
	}
	
	std::lock_guard<std::mutex> l_lock(m_cs);
	if (m_geo) {
		return m_geo->getCountry(p_ip);
	}
	
	return Util::emptyString;
}

string GeoManager::getDbPath() {
	return Util::getConfigPath() + "GeoLite2-Country.mmdb";
}

} // namespace dcpp
