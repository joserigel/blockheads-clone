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

# Math interface kept separate from OpenGL so pure simulation tests have no GPU dependency.
add_library(blockheads_math INTERFACE)
target_compile_features(blockheads_math INTERFACE cxx_std_20)

if(TARGET glm::glm)
    target_link_libraries(blockheads_math INTERFACE glm::glm)
elseif(TARGET glm::glm-header-only)
    target_link_libraries(blockheads_math INTERFACE glm::glm-header-only)
elseif(DEFINED GLM_INCLUDE_DIRS)
    target_include_directories(blockheads_math INTERFACE ${GLM_INCLUDE_DIRS})
else()
    message(FATAL_ERROR "The GLM package was found but did not export a known CMake target or include path")
endif()

# Pure simulation library (world, terrain, lighting, clock, meshing, camera, pathfinding, survival, crafting, workers, ecosystem, economy, audio, persistence, networking).
add_library(blockheads_sim STATIC
    src/audio.cpp
    src/camera.cpp
    src/chunk_mesh.cpp
    src/climate.cpp
    src/crafting.cpp
    src/economy.cpp
    src/ecosystem.cpp
    src/electricity.cpp
    src/fluids.cpp
    src/game_rules.cpp
    src/inventory.cpp
    src/lighting.cpp
    src/net_messages.cpp
    src/net_protocol.cpp
    src/net_session.cpp
    src/net_socket.cpp
    src/paint.cpp
    src/pathfinder.cpp
    src/persistence.cpp
    src/storage.cpp
    src/survival.cpp
    src/texture_atlas.cpp
    src/worker.cpp
    src/worker_manager.cpp
    src/world.cpp
    src/world_clock.cpp
    src/world_generator.cpp
)
target_include_directories(blockheads_sim PUBLIC src)
target_link_libraries(blockheads_sim PUBLIC blockheads_math)
if(WIN32)
    target_link_libraries(blockheads_sim PUBLIC ws2_32)
endif()

# Link this target from game targets to use OpenGL, GLEW, GLM, and Assimp.
add_library(blockheads_graphics_dependencies INTERFACE)
target_compile_features(blockheads_graphics_dependencies INTERFACE cxx_std_20)
target_link_libraries(blockheads_graphics_dependencies INTERFACE blockheads_math OpenGL::GL)

if(TARGET GLEW::GLEW)
    target_link_libraries(blockheads_graphics_dependencies INTERFACE GLEW::GLEW)
elseif(TARGET GLEW::glew)
    target_link_libraries(blockheads_graphics_dependencies INTERFACE GLEW::glew)
elseif(TARGET GLEW::glew_s)
    target_link_libraries(blockheads_graphics_dependencies INTERFACE GLEW::glew_s)
else()
    message(FATAL_ERROR "The GLEW package was found but did not export a known CMake target")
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
    src/audio_playback.cpp
    src/game.cpp
    src/hud.cpp
    src/input.cpp
    src/renderer.cpp
    src/shader.cpp
    src/ui_font.cpp
)
target_include_directories(blockheads PRIVATE src)
target_link_libraries(blockheads PRIVATE blockheads_sim blockheads_graphics_dependencies glfw)
if(WIN32)
    target_link_libraries(blockheads PRIVATE winmm gdi32)
endif()

add_executable(blockheads_server
    src/server_main.cpp
)
target_include_directories(blockheads_server PRIVATE src)
target_link_libraries(blockheads_server PRIVATE blockheads_sim)

include(CTest)
if(BUILD_TESTING)
    add_executable(blockheads_world_tests
        tests/world_tests.cpp
    )
    target_link_libraries(blockheads_world_tests PRIVATE blockheads_sim)
    add_test(NAME blockheads_world_tests COMMAND blockheads_world_tests)

    add_executable(blockheads_worker_tests
        tests/worker_tests.cpp
    )
    target_link_libraries(blockheads_worker_tests PRIVATE blockheads_sim)
    add_test(NAME blockheads_worker_tests COMMAND blockheads_worker_tests)

    add_executable(blockheads_lighting_tests
        tests/lighting_tests.cpp
    )
    target_link_libraries(blockheads_lighting_tests PRIVATE blockheads_sim)
    add_test(NAME blockheads_lighting_tests COMMAND blockheads_lighting_tests)

    add_executable(blockheads_survival_tests
        tests/survival_tests.cpp
    )
    target_link_libraries(blockheads_survival_tests PRIVATE blockheads_sim)
    add_test(NAME blockheads_survival_tests COMMAND blockheads_survival_tests)

    add_executable(blockheads_phase5_tests
        tests/phase5_tests.cpp
    )
    target_link_libraries(blockheads_phase5_tests PRIVATE blockheads_sim)
    add_test(NAME blockheads_phase5_tests COMMAND blockheads_phase5_tests)

    add_executable(blockheads_phase6_tests
        tests/phase6_tests.cpp
    )
    target_link_libraries(blockheads_phase6_tests PRIVATE blockheads_sim)
    add_test(NAME blockheads_phase6_tests COMMAND blockheads_phase6_tests)

    add_executable(blockheads_phase7_tests
        tests/phase7_tests.cpp
    )
    target_link_libraries(blockheads_phase7_tests PRIVATE blockheads_sim)
    add_test(NAME blockheads_phase7_tests COMMAND blockheads_phase7_tests)

    add_executable(blockheads_net_tests
        tests/net_tests.cpp
    )
    target_link_libraries(blockheads_net_tests PRIVATE blockheads_sim)
    add_test(NAME blockheads_net_tests COMMAND blockheads_net_tests)
endif()
