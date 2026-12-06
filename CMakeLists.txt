cmake_minimum_required(VERSION 3.20)
project(GridRule VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(gridrule
    src/engine.cpp
    src/game_loader.cpp
)
target_include_directories(gridrule PUBLIC include)
target_compile_options(gridrule PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

add_executable(gridrule_cli src/main.cpp)
target_link_libraries(gridrule_cli PRIVATE gridrule)

add_executable(gridrule_tests tests/engine_tests.cpp)
target_link_libraries(gridrule_tests PRIVATE gridrule)

enable_testing()
add_test(NAME gridrule_tests COMMAND gridrule_tests)
