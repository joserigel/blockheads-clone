#include "game.hpp"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <iostream>

namespace blockheads {

int Game::Run() {
    world_.Initialize();
    worker_.Initialize();

    camera_.Configure(world_.Width(), world_.Height());
    camera_.SetVisibleHeight(kDefaultVisibleHeight);
    CenterCameraAtSpawn();

    std::cout << "Starting Blockheads...\n";
    if (!renderer_.Initialize()) {
        return 1;
    }
    input_.Attach(renderer_.Window());

    double last_time = glfwGetTime();
    while (!renderer_.ShouldClose()) {
        renderer_.PollEvents();

        const double now = glfwGetTime();
        const float dt = std::clamp(static_cast<float>(now - last_time), 0.0F, 0.1F);
        last_time = now;

        input_.UpdateCamera(camera_, dt);
        if (input_.ConsumeRecenterRequest()) {
            camera_.SetVisibleHeight(kDefaultVisibleHeight);
            CenterCameraAtSpawn();
        }

        int fb_width = 0;
        int fb_height = 0;
        glfwGetFramebufferSize(renderer_.Window(), &fb_width, &fb_height);
        if (fb_width > 0 && fb_height > 0) {
            const float aspect =
                static_cast<float>(fb_width) / static_cast<float>(fb_height);
            const VisibleChunkRange visible = camera_.ComputeVisibleChunks(aspect);
            world_.EnsureRegionGenerated(
                visible.min_cx, visible.max_cx, visible.min_cy, visible.max_cy);
        }

        renderer_.DrawFrame(world_, camera_);
    }

    return 0;
}

void Game::CenterCameraAtSpawn() noexcept {
    const float spawn_y = static_cast<float>(world_.SurfaceHeightAt(0)) + 2.0F;
    camera_.SetCenter(0.5F, spawn_y);
}

}  // namespace blockheads
