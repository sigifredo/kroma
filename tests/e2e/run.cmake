# Runs one end-to-end test. Parameters: KROMA (executable), DIR (tests/e2e), NAME (script name without extension).

execute_process(
    COMMAND ${KROMA} ${NAME}.kro
    WORKING_DIRECTORY ${DIR}
    OUTPUT_VARIABLE actual_out
    ERROR_VARIABLE actual_err
    RESULT_VARIABLE actual_code
)

set(failed FALSE)

file(READ ${DIR}/${NAME}.out expected_out)

if(NOT actual_out STREQUAL expected_out)
    message("--- expected stdout ---\n${expected_out}\n--- actual stdout ---\n${actual_out}")
    set(failed TRUE)
endif()

if(EXISTS ${DIR}/${NAME}.err)
    file(READ ${DIR}/${NAME}.err expected_err)

    if(NOT actual_err STREQUAL expected_err)
        message("--- expected stderr ---\n${expected_err}\n--- actual stderr ---\n${actual_err}")
        set(failed TRUE)
    endif()
elseif(NOT actual_err STREQUAL "")
    message("--- unexpected stderr ---\n${actual_err}")
    set(failed TRUE)
endif()

set(expected_code 0)

if(EXISTS ${DIR}/${NAME}.code)
    file(READ ${DIR}/${NAME}.code expected_code)
    string(STRIP "${expected_code}" expected_code)
endif()

if(NOT "${actual_code}" STREQUAL "${expected_code}")
    message("Exit code: expected ${expected_code}, got ${actual_code}")
    set(failed TRUE)
endif()

if(failed)
    message(FATAL_ERROR "e2e test '${NAME}' failed")
endif()
