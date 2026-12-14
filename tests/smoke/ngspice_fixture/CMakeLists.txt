cmake_minimum_required(VERSION 3.28)
project(ngspice_fixture LANGUAGES NONE)

list(APPEND CMAKE_MODULE_PATH "${ZENER_CMAKE_DIR}")
include(RequireNgspice)

if(NOT TARGET Ngspice::Ngspice)
    message(FATAL_ERROR "RequireNgspice did not provide the target Ngspice::Ngspice")
endif()
