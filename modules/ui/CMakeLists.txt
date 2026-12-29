add_library(ui STATIC
    include/zener/ui/ComponentLibraryPanel.hpp
    include/zener/ui/HelpDialog.hpp
    include/zener/ui/MainWindow.hpp
    include/zener/ui/MultimeterPanel.hpp
    include/zener/ui/OscilloscopePanel.hpp
    include/zener/ui/OscilloscopeScreen.hpp
    include/zener/ui/ParameterDialog.hpp
    include/zener/ui/RotaryKnob.hpp
    include/zener/ui/SchematicCanvas.hpp
    include/zener/ui/SignalPlot.hpp
    include/zener/ui/SpectrumPlot.hpp
    include/zener/ui/UiIcons.hpp
    src/CanvasOperation.cpp
    src/CircuitPainter.cpp
    src/ComponentLibraryPanel.cpp
    src/EngineeringText.cpp
    src/Grid.cpp
    src/HelpDialog.cpp
    src/HitTest.cpp
    src/InstrumentSources.cpp
    src/Junctions.cpp
    src/MainWindow.cpp
    src/MultimeterPanel.cpp
    src/NetColors.cpp
    src/OscilloscopePanel.cpp
    src/OscilloscopeScreen.cpp
    src/OverloadText.cpp
    src/ParameterDialog.cpp
    src/Probes.cpp
    src/ProjectFiles.cpp
    src/ProjectFiles.hpp
    src/ReferenceText.cpp
    src/References.cpp
    src/RotaryKnob.cpp
    src/SchematicCanvas.cpp
    src/SignalChoices.cpp
    src/SignalPlot.cpp
    src/SpectrumPlot.cpp
    src/SymbolDrawings.cpp
    src/Symbols.cpp
    src/UiIcons.cpp
    src/WireEditing.cpp)
set_target_properties(ui PROPERTIES AUTOMOC ON)
set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/ui_autogen/mocs_compilation.cpp PROPERTIES
    COMPILE_OPTIONS -Wno-maybe-uninitialized)
target_include_directories(ui PUBLIC include)
target_compile_features(ui PUBLIC cxx_std_20)
target_link_libraries(ui PUBLIC session Qt6::OpenGLWidgets Qt6::Widgets PRIVATE zener_options)

zener_add_gtest(WiringCanvasTests
    SOURCES
        tests/WiringCanvasDrawingTests.cpp
        tests/WiringCanvasDragDropTests.cpp
        tests/WiringCanvasEditingTests.cpp
        tests/WiringCanvasOperationTests.cpp
        tests/WiringCanvasProbeTests.cpp
        tests/WiringCanvasSelectionTests.cpp
        tests/WiringCanvasSimulationTests.cpp
        tests/WiringCanvasTests.cpp
        tests/WiringCanvasViewTests.cpp
    LIBRARIES ui GTest::gmock
    ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
qt_import_plugins(WiringCanvasTests INCLUDE Qt6::QOffscreenIntegrationPlugin)

zener_add_gtest(ParameterDialogTests
    SOURCES tests/ParameterDialogTests.cpp
    LIBRARIES ui GTest::gmock
    ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
qt_import_plugins(ParameterDialogTests INCLUDE Qt6::QOffscreenIntegrationPlugin)

zener_add_gtest(SignalPlotTests
    SOURCES tests/SignalComparisonTests.cpp tests/SignalPlotTests.cpp
    LIBRARIES ui GTest::gmock
    ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
qt_import_plugins(SignalPlotTests INCLUDE Qt6::QOffscreenIntegrationPlugin)

zener_add_gtest(MainWindowTests
    SOURCES
        tests/ComparisonSelectorTests.cpp
        tests/MainWindowLayoutTests.cpp
        tests/MainWindowProbeTests.cpp
        tests/MainWindowProjectTests.cpp
        tests/MainWindowTests.cpp
    LIBRARIES ui GTest::gmock
    ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
qt_import_plugins(MainWindowTests INCLUDE Qt6::QOffscreenIntegrationPlugin)

zener_add_gtest(ShippedComponentUiTests
    SOURCES tests/ComponentMenuTests.cpp tests/ShippedComponentCanvasTests.cpp tests/SupplyCanvasTests.cpp
    LIBRARIES ui library schematic GTest::gmock
    ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
qt_import_plugins(ShippedComponentUiTests INCLUDE Qt6::QOffscreenIntegrationPlugin)
target_compile_definitions(ShippedComponentUiTests PRIVATE
    ZENER_LIBRARY_DIR="${PROJECT_SOURCE_DIR}/assets/library")

zener_add_gtest(LiveWindowTests
    SOURCES tests/LiveWindowTests.cpp
    LABELS ngspice
    LIBRARIES ui library sim
    ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
qt_import_plugins(LiveWindowTests INCLUDE Qt6::QOffscreenIntegrationPlugin)
add_dependencies(LiveWindowTests zener-spice-worker)
target_compile_definitions(LiveWindowTests PRIVATE
    ZENER_LIBRARY_DIR="${PROJECT_SOURCE_DIR}/assets/library"
    ZENER_SAMPLE_CIRCUIT_PATH="${PROJECT_SOURCE_DIR}/assets/sample_projects/switched_led.json"
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>")

zener_add_gtest(WindowMeasurementTests
    SOURCES tests/WindowMeasurementTests.cpp
    LABELS measurement
    LIBRARIES ui GTest::gmock
    ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
qt_import_plugins(WindowMeasurementTests INCLUDE Qt6::QOffscreenIntegrationPlugin)

zener_add_gtest(InstrumentUiTests
    SOURCES
        tests/InstrumentSourceProbeTests.cpp
        tests/InstrumentWindowTests.cpp
        tests/MultimeterPanelTests.cpp
        tests/OscilloscopePanelTests.cpp
        tests/OscilloscopeScreenTests.cpp
        tests/RotaryKnobTests.cpp
    LIBRARIES ui GTest::gmock
    ENVIRONMENT QT_QPA_PLATFORM=offscreen DISPLAY= WAYLAND_DISPLAY=)
qt_import_plugins(InstrumentUiTests INCLUDE Qt6::QOffscreenIntegrationPlugin)
