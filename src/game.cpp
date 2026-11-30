#include "game.hpp"

#include "climate.hpp"
#include "fluids.hpp"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace blockheads {

namespace {

constexpr int kExplorationRevealRadius = 24;

bool TryPlantHeldItem(EcosystemManager& eco,
                      const World& world,
                      int x,
                      int y,
                      ItemId item) {
    switch (item) {
        case ItemId::kPineCone:
            return eco.PlantTree(world, x, y, TreeSpecies::kPine);
        case ItemId::kApple:
            return eco.PlantTree(world, x, y, TreeSpecies::kApple);
        case ItemId::kCherry:
            return eco.PlantTree(world, x, y, TreeSpecies::kCherry);
        case ItemId::kMapleSeed:
            return eco.PlantTree(world, x, y, TreeSpecies::kMaple);
        case ItemId::kLime:
            return eco.PlantTree(world, x, y, TreeSpecies::kLime);
        case ItemId::kOrange:
            return eco.PlantTree(world, x, y, TreeSpecies::kOrange);
        case ItemId::kMango:
            return eco.PlantTree(world, x, y, TreeSpecies::kMango);
        case ItemId::kCoffeeCherry:
            return eco.PlantTree(world, x, y, TreeSpecies::kCoffee);
        case ItemId::kCoconut:
            return eco.PlantTree(world, x, y, TreeSpecies::kCoconut);
        case ItemId::kFlax:
            return eco.PlantCrop(world, x, y, CropSpecies::kFlax);
        case ItemId::kCarrot:
            return eco.PlantCrop(world, x, y, CropSpecies::kCarrot);
        case ItemId::kChilli:
            return eco.PlantCrop(world, x, y, CropSpecies::kChilli);
        case ItemId::kSunflower:
            return eco.PlantCrop(world, x, y, CropSpecies::kSunflower);
        case ItemId::kKelp:
            return eco.PlantCrop(world, x, y, CropSpecies::kKelp);
        case ItemId::kTomato:
            return eco.PlantCrop(world, x, y, CropSpecies::kTomato);
        case ItemId::kPricklyPear:
            return eco.PlantCrop(world, x, y, CropSpecies::kCactus);
        case ItemId::kWheat:
            return eco.PlantCrop(world, x, y, CropSpecies::kWheat);
        case ItemId::kCorn:
            return eco.PlantCrop(world, x, y, CropSpecies::kCorn);
        case ItemId::kTulipBulb:
            return eco.PlantTulip(world, x, y, {TulipColor::kRed, TulipColor::kRed, false}, false);
        case ItemId::kTulipSeed:
            return eco.PlantTulip(world, x, y, {TulipColor::kBlue, TulipColor::kBlue, false}, true);
        default:
            return false;
    }
}

float AttackDamageForTool(ItemId item) noexcept {
    switch (item) {
        case ItemId::kTitaniumSword:
            return 28.0F;
        case ItemId::kIronSword:
            return 20.0F;
        case ItemId::kBronzeSword:
        case ItemId::kCopperBow:
            return 15.0F;
        case ItemId::kFlintMachete:
        case ItemId::kFlintAxe:
            return 10.0F;
        default:
            return 6.0F;
    }
}

}  // namespace

int Game::Run() {
    WorldConfig init_cfg{};
    ApplyRulesToWorldConfig(rules_, init_cfg);
    world_.Initialize(init_cfg);

    const SpawnLocation spawn = world_.FindDrySpawn();
    portal_ = world_.PlaceSpawnPortal(spawn);
    workers_.SpawnInitial(world_, spawn, portal_, &rules_);
    storage_.SetPortalChestAllowed(rules_.allow_portal_chests);
    ecosystem_.PopulateInitial(world_, spawn, rules_);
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
    hud_.ShowToast("WELCOME! PRESS H OR ? FOR CONTROLS", 3.5F);
    UpdateWindowTitle();

    double last_time = glfwGetTime();
    while (!renderer_.ShouldClose()) {
        renderer_.PollEvents();

        const double now = glfwGetTime();
        const float dt = std::clamp(static_cast<float>(now - last_time), 0.0F, 0.1F);
        last_time = now;
        hud_.Update(dt);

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
                                active_worker, &workers_, camera_mode_);

        input_.Update(camera_, dt, cursor_over_hud);
        if (input_.DidManualPan()) {
            follow_worker_ = false;
        }

        if (input_.ConsumeEscapeRequest()) {
            if (!hud_.CloseTopPanel()) {
                if (camera_.IsMapView()) {
                    camera_.SetVisibleHeight(kDefaultVisibleHeight);
                } else {
                    hud_.TogglePauseMenu();
                }
            }
        }
        if (input_.ConsumeCameraModeToggle()) {
            camera_mode_ = !camera_mode_;
        }

        auto do_save = [&]() {
            GameSaveState gs{world_, clock_, rules_, portal_, workers_,
                             storage_, power_, ecosystem_, economy_};
            if (SaveSnapshotToFile(save_path_, gs)) {
                hud_.ShowToast("WORLD SAVED TO " + save_path_);
            } else {
                hud_.ShowToast("FAILED TO SAVE WORLD");
            }
        };
        auto do_load = [&]() {
            GameSaveState gs{world_, clock_, rules_, portal_, workers_,
                             storage_, power_, ecosystem_, economy_};
            if (LoadSnapshotFromFile(save_path_, gs)) {
                CenterCameraOnWorker();
                hud_.ShowToast("WORLD LOADED FROM " + save_path_);
            } else {
                hud_.ShowToast("NO SAVE FILE FOUND AT " + save_path_);
            }
        };

        if (input_.ConsumeSaveRequest()) {
            do_save();
        }
        if (input_.ConsumeLoadRequest()) {
            do_load();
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
        if (input_.ConsumeDayNightToggle() && rules_.day_night_cycle) {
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
            if (!rules_.allow_meditation) {
                hud_.ShowToast("MEDITATION DISABLED IN EXPERT MODE");
            } else {
                active_worker.StartMeditate(&rules_);
            }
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
        if (rules_.day_night_cycle) {
            clock_.Advance(dt, time_scale);
        }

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
        HudActionResult hud_action{};
        const bool hud_consumed =
            !camera_mode_ && has_click &&
            hud_.HandleClick(click_px, click_py, win_w, win_h, world_,
                             workers_.ActiveWorker(), &toggle_follow_from_hud,
                             &workers_, &storage_, &economy_, &rules_,
                             &hud_action);
        if (toggle_follow_from_hud) {
            follow_worker_ = !follow_worker_;
        }
        if (hud_action.toggle_camera_mode) {
            camera_mode_ = !camera_mode_;
        }
        if (hud_action.toggle_audio_mute) {
            audio_.SetMuted(!audio_.IsMuted());
        }
        if (hud_action.request_save) {
            do_save();
        }
        if (hud_action.request_load) {
            do_load();
        }
        if (hud_action.apply_preset_normal) {
            rules_ = GameRules::Normal();
            storage_.SetPortalChestAllowed(rules_.allow_portal_chests);
            hud_.ShowToast("SWITCHED TO NORMAL MODE");
        } else if (hud_action.apply_preset_expert) {
            rules_ = GameRules::Expert();
            storage_.SetPortalChestAllowed(rules_.allow_portal_chests);
            hud_.ShowToast("SWITCHED TO EXPERT MODE");
        } else if (hud_action.apply_preset_free_trade) {
            rules_ = GameRules::CustomFreeTrade();
            storage_.SetPortalChestAllowed(rules_.allow_portal_chests);
            hud_.ShowToast("SWITCHED TO FREE TRADE CUSTOM MODE");
        }
        if (hud_action.toggle_inf_health) {
            rules_.infinite_health = !rules_.infinite_health;
        }
        if (hud_action.request_exit) {
            input_.RequestCloseWindow();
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
            !camera_mode_ && has_rclick &&
            hud_.HandleRightClick(rclick_px, rclick_py, rwin_w, rwin_h,
                                  cur_worker, &world_, &storage_);

        RenderOverlayState overlay;
        HudContextState hud_ctx;
        hud_ctx.mouse_x = cur_px;
        hud_ctx.mouse_y = cur_py;
        hud_ctx.follow_worker = follow_worker_;
        hud_ctx.map_view = camera_.IsMapView();
        hud_ctx.camera_mode = camera_mode_;
        hud_ctx.audio_muted = audio_.IsMuted();
        hud_ctx.workers = &workers_;
        hud_ctx.storage = &storage_;
        hud_ctx.power = &power_;
        hud_ctx.ecosystem = &ecosystem_;
        hud_ctx.economy = &economy_;
        hud_ctx.rules = &rules_;

        if (!camera_.IsMapView()) {
            float ndc_x = 0.0F;
            float ndc_y = 0.0F;
            if (!cursor_over_hud && input_.CursorNdc(ndc_x, ndc_y)) {
                overlay.hovered_tile =
                    camera_.PickTile(world_, ndc_x, ndc_y, aspect);
                if (overlay.hovered_tile.valid) {
                    const int hov_cid = ecosystem_.FindCreatureNear(
                        world_, overlay.hovered_tile.world_x,
                        overlay.hovered_tile.world_y, 1.35F);
                    if (hov_cid > 0) {
                        if (const CreatureInstance* cr = ecosystem_.GetCreature(hov_cid)) {
                            char cbuf[64];
                            std::snprintf(cbuf, sizeof(cbuf), "%s (%s)",
                                          CreatureName(cr->type),
                                          cr->tamed ? "TAMED" : "WILD");
                            hud_ctx.hovered_entity_title = cbuf;
                            char hbuf[64];
                            std::snprintf(hbuf, sizeof(hbuf),
                                          "LMB: ATTACK  |  RMB: FEED/TAME (%s)",
                                          GetItemInfo(TameFoodFor(cr->type)).short_name);
                            hud_ctx.hovered_entity_hint = hbuf;
                        }
                    }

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
                        if (target.midground == MidgroundType::kTradePortal) {
                            std::snprintf(tbuf, sizeof(tbuf), "TRADE PORTAL LV.%d",
                                          economy_.TradePortalLevel());
                            hud_ctx.world_hover_hint = "LMB/RMB: OPEN BUY / SELL / JOBS";
                        } else if (IsInteractiveStation(target.midground)) {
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
                        hud_ctx.world_hover_hint = "LMB SHORE/EMPTY SPACE TO MOVE";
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
                                : "LMB: MOVE HERE  |  RMB: QUICK USE / PLANT";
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

                    const int hit_cid = ecosystem_.FindCreatureNear(
                        world_, click_pick.world_x, click_pick.world_y, 1.35F);

                    if (cur_worker.ContainsWorldPoint(
                            world_, click_pick.world_x, click_pick.world_y)) {
                        cur_worker.ClearQueue();
                    } else if (hit_cid > 0 && !holding_placeable) {
                        if (ecosystem_.AttackCreature(
                                hit_cid, AttackDamageForTool(active_item),
                                cur_worker.Items())) {
                            hud_.ShowToast("CREATURE DEFEATED - DROPS COLLECTED!");
                        }
                        audio_.Trigger(SoundEvent::kMineHit, 0);
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               clicked_tile.midground == MidgroundType::kTradePortal &&
                               !holding_placeable && !is_mining_tool) {
                        if (economy_.CanAccessTradePortal(
                                world_.GetStationLevel(portal_.x, portal_.y), rules_)) {
                            hud_.OpenTradePortal(click_pick.wrapped_x, click_pick.y);
                        } else {
                            hud_.ShowToast("EXPERT MODE: UPGRADE PORTAL TO LV.6 FIRST");
                        }
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               IsInteractiveStation(clicked_tile.midground) &&
                               !holding_placeable && !is_mining_tool) {
                        hud_.OpenStation(click_pick.wrapped_x,
                                         click_pick.y,
                                         clicked_tile.midground);
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               IsStorageContainer(clicked_tile.midground) &&
                               !holding_placeable && !is_mining_tool) {
                        if (clicked_tile.midground == MidgroundType::kPortalChest &&
                            !rules_.allow_portal_chests) {
                            hud_.ShowToast("PORTAL CHEST DISABLED BY WORLD RULES");
                        } else {
                            hud_.OpenContainer(click_pick.wrapped_x,
                                               click_pick.y,
                                               clicked_tile.midground);
                        }
                    } else if (ecosystem_.HarvestAt(
                                   world_, click_pick.wrapped_x, click_pick.y,
                                   cur_worker.Items())) {
                        audio_.Trigger(SoundEvent::kChopWood, 0);
                        hud_.ShowToast("HARVESTED PLANT!");
                    } else {
                        if (cur_worker.QueueOrToggleTile(
                                world_, click_pick.wrapped_x, click_pick.y,
                                click_pick.hit_foreground)) {
                            audio_.Trigger(holding_placeable
                                               ? SoundEvent::kPlaceBlock
                                               : SoundEvent::kMineHit,
                                           click_pick.wrapped_x);
                        }
                    }
                }
            } else if (has_rclick && !hud_rconsumed) {
                const PickResult rpick =
                    camera_.PickTile(world_, rclick_ndc_x, rclick_ndc_y, aspect);
                if (rpick.valid) {
                    const Tile clicked_tile =
                        world_.GetTile(rpick.wrapped_x, rpick.y);
                    const ItemId held_id = cur_worker.Items().ActiveItemId();
                    const int hit_cid = ecosystem_.FindCreatureNear(
                        world_, rpick.world_x, rpick.world_y, 1.35F);

                    if (cur_worker.ContainsWorldPoint(
                            world_, rpick.world_x, rpick.world_y)) {
                        hud_.ToggleProfile();
                    } else if (hit_cid > 0) {
                        if (held_id == ItemId::kRazor &&
                            ecosystem_.ShaveYak(hit_cid, cur_worker.Items())) {
                            hud_.ShowToast("SHAVED YAK FOR WOOL & MILK!");
                            audio_.Trigger(SoundEvent::kCreatureTame, 0);
                        } else if (held_id == ItemId::kTinBucket &&
                                   ecosystem_.ScoopAquaticCreature(hit_cid,
                                                                   cur_worker.Items())) {
                            hud_.ShowToast("SCOOPED AQUATIC CREATURE!");
                            audio_.Trigger(SoundEvent::kWaterSplash, 0);
                        } else if (ecosystem_.FeedCreature(hit_cid, held_id,
                                                           cur_worker.Items())) {
                            hud_.ShowToast("FED CREATURE!");
                            audio_.Trigger(SoundEvent::kCreatureTame, 0);
                        }
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               clicked_tile.midground == MidgroundType::kTradePortal) {
                        if (economy_.CanAccessTradePortal(
                                world_.GetStationLevel(portal_.x, portal_.y), rules_)) {
                            hud_.OpenTradePortal(rpick.wrapped_x, rpick.y);
                        } else {
                            hud_.ShowToast("EXPERT MODE: UPGRADE PORTAL TO LV.6 FIRST");
                        }
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               clicked_tile.midground == MidgroundType::kSteamGenerator &&
                               power_.AddGeneratorFuel(world_, rpick.wrapped_x, rpick.y,
                                                       held_id)) {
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
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               TryPlantHeldItem(ecosystem_, world_, rpick.wrapped_x,
                                                rpick.y, held_id)) {
                        cur_worker.Items().ConsumeActiveItem(1);
                        hud_.ShowToast("PLANTED SEED/SAPLING!");
                        audio_.Trigger(SoundEvent::kPlaceBlock, 0);
                    } else {
                        const ItemInfo& held = GetItemInfo(held_id);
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
        workers_.UpdateAll(world_, sim_dt, sky, weather, &power_, &rules_);
        ecosystem_.Step(world_, sky, sim_dt, rules_);
        economy_.MarkDiscoveredFromInventory(workers_.ActiveWorker().Items());
        economy_.DepositInventoryCoins(workers_.ActiveWorker().Items());

        bool any_dying = false;
        for (const Worker& w : workers_.All()) {
            if (w.Survival().life_state == LifeState::kDying) {
                any_dying = true;
                break;
            }
        }
        const bool is_underground =
            workers_.ActiveWorker().TileY() < world_.SurfaceHeightAt(cam_wx) - 4;
        audio_.Update(dt, is_underground, any_dying);
        audio_playback_.PlayQueued(audio_);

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
    title << "Blockheads [" << GameModeName(rules_.mode) << "] | "
          << cur.Appearance().name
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
