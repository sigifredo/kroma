if(APPLE)
    message(STATUS "Configuring for macOS")

    # Homebrew installs GNU readline outside the default search paths (it is keg-only).
    list(APPEND CMAKE_PREFIX_PATH /opt/homebrew/opt/readline /usr/local/opt/readline)
endif()
