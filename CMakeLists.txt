cmake_minimum_required(VERSION 3.28)
project(Zener LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ZENER_ENABLE_PCB "Build the pcb module" OFF)
option(ZENER_ENABLE_RENDER3D "Build the render3d module" OFF)

list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)

include(CompilerWarnings)
include(Sanitizers)
find_package(SystemNgspice REQUIRED)

find_package(GTest CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
include(ZenerTesting)

enable_testing()
add_subdirectory(modules/sim)
add_subdirectory(apps/zener-spice-worker)
add_subdirectory(tests)
