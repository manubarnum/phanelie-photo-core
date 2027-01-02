#pragma once

#include <cstdint>

#include "phanelie/export.h"

namespace phanelie {

struct Version {
    std::uint32_t major;
    std::uint32_t minor;
    std::uint32_t patch;
};

PHANELIE_PHOTO_CORE_EXPORT Version version() noexcept;
PHANELIE_PHOTO_CORE_EXPORT const char* version_string() noexcept;

} // namespace phanelie
