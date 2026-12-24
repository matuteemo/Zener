add_library(library STATIC
    src/ComponentLibrary.cpp
    src/DescriptorValidation.cpp
    src/LightOutput.cpp)
target_include_directories(library PUBLIC include)
target_compile_features(library PUBLIC cxx_std_20)
target_link_libraries(library PUBLIC contracts PRIVATE zener_options)

zener_add_gtest(ComponentLibraryTests
    SOURCES tests/ComponentLibraryTests.cpp tests/ShippedComponentLibraryTests.cpp tests/ShippedPartLibraryTests.cpp
    LIBRARIES library GTest::gmock)
target_compile_definitions(ComponentLibraryTests PRIVATE
    ZENER_COMPONENTS_DIR="${PROJECT_SOURCE_DIR}/assets/library")

zener_add_gtest(LightOutputTests
    SOURCES tests/LightOutputTests.cpp
    LIBRARIES library)
