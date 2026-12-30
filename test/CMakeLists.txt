include(FetchContent)
FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.4.12
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(doctest)

add_executable(embedded_menu_tests
    test_main.cpp
    test_json_parser.cpp
    test_json_writer.cpp
    test_cmd.cpp
    test_registry.cpp
    test_json_serial.cpp
    test_access.cpp
    test_basic_serial.cpp
    test_crc16.cpp
    test_hdlc.cpp
    test_framed_json_serial.cpp
    test_slip.cpp
    test_cobs.cpp
)
target_include_directories(embedded_menu_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)
target_link_libraries(embedded_menu_tests doctest embedded_menu)
target_compile_features(embedded_menu_tests PRIVATE cxx_std_17)
target_compile_options(embedded_menu_tests PRIVATE
    -Wall -Wextra -Wpedantic
)
add_test(NAME embedded_menu_tests COMMAND embedded_menu_tests)

# Handlers as std::function (EMENU_USE_STD_FUNCTION). The define must apply to
# the whole program, so these tests are a separate executable.
add_executable(embedded_menu_std_function_tests test_std_function.cpp)
target_include_directories(embedded_menu_std_function_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(embedded_menu_std_function_tests doctest embedded_menu)
target_compile_features(embedded_menu_std_function_tests PRIVATE cxx_std_17)
target_compile_definitions(embedded_menu_std_function_tests PRIVATE EMENU_USE_STD_FUNCTION)
target_compile_options(embedded_menu_std_function_tests PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME embedded_menu_std_function_tests COMMAND embedded_menu_std_function_tests)

# Stdin/stdout JSON server for cross-language integration tests
add_executable(json_serial_server json_serial_server.cpp)
target_include_directories(json_serial_server PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(json_serial_server embedded_menu)
target_compile_features(json_serial_server PRIVATE cxx_std_17)

# Ignoring a Result must not compile quietly: each WILL_FAIL target throws one
# away and is built with -Werror. The control target uses every result and must
# build, so a failure above is the ignored result and not something else.
foreach(check control IGNORE_ADD_RESULT IGNORE_EXECUTE_RESULT)
    add_executable(nodiscard_${check} EXCLUDE_FROM_ALL compile_checks/ignored_result.cpp)
    target_link_libraries(nodiscard_${check} embedded_menu)
    target_compile_features(nodiscard_${check} PRIVATE cxx_std_17)
    target_compile_options(nodiscard_${check} PRIVATE -Werror)
    if(NOT check STREQUAL "control")
        target_compile_definitions(nodiscard_${check} PRIVATE ${check})
    endif()
    add_test(NAME nodiscard_${check}
        COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target nodiscard_${check})
    if(NOT check STREQUAL "control")
        set_tests_properties(nodiscard_${check} PROPERTIES WILL_FAIL TRUE)
    endif()
endforeach()
