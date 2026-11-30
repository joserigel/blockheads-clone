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
    portal_ = world_.PlaceSpawnPortal(spawn);
    workers_.SpawnInitial(world_, spawn, portal_);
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

        Worker& active_worker = workers_.ActiveWorker();

        float cur_px = -1.0F;
        float cur_py = -1.0F;
        int cur_win_w = 0;
        int cur_win_h = 0;
        const bool has_cursor =
            input_.CursorWindowPos(cur_px, cur_py, cur_win_w, cur_win_h);
        const bool cursor_over_hud =
            has_cursor &&
            hud_.IsPointOverHud(cur_px, cur_py, cur_win_w, cur_win_h,
                                active_worker, &workers_);

        input_.Update(camera_, dt, cursor_over_hud);
        if (input_.DidManualPan()) {
            follow_worker_ = false;
        }

        if (input_.ConsumeEscapeRequest()) {
            if (!hud_.CloseTopPanel()) {
                if (camera_.IsMapView()) {
                    camera_.SetVisibleHeight(kDefaultVisibleHeight);
                } else {
                    input_.RequestCloseWindow();
                }
            }
        }

        int hotbar_slot = 0;
        if (input_.ConsumeHotbarSlot(hotbar_slot)) {
            active_worker.Items().SelectPrimary(hotbar_slot);
        }
        if (input_.ConsumeBasketSubCycle()) {
            const int active_p = active_worker.Items().ActivePrimary();
            if (active_worker.Items().Slot(active_p).item.id == ItemId::kBasket) {
                int next_sub = active_worker.Items().ActiveSubSlot() + 1;
                if (next_sub >= kBasketSubSlotCount) {
                    active_worker.Items().SelectPrimary(active_p);
                } else {
                    active_worker.Items().SelectBasketSubSlot(active_p, next_sub);
                }
            } else {
                for (int i = 0; i < kPrimarySlotCount; ++i) {
                    if (active_worker.Items().Slot(i).item.id == ItemId::kBasket) {
                        active_worker.Items().SelectBasketSubSlot(i, 0);
                        break;
                    }
                }
            }
        }
        const int paint_delta = input_.ConsumePaintCycleDelta();
        if (paint_delta != 0) {
            active_worker.CyclePaintColor(paint_delta);
        }
        if (input_.ConsumeNextWorkerRequest() && workers_.Count() > 1) {
            workers_.SelectWorker((workers_.ActiveIndex() + 1) % workers_.Count());
            follow_worker_ = true;
            CenterCameraOnWorker();
        }
        if (input_.ConsumeClearQueue()) {
            active_worker.ClearQueue();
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
        if (input_.ConsumeInventoryToggle()) {
            hud_.ToggleInventory();
        }
        if (input_.ConsumeHelpToggle()) {
            hud_.ToggleHelp();
        }
        if (input_.ConsumeEatRequest()) {
            active_worker.EatFirstAvailableFood();
        }
        if (input_.ConsumeMeditateRequest()) {
            active_worker.StartMeditate();
        }
        if (input_.ConsumeSleepToggle()) {
            if (active_worker.IsRestingOrMeditating()) {
                active_worker.WakeUp();
            } else {
                active_worker.StartSleepOnFloor();
            }
        }
        if (input_.ConsumeRecenterRequest()) {
            camera_.SetVisibleHeight(kDefaultVisibleHeight);
            follow_worker_ = true;
            CenterCameraOnWorker();
        }

        const bool all_resting = workers_.AllRestingOrMeditating();
        const float time_scale = all_resting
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
        bool toggle_follow_from_hud = false;
        const bool hud_consumed =
            has_click &&
            hud_.HandleClick(click_px, click_py, win_w, win_h, world_,
                             workers_.ActiveWorker(), &toggle_follow_from_hud,
                             &workers_, &storage_);
        if (toggle_follow_from_hud) {
            follow_worker_ = !follow_worker_;
        }
        Worker& cur_worker = workers_.ActiveWorker();

        float rclick_px = 0.0F;
        float rclick_py = 0.0F;
        float rclick_ndc_x = 0.0F;
        float rclick_ndc_y = 0.0F;
        int rwin_w = 0;
        int rwin_h = 0;
        const bool has_rclick = input_.ConsumeRightClick(
            rclick_px, rclick_py, rclick_ndc_x, rclick_ndc_y, rwin_w, rwin_h);
        const bool hud_rconsumed =
            has_rclick &&
            hud_.HandleRightClick(rclick_px, rclick_py, rwin_w, rwin_h,
                                  cur_worker, &world_, &storage_);

        RenderOverlayState overlay;
        HudContextState hud_ctx;
        hud_ctx.mouse_x = cur_px;
        hud_ctx.mouse_y = cur_py;
        hud_ctx.follow_worker = follow_worker_;
        hud_ctx.map_view = camera_.IsMapView();
        hud_ctx.workers = &workers_;
        hud_ctx.storage = &storage_;
        hud_ctx.power = &power_;

        if (!camera_.IsMapView()) {
            float ndc_x = 0.0F;
            float ndc_y = 0.0F;
            if (!cursor_over_hud && input_.CursorNdc(ndc_x, ndc_y)) {
                overlay.hovered_tile =
                    camera_.PickTile(world_, ndc_x, ndc_y, aspect);
                if (overlay.hovered_tile.valid) {
                    const Tile target = world_.GetTile(
                        overlay.hovered_tile.wrapped_x, overlay.hovered_tile.y);
                    const bool backwall_exposed = world_.CanMineBackwall(
                        overlay.hovered_tile.wrapped_x, overlay.hovered_tile.y);
                    overlay.hover_match = EvaluateToolMatch(
                        cur_worker.Items().ActiveItemId(),
                        target,
                        overlay.hovered_tile.hit_foreground,
                        backwall_exposed);
                    overlay.show_hover = true;

                    hud_ctx.has_world_hover = true;
                    if (!IsSolidOpaque(target.foreground) &&
                        target.midground != MidgroundType::kNone) {
                        char tbuf[64];
                        if (IsInteractiveStation(target.midground)) {
                            std::snprintf(tbuf, sizeof(tbuf), "%s LV.%d",
                                          MidgroundName(target.midground),
                                          world_.GetStationLevel(overlay.hovered_tile.wrapped_x,
                                                                 overlay.hovered_tile.y));
                            hud_ctx.world_hover_hint =
                                "LMB/RMB: OPEN CRAFTING  |  MINE WITH TOOL";
                        } else if (IsStorageContainer(target.midground)) {
                            std::snprintf(tbuf, sizeof(tbuf), "%s",
                                          MidgroundName(target.midground));
                            hud_ctx.world_hover_hint = "LMB/RMB: OPEN STORAGE (16 SLOTS)";
                        } else if (IsBed(target.midground)) {
                            std::snprintf(tbuf, sizeof(tbuf), "%s",
                                          MidgroundName(target.midground));
                            hud_ctx.world_hover_hint = "LMB/RMB: SLEEP IN BED (20X SPEED)";
                        } else {
                            std::snprintf(tbuf, sizeof(tbuf), "%s",
                                          MidgroundName(target.midground));
                            hud_ctx.world_hover_hint = "LMB: MINE/MOVE  |  RMB: USE/CANCEL";
                        }
                        hud_ctx.world_hover_title = tbuf;
                    } else if (IsFluid(target.foreground)) {
                        const int wl = static_cast<int>(world_.GetWaterLevel(
                            overlay.hovered_tile.wrapped_x, overlay.hovered_tile.y));
                        char wbuf[48];
                        std::snprintf(wbuf, sizeof(wbuf), "WATER (%d/8)", wl);
                        hud_ctx.world_hover_title = wbuf;
                        hud_ctx.world_hover_hint = "LMB EMPTY SPACE/SHORE TO MOVE";
                    } else if (IsSolidOpaque(target.foreground)) {
                        hud_ctx.world_hover_title = BlockName(target.foreground);
                        hud_ctx.world_hover_hint =
                            "LMB: QUEUE MINE  |  HOLD SPADE/PICK FOR SPEED";
                    } else if (target.backwall != BlockType::kAir) {
                        char bbuf[64];
                        std::snprintf(bbuf, sizeof(bbuf), "%s WALL",
                                      BlockName(target.backwall));
                        hud_ctx.world_hover_title = bbuf;
                        hud_ctx.world_hover_hint =
                            backwall_exposed
                                ? "LMB: PLACE BLOCK OR MINE BACKWALL"
                                : "LMB: PLACE BLOCK OR MOVE  |  NEEDS 2 OPEN SIDES";
                    } else {
                        const ItemInfo& held = GetItemInfo(cur_worker.Items().ActiveItemId());
                        hud_ctx.world_hover_title = "OPEN SKY";
                        hud_ctx.world_hover_hint =
                            (held.place_block != BlockType::kAir)
                                ? "LMB: PLACE BLOCK (NEEDS ADJACENT WALL)"
                                : "LMB: MOVE HERE  |  RMB: QUICK USE";
                    }
                }
            }

            if (has_click && !hud_consumed) {
                const PickResult click_pick =
                    camera_.PickTile(world_, click_ndc_x, click_ndc_y, aspect);
                if (click_pick.valid) {
                    const Tile clicked_tile =
                        world_.GetTile(click_pick.wrapped_x, click_pick.y);
                    const ItemId active_item = cur_worker.Items().ActiveItemId();
                    const ItemInfo& active_info = GetItemInfo(active_item);
                    const bool holding_placeable =
                        (active_info.place_block != BlockType::kAir ||
                         active_info.place_midground != MidgroundType::kNone);
                    const bool is_mining_tool =
                        IsPickaxeTool(active_item) ||
                        active_item == ItemId::kFlintSpade ||
                        active_item == ItemId::kStoneSpade ||
                        active_item == ItemId::kTinSpade ||
                        active_item == ItemId::kFlintMachete ||
                        active_item == ItemId::kFlintAxe;

                    if (cur_worker.ContainsWorldPoint(
                            world_, click_pick.world_x, click_pick.world_y)) {
                        cur_worker.ClearQueue();
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               IsInteractiveStation(clicked_tile.midground) &&
                               !holding_placeable && !is_mining_tool) {
                        hud_.OpenStation(click_pick.wrapped_x,
                                         click_pick.y,
                                         clicked_tile.midground);
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               IsStorageContainer(clicked_tile.midground) &&
                               !holding_placeable && !is_mining_tool) {
                        hud_.OpenContainer(click_pick.wrapped_x,
                                           click_pick.y,
                                           clicked_tile.midground);
                    } else {
                        cur_worker.QueueOrToggleTile(world_,
                                                     click_pick.wrapped_x,
                                                     click_pick.y,
                                                     click_pick.hit_foreground);
                    }
                }
            } else if (has_rclick && !hud_rconsumed) {
                const PickResult rpick =
                    camera_.PickTile(world_, rclick_ndc_x, rclick_ndc_y, aspect);
                if (rpick.valid) {
                    const Tile clicked_tile =
                        world_.GetTile(rpick.wrapped_x, rpick.y);
                    if (cur_worker.ContainsWorldPoint(
                            world_, rpick.world_x, rpick.world_y)) {
                        hud_.ToggleProfile();
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               clicked_tile.midground == MidgroundType::kSteamGenerator &&
                               power_.AddGeneratorFuel(world_, rpick.wrapped_x, rpick.y,
                                                       cur_worker.Items().ActiveItemId())) {
                        cur_worker.Items().ConsumeActiveItem(1);
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               IsInteractiveStation(clicked_tile.midground)) {
                        hud_.OpenStation(rpick.wrapped_x, rpick.y,
                                         clicked_tile.midground);
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               IsStorageContainer(clicked_tile.midground)) {
                        hud_.OpenContainer(rpick.wrapped_x, rpick.y,
                                           clicked_tile.midground);
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               IsBed(clicked_tile.midground)) {
                        RestMode mode = RestMode::kSleepingWoodenBed;
                        if (clicked_tile.midground == MidgroundType::kSoftBed) {
                            mode = RestMode::kSleepingSoftBed;
                        } else if (clicked_tile.midground == MidgroundType::kGoldenBed) {
                            mode = RestMode::kSleepingGoldenBed;
                        }
                        cur_worker.QueueSleepAt(world_, rpick.wrapped_x, rpick.y, mode);
                    } else {
                        const ItemInfo& held = GetItemInfo(cur_worker.Items().ActiveItemId());
                        if (held.is_food) {
                            cur_worker.EatFirstAvailableFood();
                        } else {
                            cur_worker.QueueOrToggleTile(world_,
                                                         rpick.wrapped_x,
                                                         rpick.y,
                                                         rpick.hit_foreground);
                        }
                    }
                }
            }
        }

        SkyState sky =
            clock_.EvaluateSky(camera_.CenterX(), world_.Width());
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

        const float sim_dt = dt * (all_resting ? 20.0F : 1.0F);
        power_.Step(world_, sky, weather, sim_dt, cam_wx, cam_wy, 48);
        workers_.UpdateAll(world_, sim_dt, sky, weather, &power_);

        fluid_accumulator_ += dt * time_scale;
        int fluid_substeps = 0;
        while (fluid_accumulator_ >= 0.125F && fluid_substeps < 2) {
            fluid_accumulator_ -= 0.125F;
            const int fx_center = cam_wx;
            const int fy_center = cam_wy;
            StepFluidsRegion(world_,
                             fx_center - 36,
                             fx_center + 36,
                             std::max(1, fy_center - 28),
                             std::min(world_.Height() - 2, fy_center + 28),
                             surface_temp_c,
                             true,
                             fluid_step_parity_++);
            ++fluid_substeps;
        }
        if (fluid_accumulator_ > 0.35F) {
            fluid_accumulator_ = 0.0F;
        }

        const Worker& cur_ref = workers_.ActiveWorker();
        const int cur_tx = world_.WrapX(cur_ref.TileX());
        const int cur_ty = cur_ref.TileY();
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
        hud_ctx.ambient_temp_c = cam_temp_c;
        hud_ctx.weather = weather;
        renderer_.DrawFrame(world_,
                            camera_,
                            cur_ref,
                            sky,
                            overlay,
                            hud_,
                            clock_,
                            time_scale,
                            hud_ctx);
    }

    return 0;
}

void Game::CenterCameraOnWorker() noexcept {
    const Worker& cur = workers_.ActiveWorker();
    camera_.SetCenter(cur.PosX(), cur.PosY() + 1.0F);
}

void Game::UpdateWindowTitle() noexcept {
    const int total_minutes =
        static_cast<int>(clock_.TimeOfDay() * 24.0F * 60.0F) % (24 * 60);
    const int hours = total_minutes / 60;
    const int minutes = total_minutes % 60;
    const Worker& cur = workers_.ActiveWorker();
    const ItemInfo& active_info =
        GetItemInfo(cur.Items().ActiveItemId());

    std::ostringstream title;
    title << "Blockheads | " << cur.Appearance().name
          << " [" << (cur.Items().ActivePrimary() + 1)
          << "] " << active_info.name
          << " | " << StatusText(cur.Survival())
          << " | Day " << clock_.DayNumber() << " "
          << std::setw(2) << std::setfill('0') << hours << ':'
          << std::setw(2) << std::setfill('0') << minutes
          << " | Queue: " << cur.Queue().size();
    const std::string title_str = title.str();
    if (title_str != last_window_title_) {
        last_window_title_ = title_str;
        renderer_.SetWindowTitle(last_window_title_.c_str());
    }
}

}  // namespace blockheads
