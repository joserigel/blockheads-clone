#include "game.hpp"

#include "climate.hpp"
#include "fluids.hpp"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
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
    const SpawnLocation portal = world_.PlaceSpawnPortal(spawn);
    worker_.SpawnAt(world_, spawn.x, spawn.y);
    worker_.SetPortalLocation(portal);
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

        int hotbar_slot = 0;
        if (input_.ConsumeHotbarSlot(hotbar_slot)) {
            worker_.Items().SelectPrimary(hotbar_slot);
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
        if (input_.ConsumeProfileToggle()) {
            hud_.ToggleProfile();
        }
        if (input_.ConsumeEatRequest()) {
            worker_.EatFirstAvailableFood();
        }
        if (input_.ConsumeMeditateRequest()) {
            worker_.StartMeditate();
        }
        if (input_.ConsumeSleepToggle()) {
            if (worker_.IsRestingOrMeditating()) {
                worker_.WakeUp();
            } else {
                worker_.StartSleepOnFloor();
            }
        }
        if (input_.ConsumeRecenterRequest()) {
            camera_.SetVisibleHeight(kDefaultVisibleHeight);
            follow_worker_ = true;
            CenterCameraOnWorker();
        }

        const float time_scale = worker_.IsRestingOrMeditating()
                                     ? 20.0F
                                     : (input_.IsTimeFastForwardHeld() ? 120.0F
                                                                       : 1.0F);
        clock_.Advance(dt, time_scale);

        int fb_width = 0;
        int fb_height = 0;
        glfwGetFramebufferSize(renderer_.Window(), &fb_width, &fb_height);
        const float aspect =
            (fb_width > 0 && fb_height > 0)
                ? (static_cast<float>(fb_width) / static_cast<float>(fb_height))
                : 1.333F;

        float click_px = 0.0F;
        float click_py = 0.0F;
        float click_ndc_x = 0.0F;
        float click_ndc_y = 0.0F;
        int win_w = 0;
        int win_h = 0;
        const bool has_click = input_.ConsumeLeftClick(
            click_px, click_py, click_ndc_x, click_ndc_y, win_w, win_h);
        const bool hud_consumed =
            has_click &&
            hud_.HandleClick(click_px, click_py, win_w, win_h, world_, worker_);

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
                        worker_.Items().ActiveItemId(),
                        target,
                        overlay.hovered_tile.hit_foreground,
                        backwall_exposed);
                    overlay.show_hover = true;
                }
            }

            if (has_click && !hud_consumed) {
                const PickResult click_pick =
                    camera_.PickTile(world_, click_ndc_x, click_ndc_y, aspect);
                if (click_pick.valid) {
                    const Tile clicked_tile =
                        world_.GetTile(click_pick.wrapped_x, click_pick.y);
                    const ItemId active_item = worker_.Items().ActiveItemId();
                    if (worker_.ContainsWorldPoint(
                            world_, click_pick.world_x, click_pick.world_y)) {
                        worker_.ClearQueue();
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               IsInteractiveStation(clicked_tile.midground) &&
                               active_item == ItemId::kNone) {
                        hud_.OpenStation(click_pick.wrapped_x,
                                         click_pick.y,
                                         clicked_tile.midground);
                    } else {
                        worker_.QueueOrToggleTile(world_,
                                                  click_pick.wrapped_x,
                                                  click_pick.y,
                                                  click_pick.hit_foreground);
                    }
                }
            }
        }

        SkyState sky =
            clock_.EvaluateSky(camera_.CenterX(), world_.Width());
        const bool is_night =
            (sky.time_of_day < 0.25F || sky.time_of_day > 0.75F);
        const int cam_wx =
            world_.WrapX(static_cast<int>(std::round(camera_.CenterX())));
        const int cam_wy =
            std::clamp(static_cast<int>(std::round(camera_.CenterY())),
                       0,
                       std::max(0, world_.Height() - 1));
        const float cam_temp_c =
            ComputeTemperatureCelsius(world_, sky, cam_wx, cam_wy);
        const int surface_above =
            std::clamp(world_.SurfaceHeightAt(cam_wx) + 1, 0, world_.Height() - 1);
        const float surface_temp_c =
            ComputeTemperatureCelsius(world_, sky, cam_wx, surface_above);
        const WeatherType weather =
            EvaluateWeather(world_, sky, cam_wx, surface_temp_c);
        sky.sky_light_tint *= WeatherLightMultiplier(weather);

        const int worker_wx = world_.WrapX(worker_.TileX());
        const int worker_wy =
            std::clamp(worker_.TileY(), 0, std::max(0, world_.Height() - 1));
        const float worker_temp_c =
            ComputeTemperatureCelsius(world_, sky, worker_wx, worker_wy);

        const float sim_dt =
            dt * (worker_.IsRestingOrMeditating() ? 20.0F : 1.0F);
        worker_.Update(world_,
                       sim_dt,
                       is_night,
                       worker_temp_c,
                       weather == WeatherType::kRain);

        fluid_accumulator_ += dt * time_scale;
        int fluid_substeps = 0;
        while (fluid_accumulator_ >= 0.25F && fluid_substeps < 2) {
            fluid_accumulator_ -= 0.25F;
            const int fx_center = worker_wx;
            const int fy_center = worker_wy;
            StepFluidsRegion(world_,
                             fx_center - 28,
                             fx_center + 28,
                             std::max(1, fy_center - 24),
                             std::min(world_.Height() - 2, fy_center + 24),
                             surface_temp_c,
                             true,
                             fluid_step_parity_++);
            ++fluid_substeps;
        }
        if (fluid_accumulator_ > 0.5F) {
            fluid_accumulator_ = 0.0F;
        }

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

        UpdateWindowTitle();
        renderer_.DrawFrame(world_,
                            camera_,
                            worker_,
                            sky,
                            overlay,
                            hud_,
                            clock_,
                            time_scale,
                            cam_temp_c,
                            weather);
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
    const ItemInfo& active_info =
        GetItemInfo(worker_.Items().ActiveItemId());

    std::ostringstream title;
    title << "Blockheads | [" << (worker_.Items().ActivePrimary() + 1)
          << "] " << active_info.name
          << " | " << StatusText(worker_.Survival())
          << " | Day " << clock_.DayNumber() << " "
          << std::setw(2) << std::setfill('0') << hours << ':'
          << std::setw(2) << std::setfill('0') << minutes
          << " | Queue: " << worker_.Queue().size();
    const std::string title_str = title.str();
    if (title_str != last_window_title_) {
        last_window_title_ = title_str;
        renderer_.SetWindowTitle(last_window_title_.c_str());
    }
}

}  // namespace blockheads
