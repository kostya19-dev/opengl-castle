cmake_minimum_required(VERSION 3.22)
project(Castle VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(glm REQUIRED)
find_path(STB_INCLUDE_DIR stb_image_write.h PATH_SUFFIXES stb REQUIRED)

add_library(castle_core
    src/gl/shader_source.cpp
    src/geometry/mesh_data.cpp
    src/geometry/mesh_builder.cpp
    src/world/terrain.cpp
    src/world/fortress.cpp
    src/world/scenery.cpp
    src/world/occlusion.cpp
    src/world/world.cpp
    src/render/camera.cpp
    src/render/lighting.cpp)
target_include_directories(castle_core PUBLIC src)
target_link_libraries(castle_core PUBLIC glm::glm)

add_library(castle_gl
    src/gl/shader.cpp
    src/gl/mesh.cpp
    src/gl/shadow_map.cpp
    src/gl/render_target.cpp
    src/render/renderer.cpp
    src/render/screenshot.cpp)
target_include_directories(castle_gl SYSTEM PRIVATE ${STB_INCLUDE_DIR})
target_compile_definitions(castle_gl PRIVATE CASTLE_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders")
target_link_libraries(castle_gl PUBLIC castle_core GLEW::GLEW OpenGL::GL)

add_executable(castle src/main.cpp src/app.cpp src/window.cpp)
target_link_libraries(castle PRIVATE castle_gl glfw)

foreach(target castle_core castle_gl castle)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
    endif()
endforeach()

enable_testing()
add_executable(geometry-tests tests/geometry_tests.cpp)
target_link_libraries(geometry-tests PRIVATE castle_core)
add_test(NAME geometry COMMAND geometry-tests)
add_executable(world-tests tests/world_tests.cpp)
target_link_libraries(world-tests PRIVATE castle_core)
add_test(NAME world COMMAND world-tests)
add_executable(lighting-tests tests/lighting_tests.cpp)
target_link_libraries(lighting-tests PRIVATE castle_core)
add_test(NAME lighting COMMAND lighting-tests)
add_executable(occlusion-tests tests/occlusion_tests.cpp)
target_link_libraries(occlusion-tests PRIVATE castle_core)
add_test(NAME occlusion COMMAND occlusion-tests)
add_executable(shader-source-tests tests/shader_source_tests.cpp)
target_link_libraries(shader-source-tests PRIVATE castle_core)
target_compile_definitions(shader-source-tests PRIVATE CASTLE_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders")
add_test(NAME shader-source COMMAND shader-source-tests)
add_test(NAME render COMMAND castle --screenshot ${CMAKE_CURRENT_BINARY_DIR}/smoke.png --width 320 --height 180)
