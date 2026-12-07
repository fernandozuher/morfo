export module morfo.strings:reverse;

import std;

namespace morfo::detail
{
	// The length of the well-formed UTF-8 sequence opening at s[at]
	// (Unicode's Table 3-7: no overlong form, no surrogate, nothing past
	// U+10FFFF), or 1 where none opens there.
	constexpr std::size_t utf8_unit(std::string_view s, std::size_t at) noexcept
	{
		const auto byte = [&](std::size_t i) { return static_cast<unsigned char>(s[i]); };
		const unsigned char lead = byte(at);

		std::size_t len = 0;
		unsigned char lo = 0x80, hi = 0xBF;  // the second byte's range
		if (lead < 0x80)
			return 1;
		else if (lead >= 0xC2 && lead <= 0xDF)
			len = 2;
		else if (lead >= 0xE0 && lead <= 0xEF) {
			len = 3;
			if (lead == 0xE0) lo = 0xA0;
			if (lead == 0xED) hi = 0x9F;
		}
		else if (lead >= 0xF0 && lead <= 0xF4) {
			len = 4;
			if (lead == 0xF0) lo = 0x90;
			if (lead == 0xF4) hi = 0x8F;
		}
		else
			return 1;

		if (s.size() - at < len)
			return 1;
		if (byte(at + 1) < lo || byte(at + 1) > hi)
			return 1;
		for (std::size_t i = 2; i < len; ++i)
			if (byte(at + i) < 0x80 || byte(at + i) > 0xBF)
				return 1;
		return len;
	}
}

export namespace morfo
{
	// `s` backwards **by UTF-8 code point**, as a new string:
	// reverse("héllo") is "olléh".
	//
	//   std::string backwards = morfo::reverse(word);
	//
	// std::ranges::reverse reverses the bytes, which breaks every
	// character past ASCII in a UTF-8 string: the two bytes of "é" come
	// back in the wrong order and no longer spell anything.
	//
	// Each well-formed UTF-8 sequence moves as one unit, its bytes kept
	// in order; a byte that opens no well-formed sequence — a stray
	// continuation byte, a truncated or overlong sequence, an encoded
	// surrogate — is a unit of its own, so malformed input never throws
	// and loses nothing. A grapheme cluster is not a unit: a base letter
	// and a combining mark come back in the other order, the caveat every
	// host's own reverse carries. Empty input gives the empty string.
	// O(len(s)).
	[[nodiscard("returns a new string, and leaves what it was given as it was")]] constexpr std::string reverse(std::string_view s)
	{
		std::string out(s.size(), '\0');
		std::size_t end = s.size();
		for (std::size_t at = 0; at < s.size();) {
			const std::size_t len = detail::utf8_unit(s, at);
			end -= len;
			s.copy(out.data() + end, len, at);
			at += len;
		}
		return out;
	}
}
