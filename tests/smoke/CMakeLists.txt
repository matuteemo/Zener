set(NGSPICE_FIXTURE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/ngspice_fixture)
set(NGSPICE_FIXTURE_WORK_DIR ${CMAKE_CURRENT_BINARY_DIR}/ngspice_fixture)

function(add_ngspice_check name prefix_dir expect reconfigure_prefix_dir)
    add_test(
        NAME ${name}
        COMMAND ${CMAKE_COMMAND}
                -DFIXTURE_DIR=${NGSPICE_FIXTURE_DIR}
                -DBUILD_DIR=${NGSPICE_FIXTURE_WORK_DIR}/${name}
                -DPREFIX_DIR=${prefix_dir}
                -DRECONFIGURE_PREFIX_DIR=${reconfigure_prefix_dir}
                -DZENER_CMAKE_DIR=${PROJECT_SOURCE_DIR}/cmake
                -DEXPECT=${expect}
                "-DERROR_PATTERNS=${ARGN}"
                -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckNgspiceDiscovery.cmake)
endfunction()

function(add_ngspice_discovery_test name prefix_dir expect)
    add_ngspice_check(${name} ${prefix_dir} ${expect} "" ${ARGN})
endfunction()

add_ngspice_discovery_test(NgspiceMissingFailsConfiguration
    ${NGSPICE_FIXTURE_WORK_DIR}/prefix_empty failure
    "45\\.2" "not found" "vcpkg")

add_ngspice_discovery_test(NgspiceWrongVersionFailsConfiguration
    ${NGSPICE_FIXTURE_DIR}/prefix_wrong_version failure
    "45\\.2" "45\\.1" "vcpkg")

add_ngspice_discovery_test(NgspiceExactVersionPassesConfiguration
    ${NGSPICE_FIXTURE_DIR}/prefix_exact_version success)

add_ngspice_check(NgspiceReconfigureWithWrongVersionFails
    ${NGSPICE_FIXTURE_DIR}/prefix_exact_version failure ${NGSPICE_FIXTURE_DIR}/prefix_wrong_version
    "45\\.2" "45\\.1" "vcpkg")

add_ngspice_check(NgspiceReconfigureWithMissingFails
    ${NGSPICE_FIXTURE_DIR}/prefix_exact_version failure ${NGSPICE_FIXTURE_WORK_DIR}/prefix_empty
    "45\\.2" "not found" "vcpkg")

get_target_property(NGSPICE_LIBRARY Ngspice::Ngspice IMPORTED_LOCATION)
get_filename_component(NGSPICE_LIBRARY_DIR "${NGSPICE_LIBRARY}" DIRECTORY)
add_test(
    NAME NgspiceHasNoRestrictedModels
    COMMAND ${CMAKE_COMMAND}
            -DLIBRARY=${NGSPICE_LIBRARY}
            -DCOPYRIGHT=${NGSPICE_LIBRARY_DIR}/../share/ngspice/copyright
            -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckNgspiceModels.cmake)

zener_add_gtest(BuildSmokeTests
    SOURCES BuildSmokeTests.cpp
    LIBRARIES nlohmann_json::nlohmann_json)

if(ZENER_ENABLE_UI)
    zener_add_gtest(QtSmokeTests
        SOURCES QtSmokeTests.cpp
        LIBRARIES Qt6::Widgets
        ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
    qt_import_plugins(QtSmokeTests INCLUDE Qt6::QOffscreenIntegrationPlugin)

    zener_add_gtest(QtDisplaySmokeTests
        SOURCES QtDisplaySmokeTests.cpp
        LABELS display
        LIBRARIES Qt6::OpenGLWidgets Qt6::Widgets)
    qt_import_plugins(QtDisplaySmokeTests INCLUDE Qt6::QWaylandIntegrationPlugin)

    zener_add_gtest(ZenerAppSmokeTests
        SOURCES ZenerAppSmokeTests.cpp
        LIBRARIES Qt6::Core GTest::gmock
        ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
    add_dependencies(ZenerAppSmokeTests zener)
    target_compile_definitions(ZenerAppSmokeTests PRIVATE ZENER_APP_PATH="$<TARGET_FILE:zener>")
endif()
