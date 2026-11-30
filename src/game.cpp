#include "game.hpp"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace blockheads {

namespace {

constexpr int kExplorationRevealRadius = 24;

}  // namespace

int Game::Run() {
    world_.Initialize();

    const SpawnLocation spawn = world_.FindDrySpawn();
    worker_.SpawnAt(world_, spawn.x, spawn.y);
    world_.RevealAround(spawn.x, spawn.y, kExplorationRevealRadius);
    last_reveal_x_ = spawn.x;
    last_reveal_y_ = spawn.y;

    camera_.Configure(world_.Width(), world_.Height());
    camera_.SetVisibleHeight(kDefaultVisibleHeight);
    CenterCameraOnWorker();

    std::cout << "Starting Blockheads...\n";
    if (!renderer_.Initialize()) {
        return 1;
    }
    input_.Attach(renderer_.Window());
    UpdateWindowTitle();

    double last_time = glfwGetTime();
    while (!renderer_.ShouldClose()) {
        renderer_.PollEvents();

        const double now = glfwGetTime();
        const float dt = std::clamp(static_cast<float>(now - last_time), 0.0F, 0.1F);
        last_time = now;

        input_.Update(camera_, dt);
        if (input_.DidManualPan()) {
            follow_worker_ = false;
        }

        HeldItem selected_item = worker_.ActiveItem();
        if (input_.ConsumeSelectedItem(selected_item)) {
            worker_.SetHeldItem(selected_item);
        }
        if (input_.ConsumeClearQueue()) {
            worker_.ClearQueue();
        }
        if (input_.ConsumeFollowToggle()) {
            follow_worker_ = !follow_worker_;
        }
        if (input_.ConsumeDayNightToggle()) {
            clock_.ToggleDayNight();
        }
        if (input_.ConsumeRecenterRequest()) {
            camera_.SetVisibleHeight(kDefaultVisibleHeight);
            follow_worker_ = true;
            CenterCameraOnWorker();
        }

        clock_.Advance(dt, input_.IsTimeFastForwardHeld() ? 120.0F : 1.0F);

        int fb_width = 0;
        int fb_height = 0;
        glfwGetFramebufferSize(renderer_.Window(), &fb_width, &fb_height);
        const float aspect =
            (fb_width > 0 && fb_height > 0)
                ? (static_cast<float>(fb_width) / static_cast<float>(fb_height))
                : 1.333F;

        RenderOverlayState overlay;
        if (!camera_.IsMapView()) {
            float ndc_x = 0.0F;
            float ndc_y = 0.0F;
            if (input_.CursorNdc(ndc_x, ndc_y)) {
                overlay.hovered_tile =
                    camera_.PickTile(world_, ndc_x, ndc_y, aspect);
                if (overlay.hovered_tile.valid) {
                    const Tile target = world_.GetTile(
                        overlay.hovered_tile.wrapped_x, overlay.hovered_tile.y);
                    const bool backwall_exposed = world_.CanMineBackwall(
                        overlay.hovered_tile.wrapped_x, overlay.hovered_tile.y);
                    overlay.hover_match = EvaluateToolMatch(
                        worker_.ActiveItem(),
                        target,
                        overlay.hovered_tile.hit_foreground,
                        backwall_exposed);
                    overlay.show_hover = true;
                }
            }

            float click_ndc_x = 0.0F;
            float click_ndc_y = 0.0F;
            if (input_.ConsumeLeftClickNdc(click_ndc_x, click_ndc_y)) {
                const PickResult click_pick =
                    camera_.PickTile(world_, click_ndc_x, click_ndc_y, aspect);
                if (click_pick.valid) {
                    if (worker_.ContainsWorldPoint(
                            world_, click_pick.world_x, click_pick.world_y)) {
                        worker_.ClearQueue();
                    } else {
                        worker_.QueueOrToggleTile(world_,
                                                  click_pick.wrapped_x,
                                                  click_pick.y,
                                                  click_pick.hit_foreground);
                    }
                }
            }
        } else {
            float click_ndc_x = 0.0F;
            float click_ndc_y = 0.0F;
            input_.ConsumeLeftClickNdc(click_ndc_x, click_ndc_y);
        }

        worker_.Update(world_, dt);
        const int cur_tx = world_.WrapX(worker_.TileX());
        const int cur_ty = worker_.TileY();
        if (cur_tx != last_reveal_x_ || cur_ty != last_reveal_y_) {
            world_.RevealAround(cur_tx, cur_ty, kExplorationRevealRadius);
            last_reveal_x_ = cur_tx;
            last_reveal_y_ = cur_ty;
        }

        if (follow_worker_) {
            CenterCameraOnWorker();
        }

        if (fb_width > 0 && fb_height > 0) {
            const VisibleChunkRange visible = camera_.ComputeVisibleChunks(aspect);
            world_.EnsureRegionGenerated(
                visible.min_cx, visible.max_cx, visible.min_cy, visible.max_cy);
        }

        const SkyState sky =
            clock_.EvaluateSky(camera_.CenterX(), world_.Width());
        UpdateWindowTitle();
        renderer_.DrawFrame(world_, camera_, worker_, sky, overlay);
    }

    return 0;
}

void Game::CenterCameraOnWorker() noexcept {
    camera_.SetCenter(worker_.PosX(), worker_.PosY() + 1.0F);
}

void Game::UpdateWindowTitle() noexcept {
    const int total_minutes =
        static_cast<int>(clock_.TimeOfDay() * 24.0F * 60.0F) % (24 * 60);
    const int hours = total_minutes / 60;
    const int minutes = total_minutes % 60;

    std::ostringstream title;
    title << "Blockheads | [" << (static_cast<int>(worker_.ActiveItem()) + 1)
          << "] " << HeldItemName(worker_.ActiveItem())
          << " | Day " << clock_.DayNumber() << " "
          << std::setw(2) << std::setfill('0') << hours << ':'
          << std::setw(2) << std::setfill('0') << minutes
          << " | Queue: " << worker_.Queue().size()
          << " | Follow: " << (follow_worker_ ? "ON" : "OFF");
    const std::string title_str = title.str();
    if (title_str != last_window_title_) {
        last_window_title_ = title_str;
        renderer_.SetWindowTitle(last_window_title_.c_str());
    }
}

}  // namespace blockheads
