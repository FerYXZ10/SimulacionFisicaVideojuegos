#pragma once
#include <cstdio>
#include <string>

inline std::string formatFloat(float v, int decimals) {
	char buf[32];
	std::snprintf(buf, sizeof(buf), "%.*f", decimals, v);
	return buf;
}
