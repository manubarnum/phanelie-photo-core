cmake_minimum_required(VERSION 3.20)

project(PhaneliePhotoCore VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(GenerateExportHeader)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(PHANELIE_TESTS_DEFAULT ON)
else()
    set(PHANELIE_TESTS_DEFAULT OFF)
endif()
option(PHANELIE_BUILD_TESTS "Build the test suite" ${PHANELIE_TESTS_DEFAULT})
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
    src/exposure/exposure.cpp
    src/exposure/compensation.cpp
)
add_library(Phanelie::PhotoCore ALIAS phanelie_photo_core)
set_target_properties(phanelie_photo_core PROPERTIES
    EXPORT_NAME PhotoCore
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
    POSITION_INDEPENDENT_CODE ON
)

target_include_directories(phanelie_photo_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_features(phanelie_photo_core PUBLIC cxx_std_17)

generate_export_header(phanelie_photo_core
    BASE_NAME PHANELIE_PHOTO_CORE
    EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/generated/include/phanelie/export.h
    EXPORT_MACRO_NAME PHANELIE_PHOTO_CORE_EXPORT
    STATIC_DEFINE PHANELIE_PHOTO_CORE_STATIC
)

if(NOT PHANELIE_BUILD_SHARED)
    target_compile_definitions(phanelie_photo_core PUBLIC PHANELIE_PHOTO_CORE_STATIC)
endif()

if(PHANELIE_BUILD_TESTS AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    enable_testing()
    add_executable(phanelie_core_tests tests/test_main.cpp)
    target_link_libraries(phanelie_core_tests PRIVATE Phanelie::PhotoCore)
    add_test(NAME phanelie_core_tests COMMAND phanelie_core_tests)

    add_executable(phanelie_exposure_tests tests/test_exposure.cpp)
    target_link_libraries(phanelie_exposure_tests PRIVATE Phanelie::PhotoCore)
    add_test(NAME phanelie_exposure_tests COMMAND phanelie_exposure_tests)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_executable(phanelie_exposure_fast_math_tests
            tests/test_exposure.cpp
            src/exposure/exposure.cpp
            src/exposure/compensation.cpp
        )
        target_include_directories(phanelie_exposure_fast_math_tests PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
            ${CMAKE_CURRENT_BINARY_DIR}/generated/include
        )
        target_compile_features(phanelie_exposure_fast_math_tests PRIVATE cxx_std_17)
        target_compile_options(phanelie_exposure_fast_math_tests PRIVATE -ffast-math)
        target_compile_definitions(phanelie_exposure_fast_math_tests PRIVATE
            PHANELIE_PHOTO_CORE_STATIC)
        add_test(NAME phanelie_exposure_fast_math_tests
                 COMMAND phanelie_exposure_fast_math_tests)
    endif()
endif()

install(TARGETS phanelie_photo_core
    EXPORT PhaneliePhotoCoreTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/generated/include/phanelie/export.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/phanelie
)
install(EXPORT PhaneliePhotoCoreTargets
    NAMESPACE Phanelie::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/PhaneliePhotoCore
)

set(PHANELIE_PACKAGE_INSTALL_DIR
    ${CMAKE_INSTALL_LIBDIR}/cmake/PhaneliePhotoCore)
configure_package_config_file(
    cmake/PhaneliePhotoCoreConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/PhaneliePhotoCoreConfig.cmake
    INSTALL_DESTINATION ${PHANELIE_PACKAGE_INSTALL_DIR}
)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/PhaneliePhotoCoreConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMinorVersion
)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/PhaneliePhotoCoreConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/PhaneliePhotoCoreConfigVersion.cmake
    DESTINATION ${PHANELIE_PACKAGE_INSTALL_DIR}
)
