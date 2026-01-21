cmake_minimum_required(VERSION 3.25)
project(DBWriter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(BIN_DIR "${CMAKE_SOURCE_DIR}/bin")

find_package(SQLite3 REQUIRED)

add_library(sqlite_writer
    src/Database.cpp
    src/Schema.cpp
    src/Statement.cpp
    src/Transaction.cpp
    src/Writer.cpp
)

target_include_directories(sqlite_writer PUBLIC
    ${CMAKE_SOURCE_DIR}/include
    ${SQLite3_INCLUDE_DIRS}
)

target_link_libraries(sqlite_writer PUBLIC ${SQLite3_LIBRARIES})

add_executable(sqlite_writer_example examples/main.cpp)
target_link_libraries(sqlite_writer_example PRIVATE sqlite_writer)

add_executable(sqlite_writer_tests tests/test_sqlite_writer.cpp)
target_link_libraries(sqlite_writer_tests PRIVATE sqlite_writer)

enable_testing()
add_test(NAME sqlite_writer_tests COMMAND sqlite_writer_tests)

set_target_properties(sqlite_writer sqlite_writer_example sqlite_writer_tests PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${BIN_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${BIN_DIR}"
    RUNTIME_OUTPUT_DIRECTORY "${BIN_DIR}"
)
