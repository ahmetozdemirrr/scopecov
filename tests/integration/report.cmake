# Builds tests/fixtures/classify.c with coverage, runs it once and checks the
# report of two targets: the function classify and line 9 (unused).
cmake_minimum_required(VERSION 3.20)

function(run)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${WORK}"
                    RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "${ARGN}\nexit ${status}\n${out}${err}")
    endif()
    set(out "${out}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(COPY "${FIXTURES}/classify.c" DESTINATION "${WORK}")
run("${GCC}" --coverage -O0 classify.c -o classify)
run("${WORK}/classify")
run("${SCOPECOV}" report --build-dir "${WORK}" --gcov "${GCOV}" --root "${WORK}"
    --target classify.c@classify --target classify.c:9)

set(expected
    "classify.c@classify\n  lines              3/6   50.0%\n"
    "  branches           2/6   33.3%\n"
    "  functions          1/1  100.0%\n  uncovered  5-7\n"
    "classify.c:9\n  lines              0/1    0.0%\n"
    "total\n  lines              3/7   42.9%\n")
foreach(part IN LISTS expected)
    string(FIND "${out}" "${part}" found)
    if(found EQUAL -1)
        message(FATAL_ERROR "missing:\n${part}\nin report:\n${out}")
    endif()
endforeach()

# A source edited after the build: the report must say so (ADR 0009).
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1.1)
file(APPEND "${WORK}/classify.c" "/* edited */\n")
run("${SCOPECOV}" report --build-dir "${WORK}" --gcov "${GCOV}" --root "${WORK}"
    --target classify.c@classify --json report.json)
string(FIND "${out}" "classify.c@classify\n  STALE: the source changed" found)
file(READ "${WORK}/report.json" json)
string(FIND "${json}" "\"stale\":true" found_json)
if(found EQUAL -1 OR found_json EQUAL -1)
    message(FATAL_ERROR "stale source not reported:\n${out}\n${json}")
endif()
