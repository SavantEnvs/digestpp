// Built together with ct_mix_disabled.cc to verify that both settings can be used in one program.
#undef DIGESTPP_CONSTANT_TIME
#define DIGESTPP_CONSTANT_TIME 1
#define CT_MIX_FUNCTION ct_mix_enabled
#include "ct_mix.hpp"
