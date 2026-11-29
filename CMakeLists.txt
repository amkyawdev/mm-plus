cmake_minimum_required(VERSION 3.16)

project(mmplus
    VERSION 0.1.0
    DESCRIPTION "Myanmar programming language compiler"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Core compiler library
# ---------------------------------------------------------------------------
add_library(mmplus_core STATIC
    compiler/src/diagnostics/Diagnostic.cpp
    compiler/src/lexer/Lexer.cpp
    compiler/src/parser/AST.cpp
    compiler/src/parser/Parser.cpp)

target_include_directories(mmplus_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/compiler/include)
target_compile_features(mmplus_core PUBLIC cxx_std_20)
set_target_properties(mmplus_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---------------------------------------------------------------------------
# Compiler driver
# ---------------------------------------------------------------------------
add_executable(mmplus compiler/main.cpp)
target_link_libraries(mmplus PRIVATE mmplus_core)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
enable_testing()

add_executable(mmplus_lexer_tests
    tests/TestFramework.cpp
    tests/lexer/token_test.cpp
    tests/lexer/literal_test.cpp
    tests/lexer/diagnostic_test.cpp)
target_include_directories(mmplus_lexer_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(mmplus_lexer_tests PRIVATE mmplus_core)
add_test(NAME lexer-tests COMMAND mmplus_lexer_tests)

add_executable(mmplus_parser_tests
    tests/TestFramework.cpp
    tests/parser/parser_test.cpp)
target_include_directories(mmplus_parser_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(mmplus_parser_tests PRIVATE mmplus_core)
add_test(NAME parser-tests COMMAND mmplus_parser_tests)

# Exercise the driver end-to-end on the canonical example.
add_test(NAME lexer-cli-hello
    COMMAND mmplus ${CMAKE_CURRENT_SOURCE_DIR}/examples/hello.m)
add_test(NAME lexer-cli-variables
    COMMAND mmplus ${CMAKE_CURRENT_SOURCE_DIR}/examples/variables.m)
add_test(NAME lexer-cli-functions
    COMMAND mmplus ${CMAKE_CURRENT_SOURCE_DIR}/examples/functions.m)
add_test(NAME lexer-cli-loops
    COMMAND mmplus ${CMAKE_CURRENT_SOURCE_DIR}/examples/loops.m)

# Parse every example end-to-end.
add_test(NAME parse-cli-hello
    COMMAND mmplus parse ${CMAKE_CURRENT_SOURCE_DIR}/examples/hello.m)
add_test(NAME parse-cli-variables
    COMMAND mmplus parse ${CMAKE_CURRENT_SOURCE_DIR}/examples/variables.m)
add_test(NAME parse-cli-functions
    COMMAND mmplus parse ${CMAKE_CURRENT_SOURCE_DIR}/examples/functions.m)
add_test(NAME parse-cli-loops
    COMMAND mmplus parse ${CMAKE_CURRENT_SOURCE_DIR}/examples/loops.m)