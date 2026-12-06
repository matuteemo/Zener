cmake_minimum_required(VERSION 3.28)
project(ngspice_fixture LANGUAGES NONE)

list(APPEND CMAKE_MODULE_PATH "${ZENER_CMAKE_DIR}")
find_package(SystemNgspice REQUIRED)
