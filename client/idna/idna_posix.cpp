// POSIX implementation of the IDNA C interface (client/idna/idna.h).
// Uses UTF-8 input (ACP == UTF-8 on POSIX) and the vendored punycode codec.
// Windows builds continue to use client/idna/idna.cpp.

#include "stdinc.h"

#include "idna.h"
#include "punycode.h"

#include <cstring>
#include <string>
#include <vector>

#ifdef IDNA_DEBUG_ENABLED
int _idna_errno = 0;
int _idna_winnls_errno = 0;

const char* IDNA_strerror(int p_err)
{
	switch (p_err)
	{
	case IDNAERR_OK: return "success";
	case IDNAERR_NOT_INIT: return "not initialized";
	case IDNAERR_PUNYCODE_BASE: return "punycode base error";
	case IDNAERR_PUNYCODE_BAD_INPUT: return "punycode bad input";
	case IDNAERR_PUNYCODE_BIG_OUTBUF: return "punycode output buffer too small";
	case IDNAERR_PUNYCODE_OVERFLOW: return "punycode overflow";
	case IDNAERR_PUNY_ENCODE: return "punycode encode error";
	default: return "idna error";
	}
}
#endif

namespace
{
	uint32_t simpleCaseFold(uint32_t p_cp)
	{
		if (p_cp >= 'A' && p_cp <= 'Z') return p_cp + 0x20;
		if (p_cp >= 0x00C0 && p_cp <= 0x00DE && p_cp != 0x00D7) return p_cp + 0x20;
		if (p_cp == 0x0178) return 0x00FF;
		if (p_cp >= 0x0391 && p_cp <= 0x03AB && p_cp != 0x03A2) return p_cp + 0x20;
		if (p_cp == 0x03C2) return 0x03C3; // final sigma
		if (p_cp >= 0x0410 && p_cp <= 0x042F) return p_cp + 0x20;
		if (p_cp >= 0x0400 && p_cp <= 0x040F) return p_cp + 0x50;
		if (p_cp >= 0x0450 && p_cp <= 0x045F) return p_cp; // already lowercase
		if (p_cp >= 0x0430 && p_cp <= 0x044F) return p_cp;
		if (p_cp >= 0x0100 && p_cp <= 0x012F && (p_cp % 2 == 0)) return p_cp + 1;
		if (p_cp >= 0x0132 && p_cp <= 0x0137 && (p_cp % 2 == 0)) return p_cp + 1;
		if (p_cp >= 0x014A && p_cp <= 0x0177 && (p_cp % 2 == 0)) return p_cp + 1;
		return p_cp;
	}

	bool decodeUtf8Label(const std::string& p_label, std::vector<DWORD>& p_out)
	{
		p_out.clear();
		const size_t l_size = p_label.size();
		for (size_t i = 0; i < l_size; )
		{
			const unsigned char l_b0 = static_cast<unsigned char>(p_label[i]);
			uint32_t l_cp = 0;
			size_t l_len = 0;
			if (l_b0 < 0x80) { l_cp = l_b0; l_len = 1; }
			else if ((l_b0 & 0xE0) == 0xC0) { l_cp = l_b0 & 0x1F; l_len = 2; }
			else if ((l_b0 & 0xF0) == 0xE0) { l_cp = l_b0 & 0x0F; l_len = 3; }
			else if ((l_b0 & 0xF8) == 0xF0) { l_cp = l_b0 & 0x07; l_len = 4; }
			else return false;

			if (i + l_len > l_size) return false;
			for (size_t j = 1; j < l_len; ++j)
			{
				const unsigned char l_bj = static_cast<unsigned char>(p_label[i + j]);
				if ((l_bj & 0xC0) != 0x80) return false;
				l_cp = (l_cp << 6) | (l_bj & 0x3F);
			}
			i += l_len;
			p_out.push_back(static_cast<DWORD>(simpleCaseFold(l_cp)));
		}
		return true;
	}

	bool encodeLabelToAce(const std::string& p_label, std::string& p_ace)
	{
		p_ace = p_label;
		if (p_ace.empty()) return true;

		bool l_isAscii = true;
		for (unsigned char l_c : p_label)
		{
			if (l_c >= 0x80) { l_isAscii = false; break; }
		}
		if (l_isAscii)
		{
			for (char& l_c : p_ace)
				if (l_c >= 'A' && l_c <= 'Z') l_c = static_cast<char>(l_c + ('a' - 'A'));
			return p_ace.size() <= 63;
		}

		std::vector<DWORD> l_cps;
		if (!decodeUtf8Label(p_label, l_cps) || l_cps.empty()) return false;

		char l_buf[512];
		size_t l_outLen = sizeof(l_buf);
		if (punycode_encode(l_cps.size(), l_cps.data(), nullptr, &l_outLen, l_buf) != punycode_success)
			return false;

		p_ace.assign("xn--");
		p_ace.append(l_buf, l_outLen);
		return p_ace.size() <= 63;
	}

	bool convertDomain(char* p_name, size_t* p_size, bool p_toAce)
	{
		if (!p_name || !p_size) return false;
		const size_t l_capacity = *p_size;
		if (l_capacity == 0) return false;

		const std::string l_input(p_name);
		std::string l_result;
		size_t l_pos = 0;
		while (l_pos <= l_input.size())
		{
			size_t l_dot = l_input.find('.', l_pos);
			if (l_dot == std::string::npos) l_dot = l_input.size();
			std::string l_label = l_input.substr(l_pos, l_dot - l_pos);

			if (p_toAce)
			{
				std::string l_ace;
				if (!encodeLabelToAce(l_label, l_ace)) return false;
				l_result += l_ace;
			}
			else
			{
				// Decode xn-- labels back to UTF-8 for display.
				if (l_label.size() > 4 && (l_label.compare(0, 4, "xn--") == 0 || l_label.compare(0, 4, "XN--") == 0))
				{
					const std::string l_body = l_label.substr(4);
					std::vector<DWORD> l_cps(l_body.size() + 16, 0);
					size_t l_outLen = l_cps.size();
					if (punycode_decode(l_body.size(), l_body.c_str(), &l_outLen, l_cps.data(), nullptr) != punycode_success)
						return false;
					for (size_t i = 0; i < l_outLen; ++i)
					{
						const uint32_t l_cp = l_cps[i];
						if (l_cp < 0x80) l_result += static_cast<char>(l_cp);
						else if (l_cp < 0x800)
						{
							l_result += static_cast<char>(0xC0 | (l_cp >> 6));
							l_result += static_cast<char>(0x80 | (l_cp & 0x3F));
						}
						else if (l_cp < 0x10000)
						{
							l_result += static_cast<char>(0xE0 | (l_cp >> 12));
							l_result += static_cast<char>(0x80 | ((l_cp >> 6) & 0x3F));
							l_result += static_cast<char>(0x80 | (l_cp & 0x3F));
						}
						else
						{
							l_result += static_cast<char>(0xF0 | (l_cp >> 18));
							l_result += static_cast<char>(0x80 | ((l_cp >> 12) & 0x3F));
							l_result += static_cast<char>(0x80 | ((l_cp >> 6) & 0x3F));
							l_result += static_cast<char>(0x80 | (l_cp & 0x3F));
						}
					}
				}
				else
					l_result += l_label;
			}

			if (l_dot == l_input.size()) break;
			l_result += '.';
			l_pos = l_dot + 1;
		}

		if (l_result.size() >= l_capacity) return false;
		memcpy(p_name, l_result.c_str(), l_result.size() + 1);
		*p_size = l_result.size();
		return true;
	}
}

extern "C"
{
	BOOL IDNA_init(WORD /*p_code_page*/)
	{
		return TRUE;
	}

	BOOL IDNA_convert_to_ACE(char* p_name, size_t* p_size)
	{
		return convertDomain(p_name, p_size, true) ? TRUE : FALSE;
	}

	BOOL IDNA_convert_from_ACE(char* p_name, size_t* p_size)
	{
		return convertDomain(p_name, p_size, false) ? TRUE : FALSE;
	}
}
