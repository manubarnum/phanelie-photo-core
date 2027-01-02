cmake_minimum_required(VERSION 3.20)

project(PhaneliePhotoCoreConsumer LANGUAGES CXX)

find_package(PhaneliePhotoCore CONFIG REQUIRED)

add_executable(phanelie_photo_core_consumer main.cpp)
target_link_libraries(phanelie_photo_core_consumer PRIVATE Phanelie::PhotoCore)
