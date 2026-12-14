# Builds tests/fixtures/sign.c with coverage into a doctest executable, then
# checks `scopecov list` and `scopecov run` on a config that runs the
# executable whole ("all") and case by case ("cases").
cmake_minimum_required(VERSION 3.20)

function(run)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${WORK}"
                    RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "${ARGN}\nexit ${status}\n${out}${err}")
    endif()
    set(out "${out}" PARENT_SCOPE)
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
file(COPY "${FIXTURES}/sign.c" "${FIXTURES}/sign_test.cpp" DESTINATION "${WORK}")
run("${GCC}" --coverage -O0 -c sign.c -o build/sign.o)
run("${GXX}" -c -I "${DOCTEST}" sign_test.cpp -o build/sign_test.o)
run("${GXX}" --coverage build/sign_test.o build/sign.o -o build/sign_test)

file(WRITE "${WORK}/scopecov.yaml" "build:
  dir: build
  gcov: '${GCOV}'
tests:
  - run: '\"${WORK}/build/sign_test\"'
    name: all
  - run: '\"${WORK}/build/sign_test\"'
    name: cases
    framework: doctest
scope:
  - sign.c
")

run("${SCOPECOV}" list --config scopecov.yaml)
expect("${out}" "all\ncases/positive\ncases/negative\n")

run("${SCOPECOV}" run --config scopecov.yaml --lines --json report.json --jobs 2)
expect("${out}"
    "sign.c\n  lines              5/6   83.3%\n"
    "  uncovered  7\n"
    "    all                                  5/6 lines\n"
    "    cases/positive                       3/6 lines\n"
    "    cases/negative                       4/6 lines\n"
    "     4         2  all, cases/positive\n"
    "     6         2  all, cases/negative\n"
    "     7         0  \n")
file(READ "${WORK}/report.json" json)
expect("${json}" "{\"format\":1,\"tests\":[{\"name\":\"all\",\"status\":0}")
if(EXISTS "${WORK}/build/.scopecov" OR EXISTS "${WORK}/build/sign.gcda")
    message(FATAL_ERROR "run left coverage data behind in the build directory")
endif()

run("${SCOPECOV}" run --config scopecov.yaml --test cases/negative)
expect("${out}" "    cases/negative                       4/6 lines\n")
