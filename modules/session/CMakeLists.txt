add_library(session STATIC
    src/CircuitSignals.cpp
    src/ComponentNames.cpp
    src/FileProjectStore.cpp
    src/History.cpp
    src/InstrumentBench.cpp
    src/Session.cpp
    src/SessionContent.cpp
    src/SessionHistory.cpp
    src/SessionProject.cpp
    src/SpectrumWorker.cpp)
target_include_directories(session PUBLIC include)
target_compile_features(session PUBLIC cxx_std_20)
target_link_libraries(session PUBLIC contracts calc instruments PRIVATE zener_options schematic library sim)

zener_add_gtest(SessionTests
    SOURCES
        tests/SessionCircuitTests.cpp
        tests/SessionEventTests.cpp
        tests/SessionHistoryTests.cpp
        tests/SessionInstrumentTests.cpp
        tests/SessionOverloadTests.cpp
        tests/SessionProbeTests.cpp
        tests/SessionProjectTests.cpp
        tests/SessionSavedProjectTests.cpp
        tests/SessionSignalSamplesTests.cpp
        tests/SessionSimulationTests.cpp
        tests/SessionSpectrumTests.cpp
        tests/SessionWiperTests.cpp
    LIBRARIES session GTest::gmock)

zener_add_gtest(LiveCircuitTests
    SOURCES tests/LiveCircuitTests.cpp tests/LiveInstrumentTests.cpp tests/LiveOverloadTests.cpp
            tests/LiveProbeTests.cpp tests/LiveWiperTests.cpp
    LABELS ngspice
    LIBRARIES session library sim)
add_dependencies(LiveCircuitTests zener-spice-worker)
target_compile_definitions(LiveCircuitTests PRIVATE
    ZENER_COMPONENTS_DIR="${PROJECT_SOURCE_DIR}/assets/library"
    ZENER_SAMPLE_PROJECTS_DIR="${PROJECT_SOURCE_DIR}/assets/sample_projects"
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>")
