// Extendable-output functions: squeezing N bytes at once must equal squeezing byte by byte and in
// uneven pieces; the output size is taken from the input (and exceeds one block often).
#include "fuzz_util.hpp"

using namespace fz;

template<typename H>
static void check(const H& h0, const std::string& data, size_t len, uint8_t seed)
{
	H a(h0), b(h0), c(h0);
	absorb_chunked(a, data, seed);
	b.absorb(data);
	c.absorb(data);
	const std::string one = a.hexsqueeze(len);
	if (one.size() != len * 2) fail("hexsqueeze() returned the wrong length");

	std::string bytewise;
	for (size_t i = 0; i < len; i++) bytewise += b.hexsqueeze(1);
	expect_eq(one, bytewise, "batch squeeze != per-byte squeeze");

	std::string pieces;
	unsigned s = seed;
	for (size_t left = len; left;)
	{
		s = s * 1103515245u + 12345u;
		size_t k = 1 + ((s >> 16) % 200);
		if (k > left) k = left;
		std::vector<unsigned char> buf(k);
		c.squeeze(buf.data(), k);
		static const char* hx = "0123456789abcdef";
		for (unsigned char ch : buf) { pieces += hx[ch >> 4]; pieces += hx[ch & 15]; }
		left -= k;
	}
	expect_eq(one, pieces, "uneven squeeze != batch squeeze");

	a.reset();
	a.absorb(data);
	expect_eq(a.hexsqueeze(len), one, "reset()+absorb != fresh hasher");
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size < 4) return -1; // needs the selector bytes
	Reader r(data, size);
	const uint8_t alg = r.u8() % 16, seed = r.u8();
	const size_t len = r.u16() % 1500;
	const std::string body = r.rest();
	try
	{
		switch (alg)
		{
		case 0: check(digestpp::shake128(), body, len, seed); break;
		case 1: check(digestpp::shake256(), body, len, seed); break;
		case 2: check(digestpp::cshake128(), body, len, seed); break;
		case 3: check(digestpp::cshake256(), body, len, seed); break;
		case 4: check(digestpp::k12(), body, len, seed); break;
		case 5: check(digestpp::m14(), body, len, seed); break;
		case 6: check(digestpp::kt256(), body, len, seed); break;
		case 7: check(digestpp::blake2xb_xof(), body, len, seed); break;
		case 8: check(digestpp::blake2xs_xof(), body, len, seed); break;
		case 9: check(digestpp::blake3(), body, len, seed); break;
		case 10: check(digestpp::skein256_xof(), body, len, seed); break;
		case 11: check(digestpp::skein512_xof(), body, len, seed); break;
		case 12: check(digestpp::skein1024_xof(), body, len, seed); break;
		case 13: check(digestpp::esch256_xof(), body, len, seed); break;
		case 14: check(digestpp::esch384_xof(), body, len, seed); break;
		default: check(digestpp::ascon_xof(), body, len, seed); break;
		}
	}
	catch (const std::runtime_error&) {}
	return 0;
}
