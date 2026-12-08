cmake_minimum_required(VERSION 3.16)
project(ultimate_tic_tac_toe_ai CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(uttt src/Board.cpp src/EasyAI.cpp src/MediumAI.cpp src/HardAI.cpp)
target_include_directories(uttt PUBLIC src)

add_executable(arena apps/arena.cpp)
target_link_libraries(arena PRIVATE uttt)

enable_testing()
add_executable(uttt_tests tests/tests.cpp)
target_link_libraries(uttt_tests PRIVATE uttt)
add_test(NAME uttt_tests COMMAND uttt_tests)
