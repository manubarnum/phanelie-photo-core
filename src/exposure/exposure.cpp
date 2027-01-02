#include "phanelie/exposure.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

namespace phanelie::exposure {
namespace {

static_assert(sizeof(double) == sizeof(std::uint64_t),
              "Exposure validation requires 64-bit double values");
static_assert(std::numeric_limits<double>::is_iec559,
              "Exposure validation requires IEEE-754 double values");

constexpr std::array<double, 25> kNominalApertures{
    1.4, 1.6, 1.8, 2.0, 2.2, 2.5, 2.8, 3.2, 3.5, 4.0, 4.5, 5.0, 5.6,
    6.3, 7.1, 8.0, 9.0, 10.0, 11.0, 13.0, 14.0, 16.0, 18.0, 20.0, 22.0};

constexpr std::array<double, 52> kNominalShutterSeconds{
    1.0 / 4000.0, 1.0 / 3200.0, 1.0 / 2500.0, 1.0 / 2000.0,
    1.0 / 1600.0, 1.0 / 1250.0, 1.0 / 1000.0, 1.0 / 800.0,
    1.0 / 640.0,  1.0 / 500.0,  1.0 / 400.0,  1.0 / 320.0,
    1.0 / 250.0,  1.0 / 200.0,  1.0 / 160.0,  1.0 / 125.0,
    1.0 / 100.0,  1.0 / 80.0,   1.0 / 60.0,   1.0 / 50.0,
    1.0 / 40.0,   1.0 / 30.0,   1.0 / 25.0,   1.0 / 20.0,
    1.0 / 15.0,   1.0 / 13.0,   1.0 / 10.0,   1.0 / 8.0,
    1.0 / 6.0,    1.0 / 5.0,    1.0 / 4.0,    0.3,
    0.4,           0.5,           0.6,           0.8,
    1.0,           1.3,           1.6,           2.0,
    2.5,           3.2,           4.0,           5.0,
    6.0,           8.0,           10.0,          13.0,
    15.0,          20.0,          25.0,          30.0};

constexpr std::array<double, 25> kNominalIso{
    100.0, 125.0, 160.0, 200.0, 250.0, 320.0, 400.0, 500.0, 640.0,
    800.0, 1000.0, 1250.0, 1600.0, 2000.0, 2500.0, 3200.0, 4000.0,
    5000.0, 6400.0, 8000.0, 10000.0, 12800.0, 16000.0, 20000.0,
    25600.0};

bool valid_setting(Setting setting) noexcept {
    return setting == Setting::aperture || setting == Setting::shutter_speed ||
           setting == Setting::iso;
}

std::size_t table_size(Setting setting) noexcept {
    switch (setting) {
    case Setting::aperture:
        return kNominalApertures.size();
    case Setting::shutter_speed:
        return kNominalShutterSeconds.size();
    case Setting::iso:
        return kNominalIso.size();
    }
    return 0;
}

const double* table_data(Setting setting) noexcept {
    switch (setting) {
    case Setting::aperture:
        return kNominalApertures.data();
    case Setting::shutter_speed:
        return kNominalShutterSeconds.data();
    case Setting::iso:
        return kNominalIso.data();
    }
    return nullptr;
}

// Keep this parameter as const double&: passing by value can let aggressive
// floating-point optimization (notably Clang fast-math) assume NaN and infinity
// are absent before this function inspects the original IEEE-754 object bits.
bool finite_positive_binary64(const double& value) noexcept {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    constexpr std::uint64_t kSignMask = UINT64_C(0x8000000000000000);
    constexpr std::uint64_t kExponentMask = UINT64_C(0x7ff0000000000000);
    constexpr std::uint64_t kMagnitudeMask = UINT64_C(0x7fffffffffffffff);
    return (bits & kSignMask) == 0 && (bits & kExponentMask) != kExponentMask &&
           (bits & kMagnitudeMask) != 0;
}

bool valid_physical(const PhysicalExposure& physical) noexcept {
    return finite_positive_binary64(physical.aperture_f_number) &&
           finite_positive_binary64(physical.shutter_time_seconds) &&
           finite_positive_binary64(physical.iso_value);
}

double positive_log2(double value) noexcept {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    constexpr std::uint64_t kExponentMask = UINT64_C(0x7ff0000000000000);
    constexpr std::uint64_t kFractionMask = UINT64_C(0x000fffffffffffff);
    constexpr int kFractionBits = 52;
    const std::uint64_t exponent = (bits & kExponentMask) >> kFractionBits;
    if (exponent == 0) {
        const std::uint64_t fraction = bits & kFractionMask;
        return std::log2(static_cast<double>(fraction)) - 1074.0;
    }
    const std::uint64_t fraction = bits & kFractionMask;
    const double significand =
        1.0 + static_cast<double>(fraction) / 4503599627370496.0;
    return static_cast<double>(exponent) - 1023.0 + std::log2(significand);
}

ContinuousPosition raw_position(const PhysicalExposure& physical) noexcept {
    return {6.0 * positive_log2(physical.aperture_f_number) - 3.0,
            36.0 + 3.0 * positive_log2(physical.shutter_time_seconds),
            3.0 * (positive_log2(physical.iso_value) - positive_log2(100.0))};
}

std::int32_t nearest_bounded(double position, std::int32_t minimum,
                             std::int32_t maximum) noexcept {
    const double rounded = std::round(position);
    if (rounded < static_cast<double>(minimum)) {
        return minimum;
    }
    if (rounded > static_cast<double>(maximum)) {
        return maximum;
    }
    return static_cast<std::int32_t>(rounded);
}

std::int64_t relative_delta_unchecked(const Exposure& value,
                                      const Exposure& reference) noexcept {
    return -(static_cast<std::int64_t>(value.aperture_index) -
             reference.aperture_index) +
           (static_cast<std::int64_t>(value.shutter_index) -
            reference.shutter_index) +
           (static_cast<std::int64_t>(value.iso_index) - reference.iso_index) -
           (static_cast<std::int64_t>(value.nd_density_thirds) -
            reference.nd_density_thirds);
}

} // namespace

ExposureStatus validate_limits(const Limits& limits) noexcept {
    if (limits.aperture_min < 0 || limits.aperture_max < limits.aperture_min ||
        limits.aperture_max >= static_cast<std::int32_t>(kNominalApertures.size()) ||
        limits.shutter_min < 0 || limits.shutter_max < limits.shutter_min ||
        limits.shutter_max >= static_cast<std::int32_t>(kNominalShutterSeconds.size()) ||
        limits.iso_min < 0 || limits.iso_max < limits.iso_min ||
        limits.iso_max >= static_cast<std::int32_t>(kNominalIso.size()) ||
        limits.nd_max_thirds < 0) {
        return ExposureStatus::invalid_limits;
    }
    return ExposureStatus::ok;
}

ExposureStatus validate(const Exposure& value, const Limits& limits) noexcept {
    const ExposureStatus limits_status = validate_limits(limits);
    if (limits_status != ExposureStatus::ok) {
        return limits_status;
    }
    if (value.aperture_index < limits.aperture_min ||
        value.aperture_index > limits.aperture_max ||
        value.shutter_index < limits.shutter_min ||
        value.shutter_index > limits.shutter_max ||
        value.iso_index < limits.iso_min || value.iso_index > limits.iso_max ||
        value.nd_density_thirds < 0 || value.nd_density_thirds > limits.nd_max_thirds) {
        return ExposureStatus::index_out_of_range;
    }
    return ExposureStatus::ok;
}

ExposureStatus nominal_table_size(Setting setting, std::uint32_t& size) noexcept {
    if (!valid_setting(setting)) {
        return ExposureStatus::invalid_argument;
    }
    size = static_cast<std::uint32_t>(table_size(setting));
    return ExposureStatus::ok;
}

ExposureStatus nominal_table_value(Setting setting, std::int32_t index,
                           double& value) noexcept {
    if (!valid_setting(setting)) {
        return ExposureStatus::invalid_argument;
    }
    if (index < 0 || static_cast<std::size_t>(index) >= table_size(setting)) {
        return ExposureStatus::index_out_of_range;
    }
    value = table_data(setting)[index];
    return ExposureStatus::ok;
}

ExposureStatus exact_aperture_f_number(std::int32_t index, double& value) noexcept {
    if (index < 0 || index >= static_cast<std::int32_t>(kNominalApertures.size())) {
        return ExposureStatus::index_out_of_range;
    }
    value = std::pow(2.0, static_cast<double>(index + 3) / 6.0);
    return ExposureStatus::ok;
}

ExposureStatus exact_shutter_time_seconds(std::int32_t index, double& value) noexcept {
    if (index < 0 || index >= static_cast<std::int32_t>(kNominalShutterSeconds.size())) {
        return ExposureStatus::index_out_of_range;
    }
    value = std::pow(2.0, static_cast<double>(index - 36) / 3.0);
    return ExposureStatus::ok;
}

ExposureStatus exact_iso_value(std::int32_t index, double& value) noexcept {
    if (index < 0 || index >= static_cast<std::int32_t>(kNominalIso.size())) {
        return ExposureStatus::index_out_of_range;
    }
    value = 100.0 * std::pow(2.0, static_cast<double>(index) / 3.0);
    return ExposureStatus::ok;
}

ExposureStatus continuous_position(const PhysicalExposure& physical,
                           ContinuousPosition& position) noexcept {
    if (!valid_physical(physical)) {
        return ExposureStatus::invalid_argument;
    }
    position = raw_position(physical);
    return ExposureStatus::ok;
}

ExposureStatus nearest_table_indices(const PhysicalExposure& physical, Exposure& indices,
                             const Limits& limits) noexcept {
    const ExposureStatus limits_status = validate_limits(limits);
    if (limits_status != ExposureStatus::ok) {
        return limits_status;
    }
    if (!valid_physical(physical)) {
        return ExposureStatus::invalid_argument;
    }
    const ContinuousPosition position = raw_position(physical);
    indices = {nearest_bounded(position.aperture_index,
                               limits.aperture_min, limits.aperture_max),
               nearest_bounded(position.shutter_index,
                               limits.shutter_min, limits.shutter_max),
               nearest_bounded(position.iso_index, limits.iso_min, limits.iso_max),
               0};
    return ExposureStatus::ok;
}

ExposureStatus relative_delta_thirds(const Exposure& value, const Exposure& reference,
                             std::int64_t& delta_thirds,
                             const Limits& limits) noexcept {
    const ExposureStatus value_status = validate(value, limits);
    if (value_status != ExposureStatus::ok) {
        return value_status;
    }
    Limits reference_limits;
    reference_limits.nd_max_thirds = std::max(45, limits.nd_max_thirds);
    const ExposureStatus reference_status = validate(reference, reference_limits);
    if (reference_status != ExposureStatus::ok) {
        return reference_status;
    }
    delta_thirds = relative_delta_unchecked(value, reference);
    return ExposureStatus::ok;
}

ExposureStatus photo_delta_thirds(const PhysicalExposure& photo, const Exposure& chosen,
                          std::int64_t& delta_thirds,
                          const Limits& limits) noexcept {
    const ExposureStatus limits_status = validate_limits(limits);
    if (limits_status != ExposureStatus::ok) {
        return limits_status;
    }
    const ExposureStatus chosen_status = validate(chosen, limits);
    if (chosen_status != ExposureStatus::ok) {
        return chosen_status;
    }
    if (!valid_physical(photo)) {
        return ExposureStatus::invalid_argument;
    }

    const Limits physical_table_limits{};
    Exposure nearest{};
    const ExposureStatus nearest_status =
        nearest_table_indices(photo, nearest, physical_table_limits);
    if (nearest_status != ExposureStatus::ok) {
        return nearest_status;
    }
    const ContinuousPosition position = raw_position(photo);

    const double bounded_aperture =
        std::clamp(position.aperture_index,
                   static_cast<double>(physical_table_limits.aperture_min),
                   static_cast<double>(physical_table_limits.aperture_max));
    const double bounded_shutter =
        std::clamp(position.shutter_index,
                   static_cast<double>(physical_table_limits.shutter_min),
                   static_cast<double>(physical_table_limits.shutter_max));
    const double bounded_iso =
        std::clamp(position.iso_index,
                   static_cast<double>(physical_table_limits.iso_min),
                   static_cast<double>(physical_table_limits.iso_max));
    const double outside_table_correction =
        -1.0 * (bounded_aperture - position.aperture_index) +
        1.0 * (bounded_shutter - position.shutter_index) +
        1.0 * (bounded_iso - position.iso_index);
    const auto correction = static_cast<std::int64_t>(std::round(outside_table_correction));
    delta_thirds = relative_delta_unchecked(chosen, nearest) + correction;
    return ExposureStatus::ok;
}

} // namespace phanelie::exposure
