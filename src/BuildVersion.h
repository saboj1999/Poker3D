#pragma once
#include <string>
#include <string_view>
namespace Poker3D::BuildVersion {
#ifdef POKER3D_BUILD_VERSION
inline constexpr std::string_view value=POKER3D_BUILD_VERSION;
#else
inline constexpr std::string_view value={};
#endif
inline std::string label(){return value.empty()?"Version unavailable":"v"+std::string(value);}
}
