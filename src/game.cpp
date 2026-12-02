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

bool TryCanPlantItem(ItemId item) noexcept {
    switch (item) {
        case ItemId::kPineCone:
        case ItemId::kApple:
        case ItemId::kCherry:
        case ItemId::kMapleSeed:
        case ItemId::kLime:
        case ItemId::kOrange:
        case ItemId::kMango:
        case ItemId::kCoffeeCherry:
        case ItemId::kCoconut:
        case ItemId::kFlax:
        case ItemId::kCarrot:
        case ItemId::kChilli:
        case ItemId::kSunflower:
        case ItemId::kKelp:
        case ItemId::kTomato:
        case ItemId::kPricklyPear:
        case ItemId::kWheat:
        case ItemId::kCorn:
        case ItemId::kTulipBulb:
        case ItemId::kTulipSeed:
            return true;
        default:
            return false;
    }
}

}  // namespace

void Game::InitializeFreshWorld() {
    WorldConfig init_cfg{};
    ApplyRulesToWorldConfig(rules_, init_cfg);
    world_.Initialize(init_cfg);

    const SpawnLocation spawn = world_.FindDrySpawn();
    portal_ = world_.PlaceSpawnPortal(spawn);
    workers_.SpawnInitial(world_, spawn, portal_, &rules_);
    workers_.At(0).SetOwnerPlayerId(1U);
    if (!player_name_.empty()) {
        WorkerAppearance app = workers_.At(0).Appearance();
        app.name = player_name_;
        workers_.At(0).SetAppearance(app);
    }
    storage_.SetPortalChestAllowed(rules_.allow_portal_chests);
    ecosystem_.Clear();
    ecosystem_.PopulateInitial(world_, spawn, rules_);
    world_.RevealAround(spawn.x, spawn.y, kExplorationRevealRadius);
    last_reveal_x_ = spawn.x;
    last_reveal_y_ = spawn.y;

    camera_.Configure(world_.Width(), world_.Height());
    camera_.SetVisibleHeight(kDefaultVisibleHeight);
    CenterCameraOnWorker();
}

int Game::Run(const GameLaunchOptions& options) {
    if (!options.save_path.empty()) {
        save_path_ = options.save_path;
    }
    if (!options.player_name.empty()) {
        player_name_ = options.player_name;
    }
    if (options.lan_port != 0U) {
        lan_port_ = options.lan_port;
    }

    InitializeFreshWorld();

    std::cout << "Starting Blockheads...\n";
    if (!renderer_.Initialize()) {
        return 1;
    }
    input_.Attach(renderer_.Window());
    hud_.ShowToast("WELCOME! PRESS H OR ? FOR CONTROLS", 3.5F);

    if (options.host_lan) {
        if (net_server_.Start(lan_port_, player_name_ + "'s LAN", true)) {
            hud_.ShowToast("HOSTING LAN UDP ON PORT " +
                           std::to_string(net_server_.BoundPort()));
        } else {
            hud_.ShowToast("FAILED TO BIND UDP PORT " + std::to_string(lan_port_));
        }
    } else if (!options.connect_addr.empty()) {
        lan_direct_ip_ = options.connect_addr;
        NetAddress addr{};
        if (NetAddress::Parse(lan_direct_ip_, lan_port_, addr)) {
            if (net_client_.Connect(addr, player_name_, 0, glfwGetTime())) {
                hud_.ShowToast("CONNECTING TO " + addr.ToString() + "...");
            }
        } else {
            hud_.ShowToast("INVALID SERVER ADDRESS: " + lan_direct_ip_);
        }
    }

    UpdateWindowTitle();

    double last_time = glfwGetTime();
    while (!renderer_.ShouldClose()) {
        renderer_.PollEvents();

        const double now = glfwGetTime();
        const float dt = std::clamp(static_cast<float>(now - last_time), 0.0F, 0.1F);
        last_time = now;
        hud_.Update(dt);

        const bool is_net_client =
            (net_client_.ConnectionState() != NetClient::State::kDisconnected);
        const std::uint32_t local_player_id =
            (is_net_client && net_client_.LocalPlayerId() != 0U)
                ? net_client_.LocalPlayerId()
                : 1U;
        workers_.EnsureActiveOwnedBy(local_player_id);

        SimStateRefs sim{world_, clock_, rules_, portal_, workers_,
                         storage_, power_, ecosystem_, economy_};

        auto dispatch_cmd = [&](const PlayerCommand& cmd) {
            if (is_net_client) {
                net_client_.SendCommand(cmd, now);
                return true;
            }
            std::string toast;
            const bool ok = ApplyPlayerCommand(sim, local_player_id, cmd, &toast);
            if (!toast.empty()) {
                hud_.ShowToast(toast);
            }
            return ok;
        };

        input_.SetTextCaptureEnabled(hud_.IsLanIpEditing());
        bool ip_enter_submit = false;
        if (hud_.IsLanIpEditing()) {
            std::string chars;
            bool bs = false;
            bool enter = false;
            if (input_.ConsumeTypedText(chars, bs, enter)) {
                for (char ch : chars) {
                    if (lan_direct_ip_.size() < 24U &&
                        ((ch >= '0' && ch <= '9') || ch == '.' || ch == ':' ||
                         (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'))) {
                        lan_direct_ip_.push_back(ch);
                    }
                }
                if (bs && !lan_direct_ip_.empty()) {
                    lan_direct_ip_.pop_back();
                }
                ip_enter_submit = enter;
            }
        }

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
                                active_worker, &workers_, camera_mode_,
                                local_player_id);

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
            if (is_net_client) {
                hud_.ShowToast("ONLY HOST CAN SAVE WORLD");
                return;
            }
            GameSaveState gs{world_, clock_, rules_, portal_, workers_,
                             storage_, power_, ecosystem_, economy_};
            if (SaveSnapshotToFile(save_path_, gs)) {
                hud_.ShowToast("WORLD SAVED TO " + save_path_);
            } else {
                hud_.ShowToast("FAILED TO SAVE WORLD");
            }
        };
        auto do_load = [&]() {
            if (is_net_client) {
                hud_.ShowToast("DISCONNECT FROM LAN FIRST TO LOAD");
                return;
            }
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

        const int active_idx = workers_.ActiveIndex();

        int hotbar_slot = 0;
        if (input_.ConsumeHotbarSlot(hotbar_slot)) {
            PlayerCommand cmd;
            cmd.type = PlayerCommandType::kSelectSlot;
            cmd.worker_index = active_idx;
            cmd.arg0 = hotbar_slot;
            cmd.arg1 = -1;
            dispatch_cmd(cmd);
        }
        if (input_.ConsumeBasketSubCycle()) {
            const int active_p = active_worker.Items().ActivePrimary();
            PlayerCommand cmd;
            cmd.type = PlayerCommandType::kSelectSlot;
            cmd.worker_index = active_idx;
            if (active_worker.Items().Slot(active_p).item.id == ItemId::kBasket) {
                int next_sub = active_worker.Items().ActiveSubSlot() + 1;
                if (next_sub >= kBasketSubSlotCount) {
                    cmd.arg0 = active_p;
                    cmd.arg1 = -1;
                } else {
                    cmd.arg0 = active_p;
                    cmd.arg1 = next_sub;
                }
                dispatch_cmd(cmd);
            } else {
                for (int i = 0; i < kPrimarySlotCount; ++i) {
                    if (active_worker.Items().Slot(i).item.id == ItemId::kBasket) {
                        cmd.arg0 = i;
                        cmd.arg1 = 0;
                        dispatch_cmd(cmd);
                        break;
                    }
                }
            }
        }
        const int paint_delta = input_.ConsumePaintCycleDelta();
        if (paint_delta != 0) {
            PlayerCommand cmd;
            cmd.type = PlayerCommandType::kCyclePaint;
            cmd.worker_index = active_idx;
            cmd.arg0 = paint_delta;
            dispatch_cmd(cmd);
        }
        if (input_.ConsumeNextWorkerRequest()) {
            if (workers_.SelectNextOwned(local_player_id)) {
                follow_worker_ = true;
                CenterCameraOnWorker();
            }
        }
        if (input_.ConsumeClearQueue()) {
            PlayerCommand cmd;
            cmd.type = PlayerCommandType::kClearQueue;
            cmd.worker_index = active_idx;
            dispatch_cmd(cmd);
        }
        if (input_.ConsumeFollowToggle()) {
            follow_worker_ = !follow_worker_;
        }
        if (input_.ConsumeDayNightToggle() && rules_.day_night_cycle && !is_net_client) {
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
            PlayerCommand cmd;
            cmd.type = PlayerCommandType::kEatFood;
            cmd.worker_index = active_idx;
            dispatch_cmd(cmd);
        }
        if (input_.ConsumeMeditateRequest()) {
            PlayerCommand cmd;
            cmd.type = PlayerCommandType::kMeditate;
            cmd.worker_index = active_idx;
            dispatch_cmd(cmd);
        }
        if (input_.ConsumeSleepToggle()) {
            PlayerCommand cmd;
            cmd.type = PlayerCommandType::kSleepToggle;
            cmd.worker_index = active_idx;
            dispatch_cmd(cmd);
        }
        if (input_.ConsumeRecenterRequest()) {
            camera_.SetVisibleHeight(kDefaultVisibleHeight);
            follow_worker_ = true;
            CenterCameraOnWorker();
        }

        const bool all_resting = workers_.AllRestingOrMeditating();
        const float local_time_scale =
            all_resting ? 20.0F : (input_.IsTimeFastForwardHeld() ? 120.0F : 1.0F);
        const float time_scale = is_net_client ? net_time_scale_ : local_time_scale;
        if (!is_net_client && rules_.day_night_cycle) {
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
        std::vector<PlayerCommand> hud_cmds;
        const bool hud_consumed =
            !camera_mode_ && has_click &&
            hud_.HandleClick(click_px, click_py, win_w, win_h, world_,
                             workers_.ActiveWorker(), &toggle_follow_from_hud,
                             &workers_, &storage_, &economy_, &rules_,
                             &hud_action, local_player_id,
                             is_net_client ? &hud_cmds : nullptr);
        for (const PlayerCommand& hc : hud_cmds) {
            dispatch_cmd(hc);
        }
        if (ip_enter_submit) {
            hud_action.lan_connect_direct = true;
        }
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
        if (!is_net_client) {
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
        }
        if (hud_action.request_exit) {
            input_.RequestCloseWindow();
        }

        // LAN UI actions
        if (hud_action.lan_host_toggle) {
            if (is_net_client) {
                hud_.ShowToast("DISCONNECT FIRST BEFORE HOSTING");
            } else if (net_server_.IsRunning()) {
                net_server_.Stop(&sim);
                hud_.ShowToast("STOPPED LAN HOSTING");
            } else if (net_server_.Start(lan_port_, player_name_ + "'s LAN", true)) {
                hud_.ShowToast("HOSTING LAN UDP ON PORT " +
                               std::to_string(net_server_.BoundPort()));
            } else {
                hud_.ShowToast("FAILED TO START LAN HOST");
            }
        }
        if (hud_action.lan_scan && !is_net_client) {
            if (net_client_.StartDiscovery(lan_port_)) {
                hud_.ShowToast("SCANNING LAN FOR SERVERS...");
            }
        }
        auto connect_to_addr = [&](const NetAddress& addr) {
            if (net_server_.IsRunning()) {
                net_server_.Stop(&sim);
            }
            if (net_client_.Connect(addr, player_name_, 0, now)) {
                hud_.CloseLanMenu();
                hud_.ShowToast("CONNECTING TO " + addr.ToString() + "...");
            } else {
                hud_.ShowToast("FAILED TO CONNECT TO " + addr.ToString());
            }
        };
        if (hud_action.lan_connect_direct) {
            NetAddress addr{};
            if (NetAddress::Parse(lan_direct_ip_, lan_port_, addr)) {
                connect_to_addr(addr);
            } else {
                hud_.ShowToast("INVALID IP:PORT (E.G. 192.168.1.5:17777)");
            }
        }
        if (hud_action.lan_join_server_index >= 0) {
            const auto& servers = net_client_.DiscoveredServers();
            if (hud_action.lan_join_server_index < static_cast<int>(servers.size())) {
                const LanServerInfo& s =
                    servers[static_cast<std::size_t>(hud_action.lan_join_server_index)];
                connect_to_addr(s.address);
            }
        }
        if (hud_action.lan_disconnect && is_net_client) {
            net_client_.Disconnect(now);
            InitializeFreshWorld();
            hud_.CloseLanMenu();
            hud_.ShowToast("RETURNED TO SINGLEPLAYER");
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
        std::vector<PlayerCommand> hud_rcmds;
        const bool hud_rconsumed =
            !camera_mode_ && has_rclick &&
            hud_.HandleRightClick(rclick_px, rclick_py, rwin_w, rwin_h,
                                  cur_worker, &world_, &storage_, &workers_,
                                  is_net_client ? &hud_rcmds : nullptr);
        for (const PlayerCommand& hc : hud_rcmds) {
            dispatch_cmd(hc);
        }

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
        hud_ctx.local_player_id = local_player_id;
        hud_ctx.lan_hosting = net_server_.IsRunning();
        hud_ctx.lan_connected = net_client_.IsConnected();
        hud_ctx.lan_connecting = net_client_.IsConnecting();
        hud_ctx.lan_port = net_server_.IsRunning() ? net_server_.BoundPort() : lan_port_;
        hud_ctx.lan_rtt_ms = static_cast<int>(std::round(net_client_.RttMs()));
        hud_ctx.lan_direct_ip = lan_direct_ip_;
        hud_ctx.lan_servers = &net_client_.DiscoveredServers();
        if (net_server_.IsRunning()) {
            hud_ctx.lan_player_count = net_server_.TotalPlayerCount();
        } else if (net_client_.IsConnected()) {
            hud_ctx.lan_player_count = std::max(1, workers_.Count());
        }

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

            const int cur_widx = workers_.ActiveIndex();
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
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kClearQueue;
                        cmd.worker_index = cur_widx;
                        dispatch_cmd(cmd);
                    } else if (hit_cid > 0 && !holding_placeable) {
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kAttackCreature;
                        cmd.worker_index = cur_widx;
                        cmd.arg0 = hit_cid;
                        dispatch_cmd(cmd);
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
                    } else {
                        PlayerCommand harvest_cmd;
                        harvest_cmd.type = PlayerCommandType::kHarvest;
                        harvest_cmd.worker_index = cur_widx;
                        harvest_cmd.x = click_pick.wrapped_x;
                        harvest_cmd.y = click_pick.y;
                        const bool has_harvestable =
                            is_net_client
                                ? (ecosystem_.Trees().size() + ecosystem_.Crops().size() +
                                       ecosystem_.Tulips().size() > 0U &&
                                   clicked_tile.foreground == BlockType::kAir &&
                                   clicked_tile.midground == MidgroundType::kNone)
                                : false;
                        bool harvested = false;
                        if (!is_net_client) {
                            harvested = dispatch_cmd(harvest_cmd);
                            if (harvested) {
                                audio_.Trigger(SoundEvent::kChopWood, 0);
                            }
                        } else if (has_harvestable) {
                            for (const auto& tr : ecosystem_.Trees()) {
                                if (tr.alive && tr.x == click_pick.wrapped_x &&
                                    tr.y <= click_pick.y && tr.y + 3 >= click_pick.y) {
                                    harvested = true;
                                    break;
                                }
                            }
                            if (!harvested) {
                                for (const auto& cr : ecosystem_.Crops()) {
                                    if (cr.alive && cr.mature &&
                                        cr.x == click_pick.wrapped_x && cr.y == click_pick.y) {
                                        harvested = true;
                                        break;
                                    }
                                }
                            }
                            if (!harvested) {
                                for (const auto& tl : ecosystem_.Tulips()) {
                                    if (tl.alive && tl.mature &&
                                        tl.x == click_pick.wrapped_x && tl.y == click_pick.y) {
                                        harvested = true;
                                        break;
                                    }
                                }
                            }
                            if (harvested) {
                                dispatch_cmd(harvest_cmd);
                                audio_.Trigger(SoundEvent::kChopWood, 0);
                            }
                        }
                        if (!harvested) {
                            PlayerCommand cmd;
                            cmd.type = PlayerCommandType::kQueueTile;
                            cmd.worker_index = cur_widx;
                            cmd.x = click_pick.wrapped_x;
                            cmd.y = click_pick.y;
                            cmd.flag = click_pick.hit_foreground;
                            if (dispatch_cmd(cmd)) {
                                audio_.Trigger(holding_placeable
                                                   ? SoundEvent::kPlaceBlock
                                                   : SoundEvent::kMineHit,
                                               click_pick.wrapped_x);
                            }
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
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kInteractCreature;
                        cmd.worker_index = cur_widx;
                        cmd.arg0 = hit_cid;
                        if (held_id == ItemId::kRazor) {
                            cmd.arg1 = 1;
                        } else if (held_id == ItemId::kTinBucket) {
                            cmd.arg1 = 2;
                        } else {
                            cmd.arg1 = 0;
                        }
                        if (dispatch_cmd(cmd)) {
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
                               (held_id == ItemId::kStick || held_id == ItemId::kWood ||
                                held_id == ItemId::kCharcoal || held_id == ItemId::kOil)) {
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kRefuelGenerator;
                        cmd.worker_index = cur_widx;
                        cmd.x = rpick.wrapped_x;
                        cmd.y = rpick.y;
                        dispatch_cmd(cmd);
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
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kQueueSleepAt;
                        cmd.worker_index = cur_widx;
                        cmd.x = rpick.wrapped_x;
                        cmd.y = rpick.y;
                        cmd.arg0 = static_cast<std::int32_t>(mode);
                        dispatch_cmd(cmd);
                    } else if (!IsSolidOpaque(clicked_tile.foreground) &&
                               TryCanPlantItem(held_id)) {
                        PlayerCommand cmd;
                        cmd.type = PlayerCommandType::kPlant;
                        cmd.worker_index = cur_widx;
                        cmd.x = rpick.wrapped_x;
                        cmd.y = rpick.y;
                        if (dispatch_cmd(cmd)) {
                            audio_.Trigger(SoundEvent::kPlaceBlock, 0);
                        }
                    } else {
                        const ItemInfo& held = GetItemInfo(held_id);
                        if (held.is_food) {
                            PlayerCommand cmd;
                            cmd.type = PlayerCommandType::kEatFood;
                            cmd.worker_index = cur_widx;
                            dispatch_cmd(cmd);
                        } else {
                            PlayerCommand cmd;
                            cmd.type = PlayerCommandType::kQueueTile;
                            cmd.worker_index = cur_widx;
                            cmd.x = rpick.wrapped_x;
                            cmd.y = rpick.y;
                            cmd.flag = rpick.hit_foreground;
                            dispatch_cmd(cmd);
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

        if (is_net_client) {
            if (fb_width > 0 && fb_height > 0 && net_client_.IsConnected()) {
                const VisibleChunkRange visible = camera_.ComputeVisibleChunks(aspect);
                net_client_.RequestVisibleChunks(
                    world_, visible.min_cx, visible.max_cx,
                    visible.min_cy, visible.max_cy, now);
            }
            std::vector<std::string> net_toasts;
            net_client_.PollAndSync(sim, now, net_time_scale_, &net_toasts);
            for (const std::string& t : net_toasts) {
                hud_.ShowToast(t);
            }
            if (net_client_.ConnectionState() == NetClient::State::kDisconnected) {
                const std::string reason = net_client_.DisconnectReason();
                InitializeFreshWorld();
                if (!reason.empty()) {
                    hud_.ShowToast(reason);
                }
            }
        } else {
            const float sim_dt = dt * (all_resting ? 20.0F : 1.0F);
            power_.Step(world_, sky, weather, sim_dt, cam_wx, cam_wy, 48);
            workers_.UpdateAll(world_, sim_dt, sky, weather, &power_, &rules_);
            ecosystem_.Step(world_, sky, sim_dt, rules_);
            for (int wi = 0; wi < workers_.Count(); ++wi) {
                Worker& w = workers_.At(wi);
                economy_.MarkDiscoveredFromInventory(w.Items());
                economy_.DepositInventoryCoins(w.Items());
            }

            fluid_accumulator_ += dt * time_scale;
            int fluid_substeps = 0;
            while (fluid_accumulator_ >= 0.125F && fluid_substeps < 2) {
                fluid_accumulator_ -= 0.125F;
                StepFluidsRegion(world_,
                                 cam_wx - 36,
                                 cam_wx + 36,
                                 std::max(1, cam_wy - 28),
                                 std::min(world_.Height() - 2, cam_wy + 28),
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

            if (net_server_.IsRunning()) {
                for (const Worker& w : workers_.All()) {
                    world_.RevealAround(world_.WrapX(w.TileX()), w.TileY(),
                                        kExplorationRevealRadius);
                }
                std::vector<std::string> server_events;
                net_server_.PollAndProcess(sim, now, time_scale, &server_events);
                for (const std::string& ev : server_events) {
                    hud_.ShowToast(ev);
                }
            } else if (hud_.IsLanMenuOpen()) {
                net_client_.PollDiscovery(now);
            }
        }

        bool any_dying = false;
        for (const Worker& w : workers_.All()) {
            if (w.Survival().life_state == LifeState::kDying) {
                any_dying = true;
                break;
            }
        }
        const Worker& cur_ref = workers_.ActiveWorker();
        const bool is_underground =
            cur_ref.TileY() < world_.SurfaceHeightAt(cam_wx) - 4;
        audio_.Update(dt, is_underground, any_dying);
        audio_playback_.PlayQueued(audio_);

        if (follow_worker_) {
            CenterCameraOnWorker();
        }

        if (!is_net_client && fb_width > 0 && fb_height > 0) {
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

    if (net_client_.ConnectionState() != NetClient::State::kDisconnected) {
        net_client_.Disconnect(glfwGetTime());
    }
    if (net_server_.IsRunning()) {
        SimStateRefs sim{world_, clock_, rules_, portal_, workers_,
                         storage_, power_, ecosystem_, economy_};
        net_server_.Stop(&sim);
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
    title << "Blockheads [" << GameModeName(rules_.mode) << "]";
    if (net_server_.IsRunning()) {
        title << " [LAN HOST :" << net_server_.BoundPort() << " "
              << net_server_.TotalPlayerCount() << "P]";
    } else if (net_client_.IsConnected()) {
        title << " [LAN CLIENT " << static_cast<int>(std::round(net_client_.RttMs()))
              << "ms]";
    }
    title << " | " << cur.Appearance().name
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
