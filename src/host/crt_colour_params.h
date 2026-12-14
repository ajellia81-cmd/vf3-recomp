// VF3 upstream dbfefaac (crt_colours.h) uses this linear-light adjustment with FS_COLOUR.
#pragma once
#include <array>
#include <cmath>

namespace crt_colour {
inline constexpr int BRIGHT_MIN = 50, BRIGHT_MAX = 150, GAMMA_MIN = 50, GAMMA_MAX = 200;

inline std::array<float, 12> uniforms(const float (&m)[9], float preset_gamma, int brightness, int gamma)
{
	const float k = std::pow(brightness / 100.0f, 2.2f);
	const float g = gamma == 100 ? preset_gamma : (preset_gamma > 0 ? preset_gamma : 2.2f) / (gamma / 100.0f);
	return { k*m[0], k*m[1], k*m[2], g, k*m[3], k*m[4], k*m[5], 0, k*m[6], k*m[7], k*m[8], 0 };
}
}
