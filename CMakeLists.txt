cmake_minimum_required(VERSION 3.20)

project(kroma VERSION 0.0.1 LANGUAGES CXX)

option(BUILD_TESTS "Build tests for Kroma" OFF)
option(KROMA_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(KROMA_WERROR "Treat compiler warnings as errors" OFF)

include(config/build.cmake)
include(config/mac.cmake)
include(config/readline.cmake)

set(SRC
    src/ArgumentParser.cpp
    src/ASTPrinter.cpp
    src/BaseScanner.cpp
    src/Environment.cpp
    src/ErrorFormatter.cpp
    src/FStringScanner.cpp
    src/Interpreter.cpp
    src/Parser.cpp
    src/REPL.cpp
    src/ReplController.cpp
    src/Scanner.cpp
    src/SourceRunner.cpp
    src/Token.cpp
    src/TokenType.cpp
    src/Value.cpp
)

add_library(kroma_core ${SRC})
target_include_directories(kroma_core PUBLIC
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_BINARY_DIR}/include
)
target_compile_features(kroma_core PUBLIC cxx_std_23)
target_link_libraries(kroma_core PUBLIC Readline::Readline)
kroma_set_warnings(kroma_core)

add_executable(kroma src/main.cpp)
target_link_libraries(kroma PRIVATE kroma_core)
kroma_set_warnings(kroma)

include(config/tests.cmake)
