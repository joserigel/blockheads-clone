cmake_minimum_required(VERSION 3.16)

project(Blockheads LANGUAGES CXX)

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)

include(FetchContent)

# Assimp enables its test suite by default; disable non-library targets for
# this project and build the dependency directly from its pinned release.
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG v5.4.3
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(assimp)

# Link this target from game targets to use OpenGL, GLEW, GLM, and Assimp.
add_library(blockheads_graphics_dependencies INTERFACE)
target_compile_features(blockheads_graphics_dependencies INTERFACE cxx_std_20)
target_link_libraries(blockheads_graphics_dependencies INTERFACE OpenGL::GL)

if(TARGET GLEW::GLEW)
    target_link_libraries(blockheads_graphics_dependencies INTERFACE GLEW::GLEW)
elseif(TARGET GLEW::glew)
    target_link_libraries(blockheads_graphics_dependencies INTERFACE GLEW::glew)
elseif(TARGET GLEW::glew_s)
    target_link_libraries(blockheads_graphics_dependencies INTERFACE GLEW::glew_s)
else()
    message(FATAL_ERROR "The GLEW package was found but did not export a known CMake target")
endif()

if(TARGET glm::glm)
    target_link_libraries(blockheads_graphics_dependencies INTERFACE glm::glm)
elseif(TARGET glm::glm-header-only)
    target_link_libraries(blockheads_graphics_dependencies INTERFACE glm::glm-header-only)
elseif(DEFINED GLM_INCLUDE_DIRS)
    target_include_directories(blockheads_graphics_dependencies INTERFACE ${GLM_INCLUDE_DIRS})
else()
    message(FATAL_ERROR "The GLM package was found but did not export a known CMake target or include path")
endif()

# Assimp exports assimp::assimp in current releases; support the plain
# `assimp` target exported by some package managers as well.
if(TARGET assimp::assimp)
    target_link_libraries(blockheads_graphics_dependencies INTERFACE assimp::assimp)
elseif(TARGET assimp)
    target_link_libraries(blockheads_graphics_dependencies INTERFACE assimp)
else()
    message(FATAL_ERROR "The Assimp package was found but did not export a known CMake target")
endif()

add_executable(blockheads
    src/main.cpp
    src/game.cpp
    src/renderer.cpp
    src/shader.cpp
    src/world.cpp
    src/worker.cpp
)
target_include_directories(blockheads PRIVATE src)
target_link_libraries(blockheads PRIVATE blockheads_graphics_dependencies glfw)
