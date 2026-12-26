#include <iostream>
#include <string>
#include <utility>
#include <vector>

std::vector<std::pair<std::string, std::string>> ct_mix_enabled();
std::vector<std::pair<std::string, std::string>> ct_mix_disabled();

int main()
{
	auto on = ct_mix_enabled();
	auto off = ct_mix_disabled();
	int errors = 0;
	for (size_t i = 0; i < on.size(); i++)
	{
		if (on[i].first == off[i].first)
		{
			std::cerr << on[i].first << ": same symbol names with and without DIGESTPP_CONSTANT_TIME" << std::endl;
			errors++;
		}
		if (on[i].second != off[i].second)
		{
			std::cerr << on[i].first << ": digests differ" << std::endl;
			errors++;
		}
	}
	return errors;
}
