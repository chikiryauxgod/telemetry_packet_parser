cmake_minimum_required(VERSION 3.16)

project(telemetry_packet_parser VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_library(telemetry_packet_parser STATIC
    src/crc8.cpp
    src/frame_parser.cpp
    src/sensor_value_decoder.cpp
    src/telemetry_store.cpp
    src/telemetry_service.cpp
)

target_include_directories(telemetry_packet_parser
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(telemetry_packet_parser PUBLIC cxx_std_17)

add_executable(telemetry_example
    example/example.cpp
)

target_include_directories(telemetry_example
    PRIVATE
        ${PROJECT_SOURCE_DIR}
)

target_link_libraries(telemetry_example
    PRIVATE
        telemetry_packet_parser
)

add_executable(telemetry_black_box
    tests/integration/telemetry_black_box.cpp
)

target_include_directories(telemetry_black_box
    PRIVATE
        ${PROJECT_SOURCE_DIR}
)

target_link_libraries(telemetry_black_box
    PRIVATE
        telemetry_packet_parser
)

add_subdirectory(third_party/googletest)

enable_testing()

add_executable(telemetry_unit_tests
    tests/unit/crc8_test.cpp
    tests/unit/data_model_test.cpp
    tests/unit/frame_parser_test.cpp
    tests/unit/sensor_value_decoder_test.cpp
    tests/unit/telemetry_store_test.cpp
    tests/unit/telemetry_service_test.cpp
    tests/unit/telemetry_service_smoke_test.cpp
)

target_include_directories(telemetry_unit_tests
    PRIVATE
        ${PROJECT_SOURCE_DIR}
)

target_link_libraries(telemetry_unit_tests
    PRIVATE
        telemetry_packet_parser
        GTest::gtest_main
)

add_test(NAME telemetry_unit_tests COMMAND telemetry_unit_tests)
