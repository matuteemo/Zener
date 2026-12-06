set(ZENER_SANITIZER "" CACHE STRING "Sanitizer for Zener targets: empty, address or thread")
set_property(CACHE ZENER_SANITIZER PROPERTY STRINGS "" address thread)

if(NOT TARGET zener_options)
    add_library(zener_options INTERFACE)
endif()

if(ZENER_SANITIZER STREQUAL "address")
    set(zener_sanitizer_flags -fsanitize=address,undefined -fno-sanitize-recover=all)
elseif(ZENER_SANITIZER STREQUAL "thread")
    set(zener_sanitizer_flags -fsanitize=thread)
elseif(NOT ZENER_SANITIZER STREQUAL "")
    message(FATAL_ERROR "ZENER_SANITIZER must be empty, address or thread, got '${ZENER_SANITIZER}'")
endif()

if(zener_sanitizer_flags)
    target_compile_options(zener_options INTERFACE ${zener_sanitizer_flags} -fno-omit-frame-pointer)
    target_link_options(zener_options INTERFACE ${zener_sanitizer_flags})
endif()
