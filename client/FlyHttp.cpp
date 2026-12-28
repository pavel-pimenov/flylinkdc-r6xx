#include "FlyHttp.h"

#ifndef CPPHTTPLIB_OPENSSL_SUPPORT
#define CPPHTTPLIB_OPENSSL_SUPPORT
#endif
#include <httplib.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <string>

namespace
{
	std::string toLower(const std::string& p_value)
	{
		std::string l_result = p_value;
		std::transform(l_result.begin(), l_result.end(), l_result.begin(),
			[](unsigned char p_c) { return static_cast<char>(std::tolower(p_c)); });
		return l_result;
	}

	bool parsePort(const std::string& p_value, int& p_port)
	{
		if (p_value.empty() || p_value.size() > 5) return false;
		int l_port = 0;
		for (const char l_c : p_value)
		{
			if (l_c < '0' || l_c > '9') return false;
			l_port = l_port * 10 + (l_c - '0');
		}
		if (l_port < 1 || l_port > 65535) return false;
		p_port = l_port;
		return true;
	}

	httplib::Client makeClient(const std::string& p_scheme, const std::string& p_host,
		int p_port, const FlyHttp::Options& p_options, httplib::Headers& p_headers)
	{
		if (!p_options.m_userAgent.empty())
			p_headers.emplace("User-Agent", p_options.m_userAgent);
		if (p_options.m_is_no_cache)
		{
			p_headers.emplace("Cache-Control", "no-cache");
			p_headers.emplace("Pragma", "no-cache");
		}
		const std::string l_host = p_host.find(':') != std::string::npos ? "[" + p_host + "]" : p_host;
		httplib::Client l_client(p_scheme + "://" + l_host + ":" + std::to_string(p_port));
		l_client.set_default_headers(p_headers);
		l_client.set_keep_alive(false);
		l_client.set_follow_location(p_options.m_is_follow_location);
		l_client.set_decompress(true);
		if (p_options.m_connect_timeout_ms > 0)
			l_client.set_connection_timeout(std::chrono::milliseconds(p_options.m_connect_timeout_ms));
		if (p_options.m_io_timeout_ms > 0)
		{
			const auto l_io_timeout = std::chrono::milliseconds(p_options.m_io_timeout_ms);
			l_client.set_read_timeout(l_io_timeout);
			l_client.set_write_timeout(l_io_timeout);
		}
		if (!p_options.m_proxy_host.empty())
			l_client.set_proxy(p_options.m_proxy_host,
				p_options.m_proxy_port > 0 ? p_options.m_proxy_port : 8080);
		if (p_scheme == "https")
		{
			l_client.enable_server_certificate_verification(true);
			l_client.enable_server_hostname_verification(true);
		}
		return l_client;
	}

	void collectHeaders(const httplib::Response& p_res,
		const std::vector<std::string>& p_names, FlyHttp::Response& p_out)
	{
		for (const auto& l_name : p_names)
		{
			if (l_name.empty()) continue;
			p_out.m_headers[toLower(l_name)] = p_res.get_header_value(l_name);
		}
	}
}

namespace FlyHttp
{
	bool parseUrl(const std::string& p_url, std::string& p_scheme, std::string& p_host,
		int& p_port, std::string& p_target)
	{
		const auto l_scheme_end = p_url.find("://");
		if (l_scheme_end == std::string::npos) return false;
		p_scheme = toLower(p_url.substr(0, l_scheme_end));
		if (p_scheme != "http" && p_scheme != "https") return false;

		const auto l_auth_start = l_scheme_end + 3;
		const auto l_auth_end = p_url.find_first_of("/?#", l_auth_start);
		std::string l_authority = p_url.substr(l_auth_start,
			l_auth_end == std::string::npos ? std::string::npos : l_auth_end - l_auth_start);
		const auto l_at = l_authority.rfind('@');
		if (l_at != std::string::npos) l_authority = l_authority.substr(l_at + 1);

		p_port = (p_scheme == "https") ? 443 : 80;
		if (l_authority.empty()) return false;
		if (l_authority.front() == '[')
		{
			const auto l_close = l_authority.find(']');
			if (l_close == std::string::npos || l_close == 1) return false;
			p_host = l_authority.substr(1, l_close - 1);
			if (l_close + 1 < l_authority.size())
			{
				if (l_authority[l_close + 1] != ':') return false;
				if (!parsePort(l_authority.substr(l_close + 2), p_port)) return false;
			}
		}
		else
		{
			const auto l_colon = l_authority.rfind(':');
			if (l_colon != std::string::npos)
			{
				if (!parsePort(l_authority.substr(l_colon + 1), p_port)) return false;
				l_authority.resize(l_colon);
			}
			p_host = std::move(l_authority);
		}
		if (p_host.empty()) return false;

		p_target = (l_auth_end == std::string::npos) ? "/" : p_url.substr(l_auth_end);
		if (p_target.empty()) p_target = "/";
		return true;
	}

	Response get(const std::string& p_url, const Options& p_options, const ChunkCallback& p_onChunk)
	{
		Response l_res;
		std::string l_scheme;
		std::string l_host;
		int l_port = 0;
		std::string l_target;
		if (!parseUrl(p_url, l_scheme, l_host, l_port, l_target))
		{
			l_res.m_error = "Invalid URL: " + p_url;
			return l_res;
		}
		httplib::Headers l_headers;
		auto l_client = makeClient(l_scheme, l_host, l_port, p_options, l_headers);
		bool l_is_cancel = false;
		const auto l_result = l_client.Get(l_target,
			[&](const httplib::Response& p_res) -> bool
			{
				l_res.m_status = p_res.status;
				collectHeaders(p_res, p_options.m_response_headers, l_res);
				return true;
			},
			[&](const char* p_data, size_t p_len) -> bool
			{
				const auto l_offset = l_res.m_body.size();
				l_res.m_body.resize(l_offset + p_len);
				if (p_len > 0)
					std::memcpy(l_res.m_body.data() + l_offset, p_data, p_len);
				if (p_onChunk && !p_onChunk(p_len))
				{
					l_is_cancel = true;
					return false;
				}
				return true;
			});
		if (l_is_cancel)
		{
			l_res.m_error = "isUserCancel!";
			l_res.m_body.clear();
			return l_res;
		}
		if (!l_result)
		{
			l_res.m_error = httplib::to_string(l_result.error());
			l_res.m_body.clear();
			return l_res;
		}
		if (l_res.m_status < 200 || l_res.m_status >= 300)
		{
			l_res.m_error = "HTTP " + std::to_string(l_res.m_status);
		}
		return l_res;
	}

	Response post(const std::string& p_url, const std::string& p_body,
		const std::string& p_content_type,
		const std::vector<std::pair<std::string, std::string>>& p_headers,
		const Options& p_options)
	{
		Response l_res;
		std::string l_scheme;
		std::string l_host;
		int l_port = 0;
		std::string l_target;
		if (!parseUrl(p_url, l_scheme, l_host, l_port, l_target))
		{
			l_res.m_error = "Invalid URL: " + p_url;
			return l_res;
		}
		httplib::Headers l_req_headers;
		for (const auto& l_header : p_headers)
			l_req_headers.emplace(l_header.first, l_header.second);
		auto l_client = makeClient(l_scheme, l_host, l_port, p_options, l_req_headers);
		const auto l_result = l_client.Post(l_target, l_req_headers, p_body, p_content_type);
		if (!l_result)
		{
			l_res.m_error = httplib::to_string(l_result.error());
			return l_res;
		}
		l_res.m_status = l_result->status;
		l_res.m_body.assign(l_result->body.begin(), l_result->body.end());
		if (l_res.m_status < 200 || l_res.m_status >= 300)
			l_res.m_error = "HTTP " + std::to_string(l_res.m_status);
		return l_res;
	}
}
