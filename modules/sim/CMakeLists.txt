add_library(sim_ipc STATIC
    src/ipc/ControlChannel.cpp
    src/ipc/ControlProtocol.cpp
    src/ipc/ControlValidation.cpp
    src/ipc/ShmRingBuffer.cpp
    src/ipc/StreamSample.cpp)
target_include_directories(sim_ipc PUBLIC include)
target_compile_features(sim_ipc PUBLIC cxx_std_20)
target_link_libraries(sim_ipc PRIVATE zener_options nlohmann_json::nlohmann_json)

zener_add_gtest(StreamSampleTests
    SOURCES tests/StreamSampleTests.cpp
    LIBRARIES sim_ipc)

zener_add_gtest(ShmRingBufferTests
    SOURCES tests/ShmRingBufferTests.cpp
    LIBRARIES sim_ipc)

zener_add_gtest(ControlProtocolTests
    SOURCES tests/ControlProtocolTests.cpp
    LIBRARIES sim_ipc)

zener_add_gtest(ControlChannelTests
    SOURCES tests/ControlChannelTests.cpp
    LIBRARIES sim_ipc)

add_library(sim STATIC src/client/SimClient.cpp src/client/SpiceSimulator.cpp)
target_include_directories(sim PUBLIC include)
target_compile_features(sim PUBLIC cxx_std_20)
target_link_libraries(sim PUBLIC contracts sim_ipc PRIVATE zener_options)

add_library(sim_worker STATIC
    src/worker/InputSchedule.cpp
    src/worker/LimitWatch.cpp
    src/worker/LiveSession.cpp
    src/worker/RunWorker.cpp
    src/worker/SpiceWorkerEngine.cpp)
target_include_directories(sim_worker PUBLIC worker/include)
target_compile_features(sim_worker PUBLIC cxx_std_20)
target_link_libraries(sim_worker PRIVATE zener_options sim_ipc Ngspice::Ngspice nlohmann_json::nlohmann_json)

zener_add_gtest(WorkerDcDividerTests
    SOURCES tests/WorkerDcDividerTests.cpp
    LABELS ngspice)
add_dependencies(WorkerDcDividerTests zener-spice-worker)
target_compile_definitions(WorkerDcDividerTests PRIVATE
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>"
    ZENER_REFERENCE_CIRCUITS_DIR="${PROJECT_SOURCE_DIR}/tests/reference_circuits")

zener_add_gtest(TransientReferenceCircuitTests
    SOURCES tests/TransientReferenceCircuitTests.cpp
    LABELS ngspice)
add_dependencies(TransientReferenceCircuitTests zener-spice-worker)
target_compile_definitions(TransientReferenceCircuitTests PRIVATE
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>"
    ZENER_REFERENCE_CIRCUITS_DIR="${PROJECT_SOURCE_DIR}/tests/reference_circuits")

zener_add_gtest(InteractiveExternalSourceTests
    SOURCES tests/InteractiveExternalSourceTests.cpp
    LABELS ngspice)
add_dependencies(InteractiveExternalSourceTests zener-spice-worker)
target_compile_definitions(InteractiveExternalSourceTests PRIVATE
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>"
    ZENER_REFERENCE_CIRCUITS_DIR="${PROJECT_SOURCE_DIR}/tests/reference_circuits")

zener_add_gtest(InteractiveExternalSourceRegistryTests
    SOURCES tests/InteractiveExternalSourceRegistryTests.cpp)
target_include_directories(InteractiveExternalSourceRegistryTests PRIVATE src/worker)

zener_add_gtest(SimIpcIntegrationTests
    SOURCES tests/SimIpcIntegrationTests.cpp
    LABELS ngspice
    LIBRARIES sim)
add_dependencies(SimIpcIntegrationTests zener-spice-worker)
target_compile_definitions(SimIpcIntegrationTests PRIVATE
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>")

zener_add_gtest(SpiceSimulatorTests
    SOURCES tests/SpiceSimulatorTests.cpp
    LABELS ngspice
    LIBRARIES sim)
add_dependencies(SpiceSimulatorTests zener-spice-worker)
target_compile_definitions(SpiceSimulatorTests PRIVATE
    ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>")

zener_add_gtest(WallClockPacerTests
    SOURCES tests/WallClockPacerTests.cpp tests/WallClockSessionTests.cpp src/worker/LiveSession.cpp
    LIBRARIES sim_ipc)
target_include_directories(WallClockPacerTests PRIVATE src/worker)

zener_add_gtest(StepLimiterTests
    SOURCES tests/StepLimiterTests.cpp)
target_include_directories(StepLimiterTests PRIVATE src/worker)

function(zener_add_wall_clock_test target)
    zener_add_gtest(${target}
        SOURCES tests/${target}.cpp
        LABELS ngspice ${ARGN}
        LIBRARIES sim)
    add_dependencies(${target} zener-spice-worker)
    target_compile_definitions(${target} PRIVATE
        ZENER_SPICE_WORKER_PATH="$<TARGET_FILE:zener-spice-worker>"
        ZENER_REFERENCE_CIRCUITS_DIR="${PROJECT_SOURCE_DIR}/tests/reference_circuits")
endfunction()

zener_add_wall_clock_test(WallClockPacingTests)
zener_add_wall_clock_test(WallClockTimingTests timing)
zener_add_wall_clock_test(WallClockMeasurementTests measurement)
zener_add_wall_clock_test(LiveChannelTests)
zener_add_wall_clock_test(LiveMemoryTests timing)
zener_add_wall_clock_test(InputTransitionTests)
zener_add_wall_clock_test(OverloadTests)
zener_add_wall_clock_test(OverloadTimingTests timing)
zener_add_wall_clock_test(RealTimeModeTests)
zener_add_wall_clock_test(ReducedChannelTests)
zener_add_wall_clock_test(WorkerIsolationTests)
zener_add_wall_clock_test(WorkerStartupFailureTests)

add_library(password_home_override MODULE tests/PasswordHomeOverride.cpp)
add_dependencies(WorkerIsolationTests password_home_override)
target_compile_definitions(WorkerIsolationTests PRIVATE
    ZENER_PASSWORD_HOME_OVERRIDE_PATH="$<TARGET_FILE:password_home_override>")
