cmake_minimum_required(VERSION 4.1)

if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
            CACHE STRING "vcpkg toolchain file")
endif()
if(DEFINED ENV{VCPKG_ROOT})
    list(PREPEND CMAKE_PREFIX_PATH "$ENV{VCPKG_ROOT}/installed/x64-windows")
endif()

project(GB_Emulator)

set(CMAKE_CXX_STANDARD 20)

if(EXISTS "${CMAKE_SOURCE_DIR}/.local-deps/prefix")
    list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/.local-deps/prefix")
endif()

find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_path(STB_INCLUDE_DIR stb_image.h REQUIRED)

#include_directories(Graphics_Engine/include)
#include_directories(Graphics_Engine/sample_projects/game_of_life)
#include_directories(Graphics_Engine/sample_projects/snake)
#include_directories(Graphics_Engine/src/internal)

add_executable(GB_Emulator
#        Graphics_Engine/include/color.h
#        Graphics_Engine/include/engine.h
#        Graphics_Engine/include/keyboard_mouse_inputs.h
#        Graphics_Engine/sample_projects/falling_sand/fallingsand.cpp
#        Graphics_Engine/sample_projects/game_of_life/gameoflife.cpp
#        Graphics_Engine/sample_projects/game_of_life/GOL_helpers.cpp
#        Graphics_Engine/sample_projects/game_of_life/GOL_helpers.h
#        Graphics_Engine/sample_projects/snake/snake.cpp
#        Graphics_Engine/sample_projects/snake/snake_helpers.cpp
#        Graphics_Engine/sample_projects/snake/snake_helpers.h
#        Graphics_Engine/src/internal/draw.h
#        Graphics_Engine/src/internal/input.h
#        Graphics_Engine/src/internal/renderer.h
#        Graphics_Engine/src/internal/textures.h
#        Graphics_Engine/src/internal/window.h
        Graphics_Engine/src/draw.cpp
        Graphics_Engine/src/engine.cpp
        Graphics_Engine/src/input.cpp
        Graphics_Engine/src/renderer.cpp
        Graphics_Engine/src/textures.cpp
        Graphics_Engine/src/window.cpp
        Emulator/main.cpp
        Emulator/GameBoy.cpp
        Emulator/GameBoy.h
        Emulator/cpu/CPU.cpp
        Emulator/cpu/CPU.h
        Emulator/debug/Debugger.cpp
        Emulator/debug/Debugger.h
        Emulator/joypad/Joypad.cpp
        Emulator/joypad/Joypad.h
        Emulator/memory/Bus.cpp
        Emulator/memory/Bus.h
        Emulator/ppu/PPU.cpp
        Emulator/ppu/PPU.h
        Emulator/timer/Timer.cpp
        Emulator/timer/Timer.h
        Emulator/cartridge/Cartridge.cpp
        Emulator/cartridge/Cartridge.h)

target_include_directories(GB_Emulator PRIVATE
        "${STB_INCLUDE_DIR}"
        Graphics_Engine/include
        Graphics_Engine/src)
target_compile_definitions(GB_Emulator PRIVATE
        GB_ENGINE_ASSET_DIR="${CMAKE_SOURCE_DIR}/Graphics_Engine/assets")
target_link_libraries(GB_Emulator PRIVATE
        glfw
        glad::glad
        OpenGL::GL)

get_target_property(GLFW_TARGET_TYPE glfw TYPE)
if(WIN32 AND GLFW_TARGET_TYPE STREQUAL "SHARED_LIBRARY")
    add_custom_command(TARGET GB_Emulator POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:glfw>"
            "$<TARGET_FILE_DIR:GB_Emulator>")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(GB_Emulator_cpu_tests
            tests/CPU_tests.cpp
            Emulator/cpu/CPU.cpp
            Emulator/debug/Debugger.cpp
            Emulator/joypad/Joypad.cpp
            Emulator/memory/Bus.cpp
            Emulator/ppu/PPU.cpp
            Emulator/cartridge/Cartridge.cpp
            Emulator/timer/Timer.cpp)
    add_test(NAME GB_Emulator_cpu_tests COMMAND GB_Emulator_cpu_tests)
endif()
