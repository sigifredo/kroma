# Locates GNU readline and exposes it as the imported target Readline::Readline.

find_path(READLINE_INCLUDE_DIR readline/readline.h)
find_library(READLINE_LIBRARY NAMES readline)

if(NOT READLINE_INCLUDE_DIR OR NOT READLINE_LIBRARY)
    message(FATAL_ERROR
        "GNU readline was not found. Install its development files "
        "(Debian/Ubuntu: libreadline-dev, Fedora: readline-devel, macOS: brew install readline).")
endif()

message(STATUS "Found readline: ${READLINE_LIBRARY}")

add_library(Readline::Readline UNKNOWN IMPORTED)
set_target_properties(Readline::Readline PROPERTIES
    IMPORTED_LOCATION "${READLINE_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${READLINE_INCLUDE_DIR}"
)
