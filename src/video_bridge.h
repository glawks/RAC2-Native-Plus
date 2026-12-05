// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
#pragma once
#include <cstdint>
// Optional, versioned C ABI supplied by the companion OpenRAC host patch.
// No SDK ABI changes and no private host memory reads. The host owns input.
namespace npvideo {
constexpr int capacity = 64, stride = 96;
struct Text { char label[stride]; char value[stride]; };
static_assert(sizeof(Text) == 2 * stride);
using SnapshotFn = int (*)(uint32_t source, int* cursor, char* text, int max_rows, int text_bytes);
}
