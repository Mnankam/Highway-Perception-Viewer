// SPDX-License-Identifier: MIT
#include "hwp/version.hpp"

#ifndef HWP_VERSION
#define HWP_VERSION "unknown"
#endif

namespace hwp {

std::string_view version() {
    return HWP_VERSION;
}

}  // namespace hwp
