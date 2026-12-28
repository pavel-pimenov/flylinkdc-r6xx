/*
 * Cross-platform HTTP client adapter based on cpp-httplib.
 * Replaces WinInet usage in FlylinkDC++ (GET downloads and fly-server POST).
 */

#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace FlyHttp
{
	struct Options
	{
		std::string m_userAgent;
		uint32_t m_connect_timeout_ms = 0;
		uint32_t m_io_timeout_ms = 0;
		bool m_is_no_cache = false;
		bool m_is_follow_location = true;
		std::string m_proxy_host;
		int m_proxy_port = 0;
		// Response header names to collect (case-insensitive in httplib).
		std::vector<std::string> m_response_headers;
	};

	struct Response
	{
		int m_status = 0;
		std::vector<unsigned char> m_body;
		std::string m_error;
		std::map<std::string, std::string> m_headers;

		bool isOk() const { return m_status >= 200 && m_status < 300 && m_error.empty(); }
	};

	// Return false from the callback to cancel the transfer.
	using ChunkCallback = std::function<bool(size_t)>;

	bool parseUrl(const std::string& p_url, std::string& p_scheme, std::string& p_host,
		int& p_port, std::string& p_target);

	Response get(const std::string& p_url, const Options& p_options = Options(),
		const ChunkCallback& p_onChunk = nullptr);

	Response post(const std::string& p_url, const std::string& p_body,
		const std::string& p_content_type,
		const std::vector<std::pair<std::string, std::string>>& p_headers = {},
		const Options& p_options = Options());
}
