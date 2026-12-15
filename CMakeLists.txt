# ESP-IDF project file. PlatformIO builds it with framework = espidf.
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# One component lock per chip (dependencies.lock.esp32, .esp32s3): a shared
# one would be rewritten every time the build switches boards
idf_build_set_property(DEPENDENCIES_LOCK "${CMAKE_SOURCE_DIR}/dependencies.lock.${IDF_TARGET}")
set(PROJECT_VER "1.1.0")
project(cyd_jk_bms)
