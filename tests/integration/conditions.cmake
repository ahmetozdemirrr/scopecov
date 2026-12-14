# Condition coverage (GCC >= 14): classify.c reported from one run, and
# both.c (a && b) run case by case, where only the union of the cases covers
# every outcome; then the diff of two runs.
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
file(COPY "${FIXTURES}/classify.c" "${FIXTURES}/both.c" "${FIXTURES}/both_test.cpp"
     DESTINATION "${WORK}")

# One run of classify(1, 1).
run("${GCC}" --coverage -fcondition-coverage -O0 classify.c -o classify)
run("${WORK}/classify")
run("${SCOPECOV}" report --build-dir "${WORK}" --gcov "${GCOV}" --root "${WORK}"
    --target classify.c@classify)
expect("${out}"
    "  conditions         2/6   33.3%\n"
    "  conditions not covered\n    line 3: #0 false, #1 false\n    line 5: #0 true/false\n")

run("${GCC}" --coverage -fcondition-coverage -O0 -c both.c -o build/both.o)
run("${GXX}" -c -I "${DOCTEST}" both_test.cpp -o build/both_test.o)
run("${GXX}" --coverage build/both_test.o build/both.o -o build/both_test)
file(WRITE "${WORK}/scopecov.yaml" "build:
  dir: build
  gcov: '${GCOV}'
tests:
  - run: '\"${WORK}/build/both_test\"'
    name: cases
    framework: doctest
scope:
  - both.c
")

run("${SCOPECOV}" run --config scopecov.yaml)
expect("${out}"
    "  conditions         4/4  100.0%\n"
    "    cases/true true                      3/4 lines  2/4 conditions\n"
    "    cases/false true                     3/4 lines  1/4 conditions\n"
    "    cases/true false                     3/4 lines  1/4 conditions\n")

run("${SCOPECOV}" run --config scopecov.yaml --test "cases/true true" --test "cases/false true")
expect("${out}" "  conditions         3/4   75.0%\n" "    line 3: #1 false\n")

run("${SCOPECOV}" run --config scopecov.yaml --test "cases/true true" --html report.html)
file(READ "${WORK}/report.html" html)
expect("${html}"
    "<tr class=\"part\" title=\"executed 1 times; branches 2/4; conditions not covered: #0 false, #1 false; tests: cases/true true\"><td class=\"n\">3</td>"
    "<td class=\"code\">    if (a &amp;&amp; b)</td>")

# The difference of two runs: one case, then all of them.
run("${SCOPECOV}" run --config scopecov.yaml --test "cases/true true" --json one.json)
run("${SCOPECOV}" run --config scopecov.yaml --json all.json)
run("${SCOPECOV}" diff one.json all.json --fail-on-loss)
expect("${out}"
    "tests\n  added    cases/false true\n  added    cases/true false\n"
    "both.c\n  lines              3/4 -> 4/4           +1\n"
    "  conditions         2/4 -> 4/4           +2\n"
    "  newly covered      5\n")
execute_process(COMMAND "${SCOPECOV}" diff all.json one.json --fail-on-loss
                WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE status OUTPUT_VARIABLE out)
if(NOT status EQUAL 1)
    message(FATAL_ERROR "diff --fail-on-loss exit ${status}, expected 1:\n${out}")
endif()
expect("${out}" "  no longer covered  5\n")
