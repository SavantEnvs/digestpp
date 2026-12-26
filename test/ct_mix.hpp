#include <digestpp/digestpp.hpp>
#include <string>
#include <typeinfo>
#include <vector>

// Type names and digests of the algorithms whose code depends on DIGESTPP_CONSTANT_TIME
std::vector<std::pair<std::string, std::string>> CT_MIX_FUNCTION()
{
	std::vector<std::pair<std::string, std::string>> res;
	res.emplace_back(typeid(digestpp::echo).name(), digestpp::echo(256).absorb("abc").hexdigest());
	res.emplace_back(typeid(digestpp::groestl).name(), digestpp::groestl(256).absorb("abc").hexdigest());
	res.emplace_back(typeid(digestpp::kupyna).name(), digestpp::kupyna(256).absorb("abc").hexdigest());
	res.emplace_back(typeid(digestpp::streebog).name(), digestpp::streebog(256).absorb("abc").hexdigest());
	res.emplace_back(typeid(digestpp::whirlpool).name(), digestpp::whirlpool().absorb("abc").hexdigest());
	return res;
}
