add_library(schematic STATIC
    src/Checks.cpp
    src/Connectivity.cpp
    src/Geometry.cpp
    src/Movement.cpp
    src/NetlistCompiler.cpp
    src/PinPlacement.cpp
    src/ProbeMovement.cpp
    src/Probes.cpp
    src/Restoration.cpp
    src/Schematic.cpp
    src/WireEnd.cpp)
target_include_directories(schematic PUBLIC include)
target_compile_features(schematic PUBLIC cxx_std_20)
target_link_libraries(schematic PUBLIC contracts PRIVATE zener_options)

zener_add_gtest(SchematicTests
    SOURCES tests/SchematicTests.cpp
    LIBRARIES schematic)

zener_add_gtest(ConnectivityTests
    SOURCES tests/ConnectivityTests.cpp
    LIBRARIES schematic)

zener_add_gtest(NetlistCompilerTests
    SOURCES tests/NetlistCompilerTests.cpp
    LIBRARIES schematic GTest::gmock)

zener_add_gtest(LimitsOfCircuitTests
    SOURCES tests/LimitsOfCircuitTests.cpp
    LIBRARIES schematic GTest::gmock)

zener_add_gtest(InstrumentSettingsOfCircuitTests
    SOURCES tests/InstrumentSettingsOfCircuitTests.cpp
    LIBRARIES schematic)

zener_add_gtest(CircuitEditingTests
    SOURCES tests/CircuitEditingTests.cpp
    LIBRARIES schematic GTest::gmock)

zener_add_gtest(ProbeTests
    SOURCES tests/ProbeTests.cpp
    LIBRARIES schematic GTest::gmock)

zener_add_gtest(ProbeMovementTests
    SOURCES tests/ProbeMovementTests.cpp
    LIBRARIES schematic)

zener_add_gtest(RestoredCircuitTests
    SOURCES tests/RestoredCircuitTests.cpp
    LIBRARIES schematic GTest::gmock)
