cmake_minimum_required(VERSION 3.16)

project(ChessEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)
set(SFML_LIBS sfml-graphics sfml-window sfml-system)


find_package(Threads REQUIRED)

add_library(chess_core STATIC
    src/Board.cpp
    src/MoveGenerator.cpp
    src/Perft.cpp
    src/Search.cpp
    src/Evaluator.cpp
    src/MoveOrdering.cpp
)

target_include_directories(chess_core PUBLIC include)

add_executable(chess
    src/main.cpp
    src/ChessGUI.cpp
)

target_link_libraries(chess PRIVATE 
    chess_core
    ${SFML_LIBS}
    Threads::Threads
)

add_executable(benchmark
    tests/benchmark_main.cpp
)

target_link_libraries(benchmark PRIVATE
    chess_core
    ${SFML_LIBS}
    Threads::Threads
)

foreach(target chess_core chess benchmark)
    target_compile_options(${target} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-O2>
    )
endforeach()
