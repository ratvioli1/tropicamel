cmake_minimum_required(VERSION 3.16)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
project(tropicamel LANGUAGES CXX)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../lib/goo" goo)

add_library(tropicamel_game src/Tropicamel.cpp)
target_include_directories(tropicamel_game PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(tropicamel_game PUBLIC goo)
target_compile_features(tropicamel_game PUBLIC cxx_std_17)

add_executable(tropicamel src/main.cpp)
target_link_libraries(tropicamel PRIVATE tropicamel_game)
target_compile_definitions(tropicamel PRIVATE TROPICAMEL_BOARD_PATH="${CMAKE_CURRENT_SOURCE_DIR}/board.csv")
