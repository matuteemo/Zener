add_library(sim_ipc STATIC src/ipc/StreamSample.cpp)
target_include_directories(sim_ipc PUBLIC include)
target_compile_features(sim_ipc PUBLIC cxx_std_20)
target_link_libraries(sim_ipc PRIVATE zener_options)

zener_add_gtest(StreamSampleTests
    SOURCES tests/StreamSampleTests.cpp
    LIBRARIES sim_ipc)
