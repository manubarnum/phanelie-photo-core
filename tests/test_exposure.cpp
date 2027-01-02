#include "phanelie/exposure.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>

namespace {

using phanelie::exposure::Exposure;
using phanelie::exposure::Limits;
using phanelie::exposure::NdPreset;
using phanelie::exposure::PhysicalExposure;
using phanelie::exposure::Setting;
using phanelie::exposure::ExposureStatus;

int failures = 0;

void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

bool close_to(double actual, double expected, double tolerance = 1e-10) {
    return std::abs(actual - expected) <= tolerance;
}

bool same(const Exposure& left, const Exposure& right) {
    return left.aperture_index == right.aperture_index &&
           left.shutter_index == right.shutter_index &&
           left.iso_index == right.iso_index &&
           left.nd_density_thirds == right.nd_density_thirds;
}

bool same(const phanelie::exposure::ContinuousPosition& left,
          const phanelie::exposure::ContinuousPosition& right) {
    return left.aperture_index == right.aperture_index &&
           left.shutter_index == right.shutter_index &&
           left.iso_index == right.iso_index;
}

void set_double_bits(double& value, std::uint64_t bits) {
    volatile std::uint64_t stored_bits = bits;
    volatile unsigned char* destination =
        reinterpret_cast<volatile unsigned char*>(&value);
    const volatile unsigned char* source =
        reinterpret_cast<const volatile unsigned char*>(&stored_bits);
    for (std::size_t i = 0; i < sizeof(value); ++i) {
        destination[i] = source[i];
    }
}

void test_tables_and_exact_values() {
    using namespace phanelie::exposure;

    std::uint32_t count = 0;
    expect(nominal_table_size(Setting::aperture, count) == ExposureStatus::ok && count == 25,
           "aperture table contains 25 positions");
    expect(nominal_table_size(Setting::shutter_speed, count) == ExposureStatus::ok && count == 52,
           "shutter table contains 52 positions");
    expect(nominal_table_size(Setting::iso, count) == ExposureStatus::ok && count == 25,
           "ISO table contains 25 positions");

    constexpr std::array<double, 25> expected_apertures{
        1.4, 1.6, 1.8, 2.0, 2.2, 2.5, 2.8, 3.2, 3.5, 4.0, 4.5, 5.0, 5.6,
        6.3, 7.1, 8.0, 9.0, 10.0, 11.0, 13.0, 14.0, 16.0, 18.0, 20.0, 22.0};
    constexpr std::array<double, 52> expected_shutters{
        1.0 / 4000.0, 1.0 / 3200.0, 1.0 / 2500.0, 1.0 / 2000.0,
        1.0 / 1600.0, 1.0 / 1250.0, 1.0 / 1000.0, 1.0 / 800.0,
        1.0 / 640.0, 1.0 / 500.0, 1.0 / 400.0, 1.0 / 320.0,
        1.0 / 250.0, 1.0 / 200.0, 1.0 / 160.0, 1.0 / 125.0,
        1.0 / 100.0, 1.0 / 80.0, 1.0 / 60.0, 1.0 / 50.0,
        1.0 / 40.0, 1.0 / 30.0, 1.0 / 25.0, 1.0 / 20.0,
        1.0 / 15.0, 1.0 / 13.0, 1.0 / 10.0, 1.0 / 8.0,
        1.0 / 6.0, 1.0 / 5.0, 1.0 / 4.0, 0.3,
        0.4, 0.5, 0.6, 0.8, 1.0, 1.3, 1.6, 2.0,
        2.5, 3.2, 4.0, 5.0, 6.0, 8.0, 10.0, 13.0,
        15.0, 20.0, 25.0, 30.0};
    constexpr std::array<double, 25> expected_isos{
        100.0, 125.0, 160.0, 200.0, 250.0, 320.0, 400.0, 500.0, 640.0,
        800.0, 1000.0, 1250.0, 1600.0, 2000.0, 2500.0, 3200.0, 4000.0,
        5000.0, 6400.0, 8000.0, 10000.0, 12800.0, 16000.0, 20000.0,
        25600.0};

    for (std::size_t index = 0; index < expected_apertures.size(); ++index) {
        double value = 0.0;
        expect(nominal_table_value(Setting::aperture,
                                   static_cast<std::int32_t>(index), value) ==
                   ExposureStatus::ok &&
                   close_to(value, expected_apertures[index]),
               "every nominal aperture matches the Phanelie table");
    }
    for (std::size_t index = 0; index < expected_shutters.size(); ++index) {
        double value = 0.0;
        expect(nominal_table_value(Setting::shutter_speed,
                                   static_cast<std::int32_t>(index), value) ==
                   ExposureStatus::ok &&
                   close_to(value, expected_shutters[index]),
               "every nominal shutter time matches the Phanelie table");
    }
    for (std::size_t index = 0; index < expected_isos.size(); ++index) {
        double value = 0.0;
        expect(nominal_table_value(Setting::iso,
                                   static_cast<std::int32_t>(index), value) ==
                   ExposureStatus::ok &&
                   close_to(value, expected_isos[index]),
               "every nominal ISO matches the Phanelie table");
    }

    for (const Setting setting : {Setting::aperture, Setting::shutter_speed,
                                  Setting::iso}) {
        std::uint32_t table_count = 0;
        expect(nominal_table_size(setting, table_count) == ExposureStatus::ok,
               "all settings expose a nominal table");
        double previous = 0.0;
        for (std::uint32_t index = 0; index < table_count; ++index) {
            double current = 0.0;
            expect(nominal_table_value(setting, static_cast<std::int32_t>(index),
                                       current) == ExposureStatus::ok &&
                       current > previous,
                   "nominal table values are positive and strictly increasing");
            previous = current;
        }
    }

    double nominal = 0.0;
    double exact = 0.0;
    expect(nominal_table_value(Setting::aperture, 12, nominal) == ExposureStatus::ok &&
               close_to(nominal, 5.6),
           "nominal aperture value remains 5.6 at index 12");
    expect(exact_aperture_f_number(12, exact) == ExposureStatus::ok &&
               close_to(exact, 5.65685424949238),
           "exact aperture value at index 12 is not the nominal display value");
    expect(nominal_table_value(Setting::shutter_speed, 15, nominal) == ExposureStatus::ok &&
               close_to(nominal, 1.0 / 125.0),
           "nominal shutter index 15 is 1/125 second");
    expect(exact_shutter_time_seconds(15, exact) == ExposureStatus::ok &&
               close_to(exact, 1.0 / 128.0),
           "exact shutter index 15 is 1/128 second");
    expect(nominal_table_value(Setting::iso, 1, nominal) == ExposureStatus::ok &&
               close_to(nominal, 125.0),
           "nominal ISO index 1 is 125");
    expect(exact_iso_value(1, exact) == ExposureStatus::ok &&
               close_to(exact, 125.99210498948732),
           "exact ISO index 1 is derived from the one-third-stop formula");

    expect(exact_aperture_f_number(0, exact) == ExposureStatus::ok &&
               close_to(exact, std::sqrt(2.0)),
           "exact aperture index 0 is square root of 2");
    expect(exact_aperture_f_number(15, exact) == ExposureStatus::ok && close_to(exact, 8.0),
           "exact aperture index 15 is 8");
    expect(exact_aperture_f_number(24, exact) == ExposureStatus::ok &&
               close_to(exact, 22.62741699796952),
           "exact aperture index 24 uses the formula rather than nominal 22");
    expect(exact_shutter_time_seconds(0, exact) == ExposureStatus::ok &&
               close_to(exact, 1.0 / 4096.0),
           "exact shutter index 0 is 1/4096 second");
    expect(exact_shutter_time_seconds(36, exact) == ExposureStatus::ok && close_to(exact, 1.0),
           "exact shutter index 36 is one second");
    expect(exact_shutter_time_seconds(51, exact) == ExposureStatus::ok && close_to(exact, 32.0),
           "exact shutter index 51 is 32 seconds");
    expect(exact_iso_value(0, exact) == ExposureStatus::ok && close_to(exact, 100.0),
           "exact ISO index 0 is 100");
    expect(exact_iso_value(6, exact) == ExposureStatus::ok && close_to(exact, 400.0),
           "exact ISO index 6 is 400");
    expect(exact_iso_value(24, exact) == ExposureStatus::ok && close_to(exact, 25600.0),
           "exact ISO index 24 is 25600");

    for (std::int32_t index = 0; index < 25; ++index) {
        expect(exact_aperture_f_number(index, exact) == ExposureStatus::ok &&
                   close_to(exact, std::pow(2.0, (index + 3.0) / 6.0)),
               "every aperture index follows the exact formula");
        expect(exact_iso_value(index, exact) == ExposureStatus::ok &&
                   close_to(exact, 100.0 * std::pow(2.0, index / 3.0)),
               "every ISO index follows the exact formula");
    }
    for (std::int32_t index = 0; index < 52; ++index) {
        expect(exact_shutter_time_seconds(index, exact) == ExposureStatus::ok &&
                   close_to(exact, std::pow(2.0, (index - 36.0) / 3.0)),
               "every shutter index follows the exact formula");
    }

    double lower = 0.0;
    double upper = 0.0;
    expect(exact_aperture_f_number(15, lower) == ExposureStatus::ok &&
               exact_aperture_f_number(18, upper) == ExposureStatus::ok &&
               close_to(upper / lower, std::sqrt(2.0)),
           "three aperture indices change f-number by square root of 2");

    const double unchanged = 123.0;
    exact = unchanged;
    expect(exact_shutter_time_seconds(52, exact) == ExposureStatus::index_out_of_range &&
               exact == unchanged,
           "out-of-range exact conversion leaves output unchanged");
    count = 77;
    expect(nominal_table_size(static_cast<Setting>(99), count) ==
                   ExposureStatus::invalid_argument &&
               count == 77,
           "invalid table selector leaves output unchanged");
}

void test_positions_and_nearest_indices() {
    using namespace phanelie::exposure;

    ContinuousPosition position{};
    expect(continuous_position({2.0, 1.0, 400.0}, position) == ExposureStatus::ok,
           "continuous position accepts finite positive physical settings");
    expect(close_to(position.aperture_index, 3.0) &&
               close_to(position.shutter_index, 36.0) &&
               close_to(position.iso_index, 6.0),
           "continuous positions match the logarithmic definitions");

    expect(continuous_position({1.8, 1.0 / 8000.0, 50.0}, position) == ExposureStatus::ok &&
               position.shutter_index < 0.0 && position.iso_index < 0.0,
           "continuous positions remain unbounded outside the tables");
    expect(continuous_position(
               {1.8, 1.0, std::numeric_limits<double>::denorm_min()},
               position) == ExposureStatus::ok &&
               position.iso_index < -3000.0 && position.iso_index > -4000.0,
           "continuous ISO position remains finite for every positive finite input");

    Exposure indices{};
    expect(nearest_table_indices({5.6, 1.0 / 125.0, 1000.0}, indices) ==
                   ExposureStatus::ok && same(indices, Exposure{12, 15, 10, 0}),
           "f/5.6 and ISO 1000 map to indices 12 and 10");
    expect(nearest_table_indices({1.8, 1.0 / 15.0, 800.0}, indices) == ExposureStatus::ok &&
               same(indices, Exposure{2, 24, 9, 0}),
           "physical values map to nearest Phanelie indices");
    expect(nearest_table_indices({1.8, 1.0 / 8000.0, 50.0}, indices) == ExposureStatus::ok &&
               same(indices, Exposure{2, 0, 0, 0}),
           "nearest indices clamp physical values to default table bounds");

    indices.nd_density_thirds = 30;
    expect(nearest_table_indices({1.8, 1.0 / 15.0, 800.0}, indices) == ExposureStatus::ok &&
               indices.nd_density_thirds == 0,
           "nearest_table_indices always clears ND density to zero");

    Limits custom;
    custom.aperture_min = 3;
    custom.aperture_max = 18;
    custom.shutter_min = 6;
    custom.shutter_max = 45;
    custom.iso_min = 3;
    custom.iso_max = 21;
    custom.nd_max_thirds = 30;
    expect(validate_limits(custom) == ExposureStatus::ok,
           "narrow custom settings and ND limits are valid");
    expect(validate(Exposure{6, 6, 3, 30}, custom) == ExposureStatus::ok,
           "inclusive custom setting and ND boundaries are accepted");
    expect(validate(Exposure{2, 6, 3, 30}, custom) == ExposureStatus::index_out_of_range,
           "exposure outside custom aperture range is rejected");
    expect(nearest_table_indices({1.4, 1.0 / 10000.0, 50.0}, indices, custom) ==
                   ExposureStatus::ok &&
               same(indices, Exposure{3, 6, 3, 0}),
           "custom index limits clamp to the configured inclusive ranges");

    const Exposure unchanged{7, 8, 9, 10};
    indices = unchanged;
    expect(continuous_position({0.0, 1.0, 100.0}, position) ==
                   ExposureStatus::invalid_argument,
           "non-positive physical values are rejected");
    // Build exceptional values from bytes, including signaling NaNs, so no
    // floating-point operation can quiet or simplify them before validation.
    const std::uint64_t invalid_bits[] = {
        UINT64_C(0x7ff8000000000001), UINT64_C(0xfff8000000000001), // quiet NaN +/-
        UINT64_C(0x7ff0000000000001), UINT64_C(0xfff0000000000001), // signaling NaN +/-
        UINT64_C(0x7ff0000000000000), UINT64_C(0xfff0000000000000), // infinity +/-
    };
    // Keep the original aperture/nearest validation cases intact as well.
    const std::uint64_t original_invalid_bits[] = {
        UINT64_C(0x7ff8000000000001), UINT64_C(0xfff8000000000001),
        UINT64_C(0x7ff0000000000000), UINT64_C(0xfff0000000000000),
        UINT64_C(0x0000000000000000), UINT64_C(0x8000000000000000),
        UINT64_C(0x8000000000000001), UINT64_C(0xffefffffffffffff)};
    for (const std::uint64_t bits : original_invalid_bits) {
        PhysicalExposure physical{1.8, 1.0, 100.0};
        set_double_bits(physical.aperture_f_number, bits);
        indices = unchanged;
        expect(nearest_table_indices(physical, indices) ==
                       ExposureStatus::invalid_argument && same(indices, unchanged),
               "IEEE-754 invalid aperture bits are rejected with unchanged outputs");
    }
    const ContinuousPosition unchanged_position{11.0, 12.0, 13.0};
    constexpr int kApertureField = 0;
    constexpr int kShutterField = 1;
    constexpr int kIsoField = 2;
    for (const std::uint64_t bits : invalid_bits) {
        for (const int field : {kApertureField, kShutterField, kIsoField}) {
            PhysicalExposure physical{1.8, 1.0, 100.0};
            if (field == kApertureField) {
                set_double_bits(physical.aperture_f_number, bits);
            } else if (field == kShutterField) {
                set_double_bits(physical.shutter_time_seconds, bits);
            } else {
                set_double_bits(physical.iso_value, bits);
            }

            ContinuousPosition position = unchanged_position;
            expect(continuous_position(physical, position) ==
                           ExposureStatus::invalid_argument &&
                       same(position, unchanged_position),
                   "continuous_position rejects every NaN/infinity field and preserves output");

            indices = unchanged;
            expect(nearest_table_indices(physical, indices) ==
                           ExposureStatus::invalid_argument && same(indices, unchanged),
                   "nearest_table_indices rejects every NaN/infinity field and preserves output");

            std::int64_t invalid_delta = 4321;
            expect(photo_delta_thirds(physical, Exposure{}, invalid_delta) ==
                           ExposureStatus::invalid_argument && invalid_delta == 4321,
                   "photo_delta_thirds rejects every NaN/infinity field and preserves output");
        }
    }
    PhysicalExposure positive_subnormal{1.8, 1.0, 100.0};
    set_double_bits(positive_subnormal.aperture_f_number, UINT64_C(1));
    ContinuousPosition subnormal_position{};
    expect(continuous_position(positive_subnormal, subnormal_position) ==
                   ExposureStatus::ok && subnormal_position.aperture_index < -6400.0,
           "positive subnormal supplied by its raw bits is accepted");
    PhysicalExposure maximum_finite{1.8, 1.0, 100.0};
    set_double_bits(maximum_finite.aperture_f_number,
                    UINT64_C(0x7fefffffffffffff));
    expect(continuous_position(maximum_finite, subnormal_position) ==
                   ExposureStatus::ok && subnormal_position.aperture_index > 6000.0,
           "largest finite binary64 supplied by its raw bits is accepted");
    Limits bad_limits;
    bad_limits.aperture_min = 25;
    expect(nearest_table_indices({2.0, 1.0, 100.0}, indices, bad_limits) ==
                   ExposureStatus::invalid_limits &&
               same(indices, unchanged),
           "invalid limits are rejected without changing outputs");
    bad_limits = Limits{};
    bad_limits.nd_max_thirds = -1;
    expect(validate_limits(bad_limits) == ExposureStatus::invalid_limits,
           "negative configurable ND maximum is invalid");
}

void test_validation_and_deltas() {
    using namespace phanelie::exposure;

    expect(validate(Exposure{}) == ExposureStatus::ok, "default exposure is valid");
    expect(validate(Exposure{25, 15, 0, 0}) == ExposureStatus::index_out_of_range,
           "aperture index above the table is rejected");
    expect(validate(Exposure{15, 15, 0, -1}) == ExposureStatus::index_out_of_range,
           "negative ND density is rejected");

    std::int64_t delta = 999;
    expect(relative_delta_thirds({12, 12, 0, 0}, {15, 15, 0, 0}, delta) ==
                   ExposureStatus::ok &&
               delta == 0,
           "equivalent aperture and shutter changes produce zero delta");
    expect(relative_delta_thirds({18, 15, 0, 0}, {15, 15, 0, 0}, delta) ==
                   ExposureStatus::ok &&
               delta == -3,
           "f/8 to f/11 is minus one IL");
    expect(relative_delta_thirds({15, 19, 0, 0}, {15, 15, 0, 0}, delta) ==
                   ExposureStatus::ok &&
               delta == 4,
           "four shutter indices add four thirds");
    expect(relative_delta_thirds({15, 15, 6, 0}, {15, 15, 0, 0}, delta) ==
                   ExposureStatus::ok &&
               delta == 6,
           "ISO 100 to ISO 400 adds two IL");
    expect(relative_delta_thirds({18, 15, 0, 30}, {18, 15, 0, 0}, delta) ==
                   ExposureStatus::ok &&
               delta == -30,
           "ND1000 density contributes minus ten IL");
    expect(relative_delta_thirds({0, 51, 24, 0}, {24, 0, 0, 45}, delta) ==
                   ExposureStatus::ok &&
               delta == 144,
           "full setting and ND ranges produce the expected extreme delta");
    Limits limited_aperture;
    limited_aperture.aperture_min = 6;
    limited_aperture.aperture_max = 18;
    expect(relative_delta_thirds({6, 15, 0, 0}, {0, 15, 0, 0}, delta,
                                 limited_aperture) == ExposureStatus::ok &&
               delta == -6,
           "custom-limited f/2.8 current setting accepts physical-table f/1.4 reference");
    Limits extended_reference;
    extended_reference.nd_max_thirds = 60;
    expect(relative_delta_thirds({12, 20, 9, 50}, {12, 20, 9, 50}, delta,
                                 extended_reference) == ExposureStatus::ok &&
               delta == 0,
           "reference accepts ND up to max(45, configured ND limit)");
    delta = 777;
    expect(relative_delta_thirds({12, 20, 9, 61}, {12, 20, 9, 50}, delta,
                                 extended_reference) ==
                   ExposureStatus::index_out_of_range && delta == 777,
           "current exposure remains subject to custom ND limit");
    Limits extended_nd;
    extended_nd.nd_max_thirds = std::numeric_limits<std::int32_t>::max();
    expect(relative_delta_thirds(
               {0, 51, 24, std::numeric_limits<std::int32_t>::max()},
               {24, 0, 0, 0}, delta, extended_nd) == ExposureStatus::ok &&
               delta == 99 - static_cast<std::int64_t>(
                                 std::numeric_limits<std::int32_t>::max()),
           "64-bit delta safely handles a configurable large ND limit");

    const PhysicalExposure in_table_photo{1.8, 1.0 / 15.0, 800.0};
    Exposure nearest{};
    expect(nearest_table_indices(in_table_photo, nearest) == ExposureStatus::ok &&
               photo_delta_thirds(in_table_photo, nearest, delta) == ExposureStatus::ok &&
               delta == 0,
           "physical photo inside tables has zero delta against nearest indices");
    const PhysicalExposure outside_photo{1.8, 1.0 / 8000.0, 50.0};
    expect(nearest_table_indices(outside_photo, nearest) == ExposureStatus::ok &&
               photo_delta_thirds(outside_photo, nearest, delta) == ExposureStatus::ok &&
               delta == 6,
           "out-of-table physical photo keeps Phanelie's plus-six-thirds correction");
    const Exposure selected_within_custom_limits{6, 6, 3, 9};
    std::int64_t default_photo_delta = -1;
    expect(photo_delta_thirds(outside_photo, selected_within_custom_limits,
                              default_photo_delta) == ExposureStatus::ok,
           "photo delta computes selected settings under default limits");
    Limits discriminating_minima;
    discriminating_minima.aperture_min = 2;
    discriminating_minima.shutter_min = 1;
    discriminating_minima.iso_min = 1;
    const PhysicalExposure discriminating_photo{1.8, 1.0 / 4000.0, 110.0};
    expect(photo_delta_thirds(discriminating_photo, Exposure{2, 1, 1, 0}, delta,
                              discriminating_minima) == ExposureStatus::ok &&
               delta == 2,
           "I1 discriminating custom-minimum case returns plus two thirds");
    Limits custom_a;
    custom_a.aperture_min = 6;
    custom_a.aperture_max = 18;
    custom_a.shutter_min = 6;
    custom_a.shutter_max = 45;
    custom_a.iso_min = 3;
    custom_a.iso_max = 21;
    custom_a.nd_max_thirds = 30;
    std::int64_t custom_photo_delta = -1;
    expect(photo_delta_thirds(outside_photo, selected_within_custom_limits,
                              custom_photo_delta, custom_a) == ExposureStatus::ok,
           "photo delta accepts selected settings inside custom limits");
    expect(custom_photo_delta == default_photo_delta,
           "narrow custom limits do not change photo delta");
    Limits custom_b;
    custom_b.aperture_min = 3;
    custom_b.aperture_max = 21;
    custom_b.shutter_min = 3;
    custom_b.shutter_max = 48;
    custom_b.iso_min = 0;
    custom_b.iso_max = 24;
    custom_b.nd_max_thirds = 45;
    expect(photo_delta_thirds(outside_photo, selected_within_custom_limits,
                              custom_photo_delta, custom_b) == ExposureStatus::ok &&
               custom_photo_delta == default_photo_delta,
           "photo delta is independent of custom table limits");

    delta = 999;
    expect(relative_delta_thirds({25, 15, 0, 0}, Exposure{}, delta) ==
                   ExposureStatus::index_out_of_range &&
               delta == 999,
           "invalid exposure leaves delta output unchanged");
}

void test_equivalence_compensation() {
    using namespace phanelie::exposure;

    Exposure result{2, 3, 4, 5};
    expect(compensate_equivalence({15, 12, 0, 0}, Setting::aperture, 18,
                                  Setting::iso, result) == ExposureStatus::ok &&
               same(result, Exposure{18, 15, 0, 0}),
           "T1: closing aperture compensates with shutter while ISO is locked");
    expect(compensate_equivalence({15, 12, 0, 0}, Setting::aperture, 18,
                                  Setting::shutter_speed, result) == ExposureStatus::ok &&
               same(result, Exposure{18, 12, 3, 0}),
           "T2: closing aperture compensates with ISO while shutter is locked");
    expect(compensate_equivalence({15, 12, 0, 9}, Setting::aperture, 16,
                                  Setting::iso, result) == ExposureStatus::ok &&
               same(result, Exposure{16, 13, 0, 9}),
           "one-third aperture move compensates exactly and preserves ND");
    expect(compensate_equivalence({18, 45, 0, 0}, Setting::aperture, 24,
                                  Setting::iso, result) == ExposureStatus::ok &&
               same(result, Exposure{24, 51, 0, 0}),
           "compensation exactly at the table boundary is accepted");

    result = {2, 3, 4, 5};
    const Exposure unchanged = result;
    expect(compensate_equivalence({18, 15, 0, 0}, Setting::shutter_speed, 39,
                                  Setting::iso, result) ==
                   ExposureStatus::compensation_limit &&
               same(result, unchanged),
           "compensation beyond a table returns a limit status without partial output");
    expect(compensate_equivalence({15, 12, 0, 0}, Setting::iso, 3,
                                  Setting::iso, result) == ExposureStatus::invalid_argument &&
               same(result, unchanged),
           "modified and locked settings must differ");
    expect(compensate_equivalence({15, 12, 0, 0}, Setting::aperture, 25,
                                  Setting::iso, result) ==
                   ExposureStatus::index_out_of_range &&
               same(result, unchanged),
           "target outside configured table is an index error");

    const Exposure start{12, 20, 9, 6};
    for (const Setting modified : {Setting::aperture, Setting::shutter_speed,
                                   Setting::iso}) {
        for (const Setting locked : {Setting::aperture, Setting::shutter_speed,
                                     Setting::iso}) {
            if (modified == locked) {
                continue;
            }
            std::uint32_t count = 0;
            expect(nominal_table_size(modified, count) == ExposureStatus::ok,
                   "compensation setting has a table size");
            for (std::int32_t target = 0;
                 target < static_cast<std::int32_t>(count); ++target) {
                Exposure candidate{};
                const ExposureStatus status = compensate_equivalence(
                    start, modified, target, locked, candidate);
                if (status == ExposureStatus::ok) {
                    std::int64_t resulting_delta = 999;
                    expect(validate(candidate) == ExposureStatus::ok,
                           "successful compensation returns valid exposure");
                    expect(relative_delta_thirds(candidate, start, resulting_delta) ==
                               ExposureStatus::ok &&
                               resulting_delta == 0,
                           "all successful compensations preserve exposure");
                } else {
                    expect(status == ExposureStatus::compensation_limit,
                           "failed valid compensation reports only table limit");
                }
            }
        }
    }
}

void test_nd_compensation() {
    using namespace phanelie::exposure;

    std::int32_t density = -1;
    expect(nd_preset_density_thirds(NdPreset::none, density) == ExposureStatus::ok && density == 0,
           "no filter preset has zero density");
    expect(nd_preset_density_thirds(NdPreset::nd8, density) == ExposureStatus::ok && density == 9,
           "ND8 preset is three IL");
    expect(nd_preset_density_thirds(NdPreset::nd64, density) == ExposureStatus::ok && density == 18,
           "ND64 preset is six IL");
    expect(nd_preset_density_thirds(NdPreset::nd1000, density) == ExposureStatus::ok &&
               density == 30,
           "ND1000 preset is ten nominal IL");

    Setting setting = Setting::iso;
    expect(default_nd_compensation_setting(Setting::iso, setting) == ExposureStatus::ok &&
               setting == Setting::shutter_speed,
           "ND defaults to shutter compensation unless shutter is locked");
    expect(default_nd_compensation_setting(Setting::shutter_speed, setting) ==
                   ExposureStatus::ok &&
               setting == Setting::aperture,
           "ND uses aperture when shutter is locked");

    Exposure result{};
    expect(compensate_nd({18, 15, 0, 0}, 30, Setting::shutter_speed, result) ==
                   ExposureStatus::ok &&
               same(result, Exposure{18, 45, 0, 30}),
           "ND1000 compensated by shutter changes 1/125 to 8 seconds");
    expect(compensate_nd({18, 15, 0, 0}, 9, Setting::aperture, result) ==
                   ExposureStatus::ok &&
               same(result, Exposure{9, 15, 0, 9}),
           "ND8 compensated by aperture opens from f/11 to f/4");
    expect(compensate_nd({18, 15, 0, 0}, 9, Setting::iso, result) == ExposureStatus::ok &&
               same(result, Exposure{18, 15, 9, 9}),
           "ND8 compensated by ISO raises ISO 100 to ISO 800");
    expect(compensate_nd({18, 45, 0, 30}, 0, Setting::shutter_speed, result) ==
                   ExposureStatus::ok &&
               same(result, Exposure{18, 15, 0, 0}),
           "removing ND reverses shutter compensation");

    result = {2, 3, 4, 5};
    const Exposure unchanged = result;
    expect(compensate_nd({18, 30, 0, 0}, 30, Setting::shutter_speed, result) ==
                   ExposureStatus::compensation_limit &&
               same(result, unchanged),
           "ND compensation at shutter limit has no partial result");
    expect(compensate_nd({18, 15, 0, 0}, 46, Setting::shutter_speed, result) ==
                   ExposureStatus::index_out_of_range &&
               same(result, unchanged),
           "ND density above configured maximum is rejected");

    const Exposure start{12, 20, 9, 6};
    for (const Setting compensation : {Setting::aperture, Setting::shutter_speed,
                                       Setting::iso}) {
        for (std::int32_t nd = 0; nd <= 45; ++nd) {
            Exposure candidate{};
            const ExposureStatus status = compensate_nd(start, nd, compensation, candidate);
            if (status == ExposureStatus::ok) {
                std::int64_t resulting_delta = 999;
                expect(validate(candidate) == ExposureStatus::ok,
                       "successful ND compensation returns valid exposure");
                expect(relative_delta_thirds(candidate, start, resulting_delta) ==
                           ExposureStatus::ok &&
                           resulting_delta == 0,
                       "all successful ND compensations preserve exposure");
            } else {
                expect(status == ExposureStatus::compensation_limit,
                       "failed valid ND compensation reports only table limit");
            }
        }
    }
}

} // namespace

int main() {
    test_tables_and_exact_values();
    test_positions_and_nearest_indices();
    test_validation_and_deltas();
    test_equivalence_compensation();
    test_nd_compensation();

    if (failures != 0) {
        std::cerr << failures << " exposure test(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All exposure lot 1 tests passed.\n";
    return EXIT_SUCCESS;
}
