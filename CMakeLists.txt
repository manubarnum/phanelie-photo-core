cmake_minimum_required(VERSION 3.20)

project(PhaneliePhotoCore VERSION 0.1.0 LANGUAGES CXX)

option(PHANELIE_BUILD_TESTS "Build the test suite" ON)
option(PHANELIE_BUILD_SHARED "Build a shared library suitable for FFI" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(PHANELIE_BUILD_SHARED)
    set(PHANELIE_LIBRARY_TYPE SHARED)
else()
    set(PHANELIE_LIBRARY_TYPE STATIC)
endif()

add_library(phanelie_photo_core ${PHANELIE_LIBRARY_TYPE}
    src/version.cpp
)
add_library(Phanelie::PhotoCore ALIAS phanelie_photo_core)

target_include_directories(phanelie_photo_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_features(phanelie_photo_core PUBLIC cxx_std_17)

if(PHANELIE_BUILD_TESTS)
    enable_testing()
    add_executable(phanelie_core_tests tests/test_main.cpp)
    target_link_libraries(phanelie_core_tests PRIVATE Phanelie::PhotoCore)
    add_test(NAME phanelie_core_tests COMMAND phanelie_core_tests)
endif()
