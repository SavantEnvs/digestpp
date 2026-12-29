// Fixed-output hashes: incremental (chunked) absorb must equal one-shot absorb, and reset()+reuse
// must reproduce the digest. Byte 0 picks the algorithm, byte 1 the output size, byte 2 the chunking.
#include "fuzz_util.hpp"

using namespace fz;

template<typename H>
static void check(const H& h0, const std::string& data, uint8_t seed)
{
	H whole(h0);
	whole.absorb(data);
	std::string expected = whole.hexdigest();

	H inc(h0);
	absorb_chunked(inc, data, seed);
	expect_eq(inc.hexdigest(), expected, "chunked absorb != one-shot absorb");
	// a second finalisation must not change the result
	expect_eq(inc.hexdigest(), expected, "hexdigest() not repeatable");

	std::vector<unsigned char> raw;
	inc.digest(std::back_inserter(raw));
	if (raw.size() * 2 != expected.size()) fail("digest() length != hexdigest() length");

	inc.reset();
	inc.absorb(data);
	expect_eq(inc.hexdigest(), expected, "reset()+absorb != fresh hasher");
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size < 3) return -1; // needs the three selector bytes
	Reader r(data, size);
	const uint8_t alg = r.u8() % 28, szb = r.u8(), seed = r.u8();
	static const size_t sizes[] = { 224, 256, 384, 512, 128, 160, 1024 };
	// mostly valid sizes, sometimes an arbitrary one so the validation paths throw
	const size_t bits = (szb & 0x80) ? (szb & 0x7f) * 8u + (szb & 7) : sizes[szb % 7];
	const std::string body = r.rest();
	try
	{
		switch (alg)
		{
		case 0: check(digestpp::md5(), body, seed); break;
		case 1: check(digestpp::sha1(), body, seed); break;
		case 2: check(digestpp::sha224(), body, seed); break;
		case 3: check(digestpp::sha256(), body, seed); break;
		case 4: check(digestpp::sha384(), body, seed); break;
		case 5: check(digestpp::sha512(bits), body, seed); break;
		case 6: check(digestpp::sha3(bits), body, seed); break;
		case 7: check(digestpp::blake(bits), body, seed); break;
		case 8: check(digestpp::blake2b(bits), body, seed); break;
		case 9: check(digestpp::blake2s(bits), body, seed); break;
		case 10: check(digestpp::blake2bp(bits), body, seed); break;
		case 11: check(digestpp::blake2sp(bits), body, seed); break;
		case 12: check(digestpp::skein256(bits), body, seed); break;
		case 13: check(digestpp::skein512(bits), body, seed); break;
		case 14: check(digestpp::skein1024(bits), body, seed); break;
		case 15: check(digestpp::groestl(bits), body, seed); break;
		case 16: check(digestpp::jh(bits), body, seed); break;
		case 17: check(digestpp::kupyna(bits), body, seed); break;
		case 18: check(digestpp::streebog(bits), body, seed); break;
		case 19: check(digestpp::whirlpool(), body, seed); break;
		case 20: check(digestpp::sm3(), body, seed); break;
		case 21: check(digestpp::echo(bits), body, seed); break;
		case 22: check(digestpp::esch(bits), body, seed); break;
		case 23: check(digestpp::ascon_hash(), body, seed); break;
		case 24: check(digestpp::lsh256(bits), body, seed); break;
		case 25: check(digestpp::lsh512(bits), body, seed); break;
		case 26: check(digestpp::sha512(), body, seed); break;
		default: check(digestpp::sha3(256), body, seed); break;
		}
	}
	catch (const std::runtime_error&) {} // the library's documented error for a bad size
	return 0;
}
