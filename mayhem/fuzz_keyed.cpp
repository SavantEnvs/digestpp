// Keyed and parameterised modes: the input is split into key / salt / personalisation / customisation
// and data. Same parameters must give the same output whether data is absorbed at once or in chunks.
#include "fuzz_util.hpp"

using namespace fz;

struct Params { std::string key, a, b, data; size_t xlen; uint8_t seed; uint64_t block; };

template<typename H>
static void run(H h0, const Params& p, void (*setup)(H&, const Params&))
{
	setup(h0, p);
	H x(h0), y(h0);
	x.absorb(p.data);
	absorb_chunked(y, p.data, p.seed);
	const std::string ox = output(x, p.xlen);
	expect_eq(ox, output(y, p.xlen), "chunked != one-shot with parameters");
	x.reset(); // keeps parameters
	x.absorb(p.data);
	expect_eq(output(x, p.xlen), ox, "reset() lost or changed state");
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size < 6) return -1; // needs the selector and length bytes
	Reader r(data, size);
	const uint8_t alg = r.u8() % 20;
	Params p;
	p.seed = r.u8();
	p.xlen = r.u8() % 130;
	const size_t kl = r.u8() % 70, al = r.u8() % 40;
	p.block = 1 + r.u8();
	p.key = r.take(kl);
	p.a = r.take(al);
	p.b = r.take(r.u8() % 40);
	p.data = r.rest();
	try
	{
		switch (alg)
		{
		case 0: run<digestpp::kmac128>(digestpp::kmac128(256), p, [](digestpp::kmac128& h, const Params& q) { h.set_key(q.key); h.set_customization(q.a); }); break;
		case 1: run<digestpp::kmac256>(digestpp::kmac256(512), p, [](digestpp::kmac256& h, const Params& q) { h.set_key(q.key); h.set_customization(q.a); }); break;
		case 2: run<digestpp::kmac128_xof>(digestpp::kmac128_xof(), p, [](digestpp::kmac128_xof& h, const Params& q) { h.set_key(q.key); h.set_customization(q.a); }); break;
		case 3: run<digestpp::kmac256_xof>(digestpp::kmac256_xof(), p, [](digestpp::kmac256_xof& h, const Params& q) { h.set_key(q.key); h.set_customization(q.a); }); break;
		case 4: run<digestpp::blake2b>(digestpp::blake2b(256), p, [](digestpp::blake2b& h, const Params& q) { h.set_key(q.key); h.set_salt(q.a); h.set_personalization(q.b); }); break;
		case 5: run<digestpp::blake2s>(digestpp::blake2s(256), p, [](digestpp::blake2s& h, const Params& q) { h.set_key(q.key); h.set_salt(q.a); h.set_personalization(q.b); }); break;
		case 6: run<digestpp::blake2xb_xof>(digestpp::blake2xb_xof(), p, [](digestpp::blake2xb_xof& h, const Params& q) { h.set_key(q.key); h.set_salt(q.a); h.set_personalization(q.b); }); break;
		case 7: run<digestpp::blake2xs_xof>(digestpp::blake2xs_xof(), p, [](digestpp::blake2xs_xof& h, const Params& q) { h.set_key(q.key); h.set_salt(q.a); h.set_personalization(q.b); }); break;
		case 8: run<digestpp::blake3>(digestpp::blake3(), p, [](digestpp::blake3& h, const Params& q) { h.set_key(q.key); }); break;
		case 9: run<digestpp::blake3>(digestpp::blake3(), p, [](digestpp::blake3& h, const Params& q) { h.set_context(q.a); }); break;
		case 10: run<digestpp::skein512>(digestpp::skein512(256), p, [](digestpp::skein512& h, const Params& q) { h.set_key(q.key); h.set_personalization(q.a); h.set_nonce(q.b); }); break;
		case 11: run<digestpp::skein256_xof>(digestpp::skein256_xof(), p, [](digestpp::skein256_xof& h, const Params& q) { h.set_key(q.key); h.set_personalization(q.a); h.set_nonce(q.b); }); break;
		case 12: run<digestpp::blake>(digestpp::blake(256), p, [](digestpp::blake& h, const Params& q) { h.set_salt(q.a); }); break;
		case 13: run<digestpp::echo>(digestpp::echo(256), p, [](digestpp::echo& h, const Params& q) { h.set_salt(q.a); }); break;
		case 14: run<digestpp::parallelhash128>(digestpp::parallelhash128(256), p, [](digestpp::parallelhash128& h, const Params& q) { h.set_customization(q.a); h.set_block_size(q.block); }); break;
		case 15: run<digestpp::parallelhash256_xof>(digestpp::parallelhash256_xof(), p, [](digestpp::parallelhash256_xof& h, const Params& q) { h.set_customization(q.a); h.set_block_size(q.block); }); break;
		case 16: run<digestpp::cshake256>(digestpp::cshake256(), p, [](digestpp::cshake256& h, const Params& q) { h.set_function_name(q.a); h.set_customization(q.b); }); break;
		case 17: run<digestpp::k12>(digestpp::k12(), p, [](digestpp::k12& h, const Params& q) { h.set_customization(q.a); }); break;
		case 18: run<digestpp::m14>(digestpp::m14(), p, [](digestpp::m14& h, const Params& q) { h.set_customization(q.a); }); break;
		default: run<digestpp::ascon_cxof>(digestpp::ascon_cxof(), p, [](digestpp::ascon_cxof& h, const Params& q) { h.set_customization(q.a); }); break;
		}
	}
	catch (const std::runtime_error&) {} // bad key/salt/size etc.
	return 0;
}
