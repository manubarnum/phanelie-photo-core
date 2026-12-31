#include "phanelie/version.h"

#include <cstdlib>
#include <iostream>
#include <string>

int main() {
    const auto v = phanelie::version();

    if (v.major != 0 || v.minor != 1 || v.patch != 0) {
        std::cerr << "Unexpected library version\n";
        return EXIT_FAILURE;
    }

    if (std::string(phanelie::version_string()) != "0.1.0") {
        std::cerr << "Unexpected version string\n";
        return EXIT_FAILURE;
    }

    std::cout << "All initial tests passed.\n";
    return EXIT_SUCCESS;
}
