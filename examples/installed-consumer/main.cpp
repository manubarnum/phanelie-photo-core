#include "phanelie/exposure.h"

#include <iostream>

int main() {
    double shutter_seconds = 0.0;
    const auto status = phanelie::exposure::exact_shutter_time_seconds(
        15, shutter_seconds);
    if (status != phanelie::exposure::ExposureStatus::ok) {
        return 1;
    }

    std::cout << "Index 15 exact shutter duration: " << shutter_seconds << " s\n";
    return 0;
}
