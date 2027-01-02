#include "phanelie/exposure.h"

#include <initializer_list>

namespace phanelie::exposure {
namespace {

bool is_valid_setting(Setting setting) noexcept {
    return setting == Setting::aperture || setting == Setting::shutter_speed ||
           setting == Setting::iso;
}

std::int32_t setting_index(const Exposure& value, Setting setting) noexcept {
    switch (setting) {
    case Setting::aperture:
        return value.aperture_index;
    case Setting::shutter_speed:
        return value.shutter_index;
    case Setting::iso:
        return value.iso_index;
    }
    return 0;
}

std::int32_t setting_min(const Limits& limits, Setting setting) noexcept {
    switch (setting) {
    case Setting::aperture:
        return limits.aperture_min;
    case Setting::shutter_speed:
        return limits.shutter_min;
    case Setting::iso:
        return limits.iso_min;
    }
    return 0;
}

std::int32_t setting_max(const Limits& limits, Setting setting) noexcept {
    switch (setting) {
    case Setting::aperture:
        return limits.aperture_max;
    case Setting::shutter_speed:
        return limits.shutter_max;
    case Setting::iso:
        return limits.iso_max;
    }
    return -1;
}

void set_setting_index(Exposure& value, Setting setting,
                       std::int32_t index) noexcept {
    switch (setting) {
    case Setting::aperture:
        value.aperture_index = index;
        break;
    case Setting::shutter_speed:
        value.shutter_index = index;
        break;
    case Setting::iso:
        value.iso_index = index;
        break;
    }
}

std::int32_t light_sense(Setting setting) noexcept {
    return setting == Setting::aperture ? -1 : 1;
}

} // namespace

ExposureStatus compensate_equivalence(const Exposure& value, Setting modified,
                              std::int32_t new_index, Setting locked,
                              Exposure& result, const Limits& limits) noexcept {
    const ExposureStatus limits_status = validate_limits(limits);
    if (limits_status != ExposureStatus::ok) {
        return limits_status;
    }
    if (!is_valid_setting(modified) || !is_valid_setting(locked) ||
        modified == locked) {
        return ExposureStatus::invalid_argument;
    }
    const ExposureStatus value_status = validate(value, limits);
    if (value_status != ExposureStatus::ok) {
        return value_status;
    }
    if (new_index < setting_min(limits, modified) ||
        new_index > setting_max(limits, modified)) {
        return ExposureStatus::index_out_of_range;
    }

    Setting compensation = Setting::aperture;
    for (const Setting candidate : {Setting::aperture, Setting::shutter_speed,
                                    Setting::iso}) {
        if (candidate != modified && candidate != locked) {
            compensation = candidate;
            break;
        }
    }

    const std::int32_t difference = new_index - setting_index(value, modified);
    const std::int32_t compensated_index =
        setting_index(value, compensation) -
        light_sense(modified) * light_sense(compensation) * difference;
    if (compensated_index < setting_min(limits, compensation) ||
        compensated_index > setting_max(limits, compensation)) {
        return ExposureStatus::compensation_limit;
    }

    Exposure candidate = value;
    set_setting_index(candidate, modified, new_index);
    set_setting_index(candidate, compensation, compensated_index);
    result = candidate;
    return ExposureStatus::ok;
}

ExposureStatus nd_preset_density_thirds(NdPreset preset,
                                std::int32_t& density_thirds) noexcept {
    std::int32_t value = 0;
    switch (preset) {
    case NdPreset::none:
        value = 0;
        break;
    case NdPreset::nd8:
        value = 9;
        break;
    case NdPreset::nd64:
        value = 18;
        break;
    case NdPreset::nd1000:
        value = 30;
        break;
    default:
        return ExposureStatus::invalid_argument;
    }
    density_thirds = value;
    return ExposureStatus::ok;
}

ExposureStatus default_nd_compensation_setting(Setting locked,
                                       Setting& compensation_setting) noexcept {
    if (!is_valid_setting(locked)) {
        return ExposureStatus::invalid_argument;
    }
    compensation_setting = locked == Setting::shutter_speed
                               ? Setting::aperture
                               : Setting::shutter_speed;
    return ExposureStatus::ok;
}

ExposureStatus compensate_nd(const Exposure& value, std::int32_t new_nd_density_thirds,
                     Setting compensation_setting, Exposure& result,
                     const Limits& limits) noexcept {
    const ExposureStatus limits_status = validate_limits(limits);
    if (limits_status != ExposureStatus::ok) {
        return limits_status;
    }
    if (!is_valid_setting(compensation_setting)) {
        return ExposureStatus::invalid_argument;
    }
    const ExposureStatus value_status = validate(value, limits);
    if (value_status != ExposureStatus::ok) {
        return value_status;
    }
    if (new_nd_density_thirds < 0 || new_nd_density_thirds > limits.nd_max_thirds) {
        return ExposureStatus::index_out_of_range;
    }

    const std::int32_t density_difference =
        new_nd_density_thirds - value.nd_density_thirds;
    const std::int64_t compensated_index =
        static_cast<std::int64_t>(setting_index(value, compensation_setting)) +
        static_cast<std::int64_t>(light_sense(compensation_setting)) *
            density_difference;
    if (compensated_index < setting_min(limits, compensation_setting) ||
        compensated_index > setting_max(limits, compensation_setting)) {
        return ExposureStatus::compensation_limit;
    }

    Exposure candidate = value;
    set_setting_index(candidate, compensation_setting,
                      static_cast<std::int32_t>(compensated_index));
    candidate.nd_density_thirds = new_nd_density_thirds;
    result = candidate;
    return ExposureStatus::ok;
}

} // namespace phanelie::exposure
