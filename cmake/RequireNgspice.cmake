set(ZENER_NGSPICE_REQUIRED_VERSION 45.2)

unset(Ngspice_DIR CACHE)
find_package(Ngspice ${ZENER_NGSPICE_REQUIRED_VERSION} EXACT CONFIG QUIET)

if(NOT Ngspice_FOUND)
    if(Ngspice_CONSIDERED_VERSIONS)
        set(found_description "version ${Ngspice_CONSIDERED_VERSIONS} was found")
    else()
        set(found_description "it was not found")
    endif()

    message(FATAL_ERROR
        "libngspice ${ZENER_NGSPICE_REQUIRED_VERSION} is required, but ${found_description}.\n"
        "Configure with the vcpkg toolchain so the ngspice overlay port builds it.")
endif()
