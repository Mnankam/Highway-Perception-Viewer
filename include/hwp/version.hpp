// SPDX-License-Identifier: MIT
// Version information of the Highway Perception Viewer.
#pragma once

#include <string_view>

namespace hwp {

/// Returns the project version, e.g. "0.1.0" (set by CMake).
std::string_view version();

}  // namespace hwp