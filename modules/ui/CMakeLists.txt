add_library(ui STATIC
    include/zener/ui/ParameterDialog.hpp
    include/zener/ui/SchematicCanvas.hpp
    src/CircuitPainter.cpp
    src/Grid.cpp
    src/HitTest.cpp
    src/Junctions.cpp
    src/NetColors.cpp
    src/ParameterDialog.cpp
    src/References.cpp
    src/SchematicCanvas.cpp
    src/Symbols.cpp)
set_target_properties(ui PROPERTIES AUTOMOC ON)
set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/ui_autogen/mocs_compilation.cpp PROPERTIES
    COMPILE_OPTIONS -Wno-maybe-uninitialized)
target_include_directories(ui PUBLIC include)
target_compile_features(ui PUBLIC cxx_std_20)
target_link_libraries(ui PUBLIC contracts Qt6::OpenGLWidgets Qt6::Widgets PRIVATE zener_options)

zener_add_gtest(WiringCanvasTests
    SOURCES
        tests/WiringCanvasDrawingTests.cpp
        tests/WiringCanvasEditingTests.cpp
        tests/WiringCanvasSelectionTests.cpp
        tests/WiringCanvasTests.cpp
        tests/WiringCanvasViewTests.cpp
    LIBRARIES ui
    ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
qt_import_plugins(WiringCanvasTests INCLUDE Qt6::QOffscreenIntegrationPlugin)

zener_add_gtest(ParameterDialogTests
    SOURCES tests/ParameterDialogTests.cpp
    LIBRARIES ui
    ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
qt_import_plugins(ParameterDialogTests INCLUDE Qt6::QOffscreenIntegrationPlugin)
