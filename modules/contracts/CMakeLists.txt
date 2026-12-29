set(CONTRACTS_GENERATOR ${PROJECT_SOURCE_DIR}/tools/generate_contracts.py)
set(CONTRACTS_SCHEMAS_DIR ${PROJECT_SOURCE_DIR}/specs/schemas)
set(CONTRACTS_SCHEMAS
    ${CONTRACTS_SCHEMAS_DIR}/commands.json
    ${CONTRACTS_SCHEMAS_DIR}/circuit.json
    ${CONTRACTS_SCHEMAS_DIR}/component.json
    ${CONTRACTS_SCHEMAS_DIR}/project.json)
set(CONTRACTS_GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
set(CONTRACTS_HEADER ${CONTRACTS_GENERATED_DIR}/include/zener/contracts/Formats.hpp)
set(CONTRACTS_SOURCE ${CONTRACTS_GENERATED_DIR}/src/Formats.cpp)

add_custom_command(
    OUTPUT ${CONTRACTS_HEADER} ${CONTRACTS_SOURCE}
    COMMAND ${Python3_EXECUTABLE} -B ${CONTRACTS_GENERATOR}
            --header ${CONTRACTS_HEADER} --source ${CONTRACTS_SOURCE} ${CONTRACTS_SCHEMAS}
    DEPENDS ${CONTRACTS_GENERATOR} ${CONTRACTS_SCHEMAS}
    COMMENT "Generating the contracts from their schemas"
    VERBATIM)

add_library(contracts STATIC
    src/JsonFormat.cpp
    src/Placeholders.cpp
    src/TextComparison.cpp
    ${CONTRACTS_SOURCE}
    ${CONTRACTS_HEADER})
target_include_directories(contracts
    PUBLIC include ${CONTRACTS_GENERATED_DIR}/include
    PRIVATE src)
target_compile_features(contracts PUBLIC cxx_std_20)
target_link_libraries(contracts PRIVATE zener_options nlohmann_json::nlohmann_json)

zener_add_gtest(ContractsConformanceTests
    SOURCES tests/ContractsConformanceTests.cpp
    LIBRARIES contracts nlohmann_json_schema_validator::validator)
target_compile_definitions(ContractsConformanceTests PRIVATE
    ZENER_SCHEMAS_DIR="${CONTRACTS_SCHEMAS_DIR}")

zener_add_gtest(ContractsJsonTests
    SOURCES tests/ContractsJsonTests.cpp
    LIBRARIES contracts GTest::gmock)

zener_add_gtest(ContractsPlaceholderTests
    SOURCES tests/ContractsPlaceholderTests.cpp
    LIBRARIES contracts GTest::gmock)

add_test(NAME ContractsGeneratorTests
    COMMAND ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_generate_contracts.py)
