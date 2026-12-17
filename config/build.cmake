set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(KROMA_VERSION "${PROJECT_VERSION}")

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(KROMA_VERSION "${KROMA_VERSION}-debug")
endif()

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Build types keep CMake's defaults (Debug: -g, Release: -O3 -DNDEBUG); user flags are not overwritten.

if(KROMA_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# Enables the project warnings on a target (applies to every build type).
function(kroma_set_warnings target)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)

    if(KROMA_WERROR)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
endfunction()

configure_file(
    ${PROJECT_SOURCE_DIR}/include/Version.hpp.in
    ${PROJECT_BINARY_DIR}/include/Version.hpp
)
