#include "phanelie/version.h"

namespace phanelie {

Version version() noexcept {
    return {0, 1, 0};
}

const char* version_string() noexcept {
    return "0.1.0";
}

} // namespace phanelie
