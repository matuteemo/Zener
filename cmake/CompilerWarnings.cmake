option(ZENER_WARNINGS_AS_ERRORS "Treat compiler warnings as errors in Zener targets" OFF)

if(NOT TARGET zener_options)
    add_library(zener_options INTERFACE)
endif()

target_compile_options(zener_options INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)

if(ZENER_WARNINGS_AS_ERRORS)
    target_compile_options(zener_options INTERFACE -Werror)
endif()
