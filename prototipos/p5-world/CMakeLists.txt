# Prototype 5: open world in chunks (terrain, character, camera, robot). Uses the engine from this repository.
cmake_minimum_required(VERSION 3.25)
project(p5world C CXX)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../engine ${CMAKE_BINARY_DIR}/claiengine)

add_executable(p5world src/main.cpp)
target_link_libraries(p5world PRIVATE claie)
target_compile_definitions(p5world PRIVATE P5_GAME="${CMAKE_CURRENT_SOURCE_DIR}/game")

add_executable(tests tests/tests.cpp)
target_link_libraries(tests PRIVATE claie)
target_compile_definitions(tests PRIVATE P5_GAME="${CMAKE_CURRENT_SOURCE_DIR}/game")
