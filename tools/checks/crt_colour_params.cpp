#include "../../src/host/crt_colour_params.h"
#include <cassert>
#include <cmath>

static double srgb(double x) { return x <= 0.0031308 ? 12.92*x : 1.055*std::pow(x,1/2.4)-0.055; }
static double linear(double x) { return x <= 0.04045 ? x/12.92 : std::pow((x+0.055)/1.055,2.4); }

int main()
{
	static_assert(crt_colour::BRIGHT_MAX == 150 && crt_colour::GAMMA_MAX == 200);
	constexpr float identity[9] = {1,0,0,0,1,0,0,0,1};
	const auto baseline = crt_colour::uniforms(identity,0,100,100);
	assert(baseline[0] == 1 && baseline[5] == 1 && baseline[10] == 1 && baseline[3] == 0);
	const auto high = crt_colour::uniforms(identity,0,100,150);
	const auto low = crt_colour::uniforms(identity,0,100,50);
	assert(high[0] == 1 && high[5] == 1 && high[10] == 1);
	assert(srgb(std::pow(0.5,high[3])) > 0.5 && srgb(std::pow(0.5,low[3])) < 0.5);
	assert(srgb(std::pow(0.0,high[3])) == 0 && std::abs(srgb(std::pow(1.0,high[3]))-1) < 1e-8);
	const auto bright = crt_colour::uniforms(identity,0,125,100);
	assert(std::abs(bright[0]-std::pow(1.25,2.2)) < 1e-6 && bright[3] == 0);
	assert(srgb(bright[0]*linear(0.5)) > 0.5);
	const auto both = crt_colour::uniforms(identity,2.5f,125,125);
	assert(std::abs(both[0]-bright[0]) < 1e-8 && both[3] == 2.0f);
}
