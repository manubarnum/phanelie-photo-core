#pragma once

#include <cstdint>

#include "phanelie/export.h"

namespace phanelie::exposure {

enum class Setting : std::uint32_t {
    aperture,
    shutter_speed,
    iso
};

enum class ExposureStatus : std::uint32_t {
    ok,
    invalid_argument,
    invalid_limits,
    index_out_of_range,
    compensation_limit
};

enum class NdPreset : std::uint32_t {
    none,
    nd8,
    nd64,
    nd1000
};

struct Limits {
    std::int32_t aperture_min = 0;
    std::int32_t aperture_max = 24;
    std::int32_t shutter_min = 0;
    std::int32_t shutter_max = 51;
    std::int32_t iso_min = 0;
    std::int32_t iso_max = 24;
    std::int32_t nd_max_thirds = 45;
};

struct Exposure {
    // Aperture, shutter and ISO are indices in the Phanelie one-third-stop
    // tables. ND density is measured in one-third EV steps.
    std::int32_t aperture_index = 15;
    std::int32_t shutter_index = 15;
    std::int32_t iso_index = 0;
    std::int32_t nd_density_thirds = 0;
};

struct PhysicalExposure {
    double aperture_f_number = 0.0;       // f-number, dimensionless
    double shutter_time_seconds = 0.0;    // seconds
    double iso_value = 0.0;               // numeric ISO sensitivity
};

struct ContinuousPosition {
    double aperture_index = 0.0;
    double shutter_index = 0.0;
    double iso_index = 0.0;
};

[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus validate_limits(
    const Limits& limits) noexcept;
[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus validate(
    const Exposure& value, const Limits& limits = {}) noexcept;

// Nominal numeric values are for table interoperability and presentation.
// They are never substituted for the exact conversion functions below.
[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus nominal_table_size(
    Setting setting, std::uint32_t& size) noexcept;
[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus nominal_table_value(
    Setting setting, std::int32_t index, double& value) noexcept;

[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus exact_aperture_f_number(
    std::int32_t index, double& value) noexcept;
[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus exact_shutter_time_seconds(
    std::int32_t index, double& value) noexcept;
[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus exact_iso_value(
    std::int32_t index, double& value) noexcept;

// Continuous positions are not rounded or bounded to the nominal tables.
[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus continuous_position(
    const PhysicalExposure& physical, ContinuousPosition& position) noexcept;
[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus nearest_table_indices(
    const PhysicalExposure& physical, Exposure& indices,
    const Limits& limits = {}) noexcept;

[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus relative_delta_thirds(
    const Exposure& value, const Exposure& reference,
    std::int64_t& delta_thirds, const Limits& limits = {}) noexcept;

// Matches Phanélie's photo-reference calculation. Physical photo positions
// use the fixed physical tables; chosen settings use the supplied limits.
[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus photo_delta_thirds(
    const PhysicalExposure& photo, const Exposure& chosen,
    std::int64_t& delta_thirds, const Limits& limits = {}) noexcept;

[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus compensate_equivalence(
    const Exposure& value, Setting modified, std::int32_t new_index,
    Setting locked, Exposure& result, const Limits& limits = {}) noexcept;

[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus nd_preset_density_thirds(
    NdPreset preset, std::int32_t& density_thirds) noexcept;
[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus default_nd_compensation_setting(
    Setting locked, Setting& compensation_setting) noexcept;
[[nodiscard]] PHANELIE_PHOTO_CORE_EXPORT ExposureStatus compensate_nd(
    const Exposure& value, std::int32_t new_nd_density_thirds,
    Setting compensation_setting, Exposure& result,
    const Limits& limits = {}) noexcept;

} // namespace phanelie::exposure
