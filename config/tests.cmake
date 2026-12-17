if(NOT BUILD_TESTS)
    return()
endif()

message(STATUS "Configuring tests...")

enable_testing()

option(KROMA_FETCH_CATCH2 "Download Catch2 even when a local or installed copy exists" OFF)

# --- Catch2 -------------------------------------------------------------------------------
# Order of preference: a local copy in third_party/Catch2, an installed Catch2 v3, a download.
if(EXISTS ${PROJECT_SOURCE_DIR}/third_party/Catch2/CMakeLists.txt AND NOT KROMA_FETCH_CATCH2)
    add_subdirectory(${PROJECT_SOURCE_DIR}/third_party/Catch2 third_party/Catch2)
else()
    if(NOT KROMA_FETCH_CATCH2)
        find_package(Catch2 3 QUIET)
    endif()

    if(NOT Catch2_FOUND)
        message(STATUS "Catch2 not found locally; downloading v3.11.0")
        include(FetchContent)
        FetchContent_Declare(Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.11.0
        )
        FetchContent_MakeAvailable(Catch2)
        list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    endif()
endif()

# --- Unit tests ---------------------------------------------------------------------------
file(GLOB_RECURSE KROMA_TEST_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/tests/src/*.cpp)

add_executable(kroma_tests ${KROMA_TEST_SOURCES})
target_include_directories(kroma_tests PRIVATE ${PROJECT_SOURCE_DIR}/tests/include)
target_link_libraries(kroma_tests PRIVATE kroma_core Catch2::Catch2WithMain)
kroma_set_warnings(kroma_tests)

include(CTest)
include(Catch)
catch_discover_tests(kroma_tests)

# --- End-to-end tests ---------------------------------------------------------------------
# Every tests/e2e/<name>.kro is run with the kroma executable and compared with:
#   <name>.out   expected standard output (required)
#   <name>.err   expected standard error (optional, exact match)
#   <name>.code  expected exit code (optional, default 0)
file(GLOB KROMA_E2E_SCRIPTS CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/tests/e2e/*.kro)

foreach(script ${KROMA_E2E_SCRIPTS})
    get_filename_component(name ${script} NAME_WE)
    add_test(
        NAME e2e.${name}
        COMMAND ${CMAKE_COMMAND}
            -DKROMA=$<TARGET_FILE:kroma>
            -DDIR=${PROJECT_SOURCE_DIR}/tests/e2e
            -DNAME=${name}
            -P ${PROJECT_SOURCE_DIR}/tests/e2e/run.cmake
    )
endforeach()

# --- Header self-containment --------------------------------------------------------------
# Compiles every public header on its own to make sure it includes what it uses.
file(GLOB_RECURSE KROMA_HEADERS CONFIGURE_DEPENDS RELATIVE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/include/*.hpp)
set(KROMA_HEADER_CHECKS "")

foreach(header ${KROMA_HEADERS})
    string(REPLACE "/" "_" id ${header})
    set(check_file ${PROJECT_BINARY_DIR}/header_checks/${id}.cpp)
    file(GENERATE OUTPUT ${check_file} CONTENT "#include <${header}>\n")
    list(APPEND KROMA_HEADER_CHECKS ${check_file})
endforeach()

add_library(kroma_header_checks OBJECT ${KROMA_HEADER_CHECKS})
target_link_libraries(kroma_header_checks PRIVATE kroma_core)
kroma_set_warnings(kroma_header_checks)
