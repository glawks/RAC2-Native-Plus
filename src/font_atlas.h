// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include <cstddef>
namespace npfonts {
struct Glyph { int x,y,w,h,left,top; float advance; };
struct Atlas { int w=0,h=0,line=0; const Glyph* glyphs=nullptr; const unsigned char* runs=nullptr; std::size_t size=0; };
}
#if __has_include("nativeplus_fonts_generated.h")
#include "nativeplus_fonts_generated.h"
#else
namespace npfonts { inline constexpr Atlas oxanium{}, rajdhani{}; }
#endif
