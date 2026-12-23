add_executable(zener main.cpp)
target_link_libraries(zener PRIVATE zener_options library session sim ui)
add_dependencies(zener zener-spice-worker)
target_compile_definitions(zener PRIVATE
    ZENER_LIBRARY_DIR="${PROJECT_SOURCE_DIR}/assets/library"
    ZENER_SAMPLE_CIRCUIT_PATH="${PROJECT_SOURCE_DIR}/assets/sample_projects/switched_led.json"
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>")
qt_import_plugins(zener INCLUDE Qt6::QOffscreenIntegrationPlugin Qt6::QWaylandIntegrationPlugin)
