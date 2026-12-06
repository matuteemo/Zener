find_package(PkgConfig REQUIRED)

set(ZENER_NGSPICE_REQUIRED_VERSION 45.2)

execute_process(
    COMMAND ${PKG_CONFIG_EXECUTABLE} --modversion ngspice
    RESULT_VARIABLE modversion_result
    OUTPUT_VARIABLE modversion_output
    ERROR_QUIET
    OUTPUT_STRIP_TRAILING_WHITESPACE)

if(modversion_result EQUAL 0)
    set(found_description "version ${modversion_output} was found")
else()
    set(found_description "ngspice.pc was not found")
endif()

if(NOT modversion_result EQUAL 0 OR NOT modversion_output STREQUAL ZENER_NGSPICE_REQUIRED_VERSION)
    message(FATAL_ERROR
        "libngspice ${ZENER_NGSPICE_REQUIRED_VERSION} from the Ubuntu package libngspice0-dev is required, "
        "but ${found_description}.\n"
        "Install it with: sudo apt install libngspice0-dev")
endif()

pkg_check_modules(ZENER_NGSPICE REQUIRED IMPORTED_TARGET GLOBAL ngspice=${ZENER_NGSPICE_REQUIRED_VERSION})

add_library(Ngspice::Ngspice ALIAS PkgConfig::ZENER_NGSPICE)
set(SystemNgspice_FOUND TRUE)
