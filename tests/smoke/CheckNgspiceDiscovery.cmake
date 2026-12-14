function(configure_fixture prefix_dir result_variable errors_variable)
    file(MAKE_DIRECTORY "${prefix_dir}")

    execute_process(
        COMMAND ${CMAKE_COMMAND} -S ${FIXTURE_DIR} -B ${BUILD_DIR}
                -DZENER_CMAKE_DIR=${ZENER_CMAKE_DIR} -DCMAKE_PREFIX_PATH=${prefix_dir}
        RESULT_VARIABLE result
        ERROR_VARIABLE errors
        OUTPUT_QUIET)

    string(REGEX REPLACE "[ \t\r\n]+" " " normalized_errors "${errors}")
    set(${result_variable} ${result} PARENT_SCOPE)
    set(${errors_variable} "${normalized_errors}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${BUILD_DIR}")

if(RECONFIGURE_PREFIX_DIR)
    configure_fixture("${PREFIX_DIR}" initial_result initial_errors)
    if(NOT initial_result EQUAL 0)
        message(FATAL_ERROR "initial configuration failed but was expected to succeed:\n${initial_errors}")
    endif()
    set(final_prefix_dir "${RECONFIGURE_PREFIX_DIR}")
else()
    set(final_prefix_dir "${PREFIX_DIR}")
endif()

configure_fixture("${final_prefix_dir}" result errors)

if(EXPECT STREQUAL "failure")
    if(result EQUAL 0)
        message(FATAL_ERROR "configuration succeeded but was expected to fail")
    endif()
    foreach(pattern IN LISTS ERROR_PATTERNS)
        if(NOT errors MATCHES "${pattern}")
            message(FATAL_ERROR "error output does not match '${pattern}':\n${errors}")
        endif()
    endforeach()
else()
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "configuration failed but was expected to succeed:\n${errors}")
    endif()
endif()
