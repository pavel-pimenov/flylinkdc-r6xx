// Local smoke test for client/FlyHttp.cpp against embedded cpp-httplib server.
#include <httplib.h>
#include "FlyHttp.h"

#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>

namespace
{
	int g_failures = 0;

	void check(bool p_condition, const std::string& p_message)
	{
		if (!p_condition)
		{
			std::cerr << "FAIL: " << p_message << '\n';
			++g_failures;
		}
		else
		{
			std::cout << "OK: " << p_message << '\n';
		}
	}
}

int main()
{
	httplib::Server l_server;
	l_server.Get("/hello", [](const httplib::Request& p_req, httplib::Response& p_res) {
		p_res.set_header("X-Fly-Test", "from-server");
		p_res.set_content("hello:" + p_req.get_header_value("User-Agent"), "text/plain");
	});
	l_server.Post("/echo", [](const httplib::Request& p_req, httplib::Response& p_res) {
		p_res.set_header("X-Fly-Echo", p_req.get_header_value("X-Fly-Echo"));
		p_res.set_content(p_req.body, "application/octet-stream");
	});
	l_server.Get("/slow", [](const httplib::Request&, httplib::Response& p_res) {
		std::this_thread::sleep_for(std::chrono::milliseconds(1500));
		p_res.set_content("too-late", "text/plain");
	});

	const int l_port = l_server.bind_to_any_port("127.0.0.1");
	check(l_port > 0, "server bound to ephemeral port");
	if (l_port <= 0) return 1;

	std::thread l_thread([&] { l_server.listen_after_bind(); });

	const std::string l_base = "http://127.0.0.1:" + std::to_string(l_port);
	FlyHttp::Options l_opts;
	l_opts.m_userAgent = "FlylinkDC++/test";
	l_opts.m_is_no_cache = true;
	l_opts.m_response_headers = {"X-Fly-Test", "Content-Length"};

	const auto l_get = FlyHttp::get(l_base + "/hello", l_opts);
	check(l_get.isOk(), "GET /hello status 200");
	check(std::string(l_get.m_body.begin(), l_get.m_body.end()) == "hello:FlylinkDC++/test", "GET body + User-Agent");
	check(l_get.m_headers.at("x-fly-test") == "from-server", "GET custom response header");

	const std::string l_payload = "{\"fly\":\"server\"}";
	std::vector<std::pair<std::string, std::string>> l_headers = {{"X-Fly-Echo", "echo-value"}};
	const auto l_post = FlyHttp::post(l_base + "/echo", l_payload, "application/json", l_headers, l_opts);
	check(l_post.isOk(), "POST /echo status 200");
	check(std::string(l_post.m_body.begin(), l_post.m_body.end()) == l_payload, "POST body echoed");

	size_t l_chunks = 0;
	const auto l_cancel = FlyHttp::get(l_base + "/hello", l_opts, [&](size_t) {
		++l_chunks;
		return false;
	});
	check(l_cancel.m_error == "isUserCancel!", "GET cancellation via ChunkCallback");
	check(l_chunks == 1, "ChunkCallback called once before cancel");

	FlyHttp::Options l_short_timeout;
	l_short_timeout.m_io_timeout_ms = 200;
	const auto l_timeout = FlyHttp::get(l_base + "/slow", l_short_timeout);
	check(!l_timeout.isOk() && !l_timeout.m_error.empty(), "GET read timeout");

	const auto l_bad = FlyHttp::get("ftp://example.com/file");
	check(!l_bad.isOk(), "invalid scheme rejected");

	l_server.stop();
	l_thread.join();
	std::cout << (g_failures ? "TESTS FAILED: " : "ALL TESTS PASSED: ") << g_failures << " failure(s)\n";
	return g_failures ? 1 : 0;
}
