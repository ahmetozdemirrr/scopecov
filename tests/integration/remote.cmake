# A target without a file system (target/scopecov_target.c): each test's
# counters come back as a gcov stream, on the console ("true true"), as a file
# fetched into {out} ("false true") or written to {out} directly ("true
# false"). Checks the target commands, the reset and per-test coverage.
cmake_minimum_required(VERSION 3.20)

function(run)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${WORK}"
                    RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "${ARGN}\nexit ${status}\n${out}${err}")
    endif()
    set(out "${out}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()

function(expect text)
    foreach(part IN LISTS ARGN)
        string(FIND "${text}" "${part}" found)
        if(found EQUAL -1)
            message(FATAL_ERROR "missing:\n${part}\nin:\n${text}")
        endif()
    endforeach()
endfunction()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/build")
file(COPY "${FIXTURES}/both.c" "${FIXTURES}/remote_main.c" DESTINATION "${WORK}")
if(WIN32)
    set(script "${TARGET}/gcov_info_pe.ld")
else()
    set(script "${TARGET}/gcov_info.ld")
endif()
run("${GCC}" --coverage -fcondition-coverage -fprofile-info-section -O0 -c both.c
    -o build/both.o)
run("${GCC}" -O0 -c -I "${TARGET}" remote_main.c -o build/remote_main.o)
run("${GCC}" -O0 -c "${TARGET}/scopecov_target.c" -o build/scopecov_target.o)
run("${GCC}" --coverage build/remote_main.o build/scopecov_target.o build/both.o
    "-Wl,-T,${script}" -o build/remote)

set(cmake "\"${CMAKE_COMMAND}\"")
set(remote "\"${WORK}/build/remote\"")
file(WRITE "${WORK}/scopecov.yaml" "build:
  dir: build
  gcov: '${GCOV}'
target:
  setup: '${cmake} -E touch setup.done'
  reset: '${cmake} -E rm -rf outbox && ${cmake} -E make_directory outbox'
  fetch: '${cmake} -E copy_directory outbox {out}'
  teardown: '${cmake} -E touch teardown.done'
tests:
  - run: '${remote} \"{test}\"'
    name: true true
  - run: '${remote} \"false true\" outbox/dump'
    name: false true
  - run: '${remote} \"true false\" {out}/dump'
    name: true false
scope:
  - both.c
")

run("${SCOPECOV}" run --config scopecov.yaml)
expect("${out}"
    "  lines              4/4  100.0%\n"
    "  conditions         4/4  100.0%\n"
    "    true true                            3/4 lines  2/4 conditions\n"
    "    false true                           3/4 lines  1/4 conditions\n"
    "    true false                           3/4 lines  1/4 conditions\n")
if(err MATCHES "no coverage data")
    message(FATAL_ERROR "a test brought no data back:\n${err}")
endif()
foreach(file setup.done teardown.done)
    if(NOT EXISTS "${WORK}/${file}")
        message(FATAL_ERROR "target command did not run: ${file}")
    endif()
endforeach()
file(GLOB_RECURSE left "${WORK}/build/*.gcda")
if(left)
    message(FATAL_ERROR "coverage data left in the build directory: ${left}")
endif()
