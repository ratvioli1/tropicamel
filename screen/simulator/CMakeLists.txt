# Based on https://github.com/Forairaaaaa/LGFX_Simulator_SDL
cmake_minimum_required(VERSION 3.16)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
project(tropicamel_simulator LANGUAGES C CXX ASM)

include(FetchContent)
FetchContent_Declare(lovyangfx
    GIT_REPOSITORY https://github.com/lovyan03/LovyanGFX.git
    GIT_TAG 1.1.16
    GIT_SHALLOW TRUE)
FetchContent_GetProperties(lovyangfx)
if(NOT lovyangfx_POPULATED)
    FetchContent_Populate(lovyangfx)
endif()

find_package(SDL2 REQUIRED)
find_package(Threads REQUIRED)

set(lgfx_src "${lovyangfx_SOURCE_DIR}/src")
file(GLOB lgfx_sources CONFIGURE_DEPENDS
    "${lgfx_src}/lgfx/Fonts/efont/*.c"
    "${lgfx_src}/lgfx/Fonts/IPA/*.c"
    "${lgfx_src}/lgfx/utility/*.c"
    "${lgfx_src}/lgfx/v1/*.cpp"
    "${lgfx_src}/lgfx/v1/misc/*.cpp"
    "${lgfx_src}/lgfx/v1/platforms/sdl/*.cpp")

set(game_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../game")
set(panel_dir "${CMAKE_CURRENT_SOURCE_DIR}/../crowpanel/game")
add_subdirectory("${game_dir}" board-game EXCLUDE_FROM_ALL)

add_executable(tropicamel-simulator
    LGFX_SDL.cpp
    main.cpp
    ${lgfx_sources}
    "${lgfx_src}/lgfx/v1/panel/Panel_Device.cpp"
    "${lgfx_src}/lgfx/v1/panel/Panel_FrameBufferBase.cpp"
    "${panel_dir}/src/GameScreen.cpp"
    "${panel_dir}/src/Assets.cpp"
    "${panel_dir}/src/Assets.S")

target_include_directories(tropicamel-simulator PRIVATE "${lgfx_src}" "${panel_dir}/src")
target_compile_definitions(tropicamel-simulator PRIVATE
    LGFX_SDL TROPICAMEL_BOARD_CSV="${game_dir}/board.csv")
target_compile_options(tropicamel-simulator PRIVATE "$<$<COMPILE_LANGUAGE:ASM>:-Wa,-I,${panel_dir}>")

file(GLOB panel_images CONFIGURE_DEPENDS "${panel_dir}/images/*.png")

set_source_files_properties("${panel_dir}/src/Assets.S" PROPERTIES OBJECT_DEPENDS "${panel_images}")

target_link_libraries(tropicamel-simulator PRIVATE SDL2::SDL2 Threads::Threads tropicamel_game goo)
target_compile_features(tropicamel-simulator PRIVATE cxx_std_17)
