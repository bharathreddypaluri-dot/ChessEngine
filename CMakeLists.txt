cmake_minimum_required(VERSION 3.16)

project(ChessEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(chess_core STATIC
    src/Board.cpp
)
add_executable(chess
    src/main.cpp
)

target_link_libraries(chess PRIVATE chess_core)

target_include_directories(chess PRIVATE include)

target_compile_options(chess PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)