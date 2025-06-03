cmake_minimum_required(VERSION 3.10.0)
project(sqlitedemo VERSION 0.1.0 LANGUAGES C CXX)

find_package(SQLite3 REQUIRED)

add_executable(sqlitedemo main.cpp)

target_link_libraries(sqlitedemo PRIVATE SQLite::SQLite3)