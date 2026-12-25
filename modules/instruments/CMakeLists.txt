add_library(instruments STATIC
    src/Capture.cpp
    src/FilteredCapture.cpp
    src/Multimeter.cpp
    src/Oscilloscope.cpp
    src/Settings.cpp
    src/SpectrumLimits.cpp
    src/SpectrumPace.cpp)
target_include_directories(instruments PUBLIC include)
target_compile_features(instruments PUBLIC cxx_std_20)
target_link_libraries(instruments PUBLIC contracts calc PRIVATE zener_options)

zener_add_gtest(InstrumentsTests
    SOURCES
        tests/InstrumentSettingsTests.cpp
        tests/MultimeterTests.cpp
        tests/OscilloscopeAntiAliasTests.cpp
        tests/OscilloscopeCaptureTests.cpp
        tests/OscilloscopeViewTests.cpp
        tests/SpectrumPaceTests.cpp
    LIBRARIES instruments GTest::gmock)
