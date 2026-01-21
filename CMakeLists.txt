cmake_minimum_required(VERSION 3.26)
project(DBWriter)

set(CMAKE_CXX_STANDARD 23)


set(API_DIR "${CMAKE_SOURCE_DIR}" )
set(BIN_DIR "${CMAKE_SOURCE_DIR}/bin" )
set(OUT_DIR "${BIN_DIR}")

find_package(PkgConfig REQUIRED)
pkg_check_modules(SQLITE3 REQUIRED sqlite3)

include_directories(${SQLITE3_INCLUDE_DIRS})

add_executable(${PROJECT_NAME} main.cpp)

target_link_libraries(${PROJECT_NAME} ${SQLITE3_LIBRARIES})

set_target_properties(${PROJECT_NAME} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY "${BIN_DIR}"
        LIBRARY_OUTPUT_DIRECTORY "${BIN_DIR}"
        RUNTIME_OUTPUT_DIRECTORY "${BIN_DIR}")