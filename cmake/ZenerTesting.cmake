include(GoogleTest)

function(zener_add_gtest target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;LABELS;LIBRARIES")
    add_executable(${target} ${arg_SOURCES})
    target_link_libraries(${target} PRIVATE zener_options GTest::gtest_main ${arg_LIBRARIES})

    if(arg_LABELS)
        list(JOIN arg_LABELS "\;" escaped_labels)
        gtest_discover_tests(${target} PROPERTIES LABELS "${escaped_labels}")
    else()
        gtest_discover_tests(${target})
    endif()
endfunction()
