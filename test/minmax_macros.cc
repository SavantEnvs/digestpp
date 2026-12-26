// <windows.h> defines min and max as macros unless NOMINMAX is set. The library must compile anyway.
#include <algorithm>
#include <array>
#include <iomanip>
#include <iterator>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
#include <digestpp/digestpp.hpp>

std::string minmax_macros()
{
	return digestpp::shake256().absorb("abc").hexsqueeze(32) + digestpp::blake2xb(1024).absorb("abc").hexdigest()
		+ digestpp::blake2xs(1024).absorb("abc").hexdigest();
}
