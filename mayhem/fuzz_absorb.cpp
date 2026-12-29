// Absorb API variants: raw pointer, std::string, iterator range (vector / list), std::istream and
// chunked calls must all produce the same digest; reset() and reuse must too.
#include "fuzz_util.hpp"
#include <list>
#include <sstream>

using namespace fz;

template<typename H>
static void check(const H& h0, const std::string& data, uint8_t seed)
{
	H ref(h0);
	ref.absorb(reinterpret_cast<const unsigned char*>(data.data()), data.size());
	const std::string expected = ref.hexdigest();

	H s(h0);
	s.absorb(data);
	expect_eq(s.hexdigest(), expected, "absorb(string)");

	std::vector<unsigned char> v(data.begin(), data.end());
	H it(h0);
	it.absorb(v.begin(), v.end());
	expect_eq(it.hexdigest(), expected, "absorb(vector iterators)");

	std::list<char> l(data.begin(), data.end());
	H li(h0);
	li.absorb(l.begin(), l.end());
	expect_eq(li.hexdigest(), expected, "absorb(list iterators)");

	H st(h0);
	std::istringstream is(data);
	st.absorb(is);
	expect_eq(st.hexdigest(), expected, "absorb(istream)");

	H ch(h0);
	absorb_chunked(ch, data, seed);
	expect_eq(ch.hexdigest(), expected, "absorb in chunks");

	// reuse after reset(), mixing variants
	ch.reset();
	ch.absorb(data.substr(0, data.size() / 2));
	ch.absorb(data.begin() + data.size() / 2, data.end());
	expect_eq(ch.hexdigest(), expected, "reset() + split absorb");
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size < 2) return -1; // needs the selector bytes
	Reader r(data, size);
	const uint8_t alg = r.u8() % 10, seed = r.u8();
	const std::string body = r.rest();
	try
	{
		switch (alg)
		{
		case 0: check(digestpp::md5(), body, seed); break;
		case 1: check(digestpp::sha1(), body, seed); break;
		case 2: check(digestpp::sha256(), body, seed); break;
		case 3: check(digestpp::sha512(), body, seed); break;
		case 4: check(digestpp::sha3(256), body, seed); break;
		case 5: check(digestpp::blake2b(512), body, seed); break;
		case 6: check(digestpp::skein512(512), body, seed); break;
		case 7: check(digestpp::groestl(256), body, seed); break;
		case 8: check(digestpp::whirlpool(), body, seed); break;
		default: check(digestpp::streebog(512), body, seed); break;
		}
	}
	catch (const std::runtime_error&) {}
	return 0;
}
