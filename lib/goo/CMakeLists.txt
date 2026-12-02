cmake_minimum_required(VERSION 3.16)

add_library(goo INTERFACE)
file(GLOB_RECURSE goo_headers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")
target_sources(goo INTERFACE ${goo_headers})
target_include_directories(goo INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
