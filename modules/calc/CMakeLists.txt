add_library(calc STATIC
    src/LowPass.cpp
    src/Metrics.cpp
    src/Resampler.cpp
    src/Spectrum.cpp)
target_include_directories(calc PUBLIC include)
target_compile_features(calc PUBLIC cxx_std_20)
target_link_libraries(calc PUBLIC contracts PRIVATE zener_options)

zener_add_gtest(CalcTests
    SOURCES
        tests/LowPassTests.cpp
        tests/MetricsTests.cpp
        tests/ResamplerTests.cpp
        tests/SpectrumTests.cpp
    LIBRARIES calc)
