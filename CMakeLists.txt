cmake_minimum_required(VERSION 3.28)

option(ZENER_ENABLE_UI "Build the Qt desktop interface" OFF)
if(ZENER_ENABLE_UI)
    list(APPEND VCPKG_MANIFEST_FEATURES ui)
endif()

project(Zener LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ZENER_ENABLE_PCB "Build the pcb module" OFF)
option(ZENER_ENABLE_RENDER3D "Build the render3d module" OFF)

list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)

include(CompilerWarnings)
include(Sanitizers)
include(RequireNgspice)

find_package(GTest CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(nlohmann_json_schema_validator CONFIG REQUIRED)
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
include(ZenerTesting)

if(ZENER_ENABLE_UI)
    find_package(Qt6 6.11.2 EXACT CONFIG REQUIRED COMPONENTS OpenGLWidgets Widgets)
endif()

enable_testing()
add_subdirectory(modules/contracts)
add_subdirectory(modules/calc)
add_subdirectory(modules/instruments)
add_subdirectory(modules/library)
add_subdirectory(modules/schematic)
add_subdirectory(modules/sim)
add_subdirectory(modules/session)
if(ZENER_ENABLE_UI)
    add_subdirectory(modules/ui)
endif()
add_subdirectory(apps/zener-spice-worker)
if(ZENER_ENABLE_UI)
    add_subdirectory(apps/zener)
endif()
add_subdirectory(tests)
