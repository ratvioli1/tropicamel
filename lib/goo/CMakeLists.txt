cmake_minimum_required(VERSION 3.16)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
project(goo LANGUAGES CXX)

add_library(goo STATIC src/Stub.cpp)
target_include_directories(goo PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
