// Shared helpers for the digestpp fuzz harnesses. Header-only, no state kept across inputs.
#pragma once
#include <digestpp/digestpp.hpp>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

namespace fz {

// Sequential reader over the fuzz input. Reading past the end yields 0.
struct Reader
{
	const uint8_t* p;
	size_t n;
	Reader(const uint8_t* data, size_t size) : p(data), n(size) {}
	uint8_t u8() { if (!n) return 0; n--; return *p++; }
	uint16_t u16() { uint16_t a = u8(); return static_cast<uint16_t>(a | (u8() << 8)); }
	// Next `len` bytes (clamped to what is left) as a string.
	std::string take(size_t len)
	{
		if (len > n) len = n;
		std::string s(reinterpret_cast<const char*>(p), len);
		p += len; n -= len;
		return s;
	}
	std::string rest() { return take(n); }
};

[[noreturn]] inline void fail(const char* what)
{
	std::fprintf(stderr, "digestpp invariant violated: %s\n", what);
	std::abort();
}

inline void expect_eq(const std::string& a, const std::string& b, const char* what)
{
	if (a != b) fail(what);
}

// Hash a std::string through different absorb overloads in chunks of pseudo-random size.
template<typename H>
H& absorb_chunked(H& h, const std::string& data, uint8_t seed)
{
	size_t pos = 0;
	unsigned s = seed;
	while (pos < data.size())
	{
		s = s * 1103515245u + 12345u;
		size_t c = 1 + ((s >> 16) % 150);
		if (c > data.size() - pos) c = data.size() - pos;
		h.absorb(reinterpret_cast<const unsigned char*>(data.data()) + pos, c);
		pos += c;
	}
	return h;
}

// Output of a hasher: fixed digest for ordinary hashes, `xlen` squeezed bytes for XOFs.
template<typename P, template<typename> class M,
	typename std::enable_if<!digestpp::detail::is_xof<P>::value>::type* = nullptr>
std::string output(digestpp::hasher<P, M>& h, size_t)
{
	return h.hexdigest();
}

template<typename P, template<typename> class M,
	typename std::enable_if<digestpp::detail::is_xof<P>::value>::type* = nullptr>
std::string output(digestpp::hasher<P, M>& h, size_t xlen)
{
	return h.hexsqueeze(xlen);
}

} // namespace fz
