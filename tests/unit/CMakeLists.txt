add_executable(scopecov_unit
    main.cpp
    json_test.cpp
    gcov_json_test.cpp
    aggregate_test.cpp
    scope_test.cpp
    report_test.cpp
    yaml_test.cpp
    config_test.cpp
    discover_test.cpp
    runs_test.cpp
    conditions_test.cpp
    stream_test.cpp
    html_test.cpp
    diff_test.cpp)
target_link_libraries(scopecov_unit PRIVATE scopecov_core)
target_include_directories(scopecov_unit SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/tests/third_party)

add_test(NAME unit COMMAND scopecov_unit)
