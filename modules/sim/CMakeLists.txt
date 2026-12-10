add_library(sim_ipc STATIC src/ipc/StreamSample.cpp)
target_include_directories(sim_ipc PUBLIC include)
target_compile_features(sim_ipc PUBLIC cxx_std_20)
target_link_libraries(sim_ipc PRIVATE zener_options)

zener_add_gtest(StreamSampleTests
    SOURCES tests/StreamSampleTests.cpp
    LIBRARIES sim_ipc)

add_library(sim_worker STATIC
    src/worker/RunWorker.cpp
    src/worker/SpiceWorkerEngine.cpp)
target_include_directories(sim_worker PUBLIC worker/include)
target_compile_features(sim_worker PUBLIC cxx_std_20)
target_link_libraries(sim_worker PRIVATE zener_options Ngspice::Ngspice)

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
