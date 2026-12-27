zener_add_gtest(RealComponentTests
    SOURCES RealComponentTests.cpp
    LABELS ngspice
    LIBRARIES library schematic sim)
add_dependencies(RealComponentTests zener-spice-worker)
target_compile_definitions(RealComponentTests PRIVATE
    ZENER_COMPONENTS_DIR="${PROJECT_SOURCE_DIR}/assets/library"
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>")

zener_add_gtest(ComponentCircuitTests
    SOURCES InstrumentCircuitTests.cpp InstrumentationAmplifierTests.cpp OpAmpTests.cpp PassiveCircuitTests.cpp
            SemiconductorTests.cpp SupplyCircuitTests.cpp
    LABELS ngspice
    LIBRARIES library schematic sim)
add_dependencies(ComponentCircuitTests zener-spice-worker)
target_compile_definitions(ComponentCircuitTests PRIVATE
    ZENER_COMPONENTS_DIR="${PROJECT_SOURCE_DIR}/assets/library"
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>")

zener_add_gtest(SensorCostMeasurementTests
    SOURCES SensorCostMeasurementTests.cpp
    LABELS ngspice measurement
    LIBRARIES library session sim)
add_dependencies(SensorCostMeasurementTests zener-spice-worker)
target_compile_definitions(SensorCostMeasurementTests PRIVATE
    ZENER_COMPONENTS_DIR="${PROJECT_SOURCE_DIR}/assets/library"
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>")
