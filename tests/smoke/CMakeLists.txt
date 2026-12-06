set(NGSPICE_FIXTURE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/ngspice_fixture)
set(NGSPICE_FIXTURE_WORK_DIR ${CMAKE_CURRENT_BINARY_DIR}/ngspice_fixture)

function(add_ngspice_check name pc_dir expect reconfigure_pc_dir)
    add_test(
        NAME ${name}
        COMMAND ${CMAKE_COMMAND}
                -DFIXTURE_DIR=${NGSPICE_FIXTURE_DIR}
                -DBUILD_DIR=${NGSPICE_FIXTURE_WORK_DIR}/${name}
                -DPC_DIR=${pc_dir}
                -DRECONFIGURE_PC_DIR=${reconfigure_pc_dir}
                -DZENER_CMAKE_DIR=${PROJECT_SOURCE_DIR}/cmake
                -DEXPECT=${expect}
                "-DERROR_PATTERNS=${ARGN}"
                -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckNgspiceDiscovery.cmake)
endfunction()

function(add_ngspice_discovery_test name pc_dir expect)
    add_ngspice_check(${name} ${pc_dir} ${expect} "" ${ARGN})
endfunction()

add_ngspice_discovery_test(NgspiceMissingFailsConfiguration
    ${NGSPICE_FIXTURE_WORK_DIR}/pc_empty failure
    "45\\.2" "not found" "apt install libngspice0-dev")

add_ngspice_discovery_test(NgspiceWrongVersionFailsConfiguration
    ${NGSPICE_FIXTURE_DIR}/pc_wrong_version failure
    "45\\.2" "45\\.1" "apt install libngspice0-dev")

add_ngspice_discovery_test(NgspiceExactVersionPassesConfiguration
    ${NGSPICE_FIXTURE_DIR}/pc_exact_version success)

add_ngspice_check(NgspiceReconfigureWithWrongVersionFails
    ${NGSPICE_FIXTURE_DIR}/pc_exact_version failure ${NGSPICE_FIXTURE_DIR}/pc_wrong_version
    "45\\.2" "45\\.1" "apt install libngspice0-dev")

add_ngspice_check(NgspiceReconfigureWithMissingFails
    ${NGSPICE_FIXTURE_DIR}/pc_exact_version failure ${NGSPICE_FIXTURE_WORK_DIR}/pc_empty
    "45\\.2" "not found" "apt install libngspice0-dev")

zener_add_gtest(BuildSmokeTests
    SOURCES BuildSmokeTests.cpp
    LIBRARIES nlohmann_json::nlohmann_json)
