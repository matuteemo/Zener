add_executable(wiring_window main.cpp WiringWindow.cpp)
target_link_libraries(wiring_window PRIVATE zener_options library schematic ui)
target_compile_definitions(wiring_window PRIVATE ZENER_LIBRARY_DIR="${PROJECT_SOURCE_DIR}/assets/library")
qt_import_plugins(wiring_window INCLUDE Qt6::QWaylandIntegrationPlugin)
