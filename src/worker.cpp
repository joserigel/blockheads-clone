#include "worker.hpp"

#include "electricity.hpp"
#include "lighting.hpp"
#include "paint.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace blockheads {

namespace {

constexpr float kWalkSpeedTilesPerSec = 4.8F;
constexpr float kClimbSpeedTilesPerSec = 2.6F;
constexpr float kPlaceDurationSec = 0.18F;
constexpr float kGearPulseDurationSec = 0.35F;

bool IsPickaxeItem(ItemId id) noexcept {
    return IsPickaxeTool(id);
}

bool IsSpadeItem(ItemId id) noexcept {
    return id == ItemId::kFlintSpade || id == ItemId::kStoneSpade ||
           id == ItemId::kTinSpade;
}

bool IsPickaxeTarget(BlockType type) noexcept {
    switch (type) {
        case BlockType::kStone:
        case BlockType::kLimestone:
        case BlockType::kMarble:
        case BlockType::kIce:
        case BlockType::kBasalt:
        case BlockType::kGlass:
        case BlockType::kReinforcedPlatform:
        case BlockType::kSandstone:
        case BlockType::kRedMarble:
        case BlockType::kGranite:
        case BlockType::kLapisLazuli:
        case BlockType::kCoalOre:
        case BlockType::kCopperOre:
        case BlockType::kTinOre:
        case BlockType::kIronOre:
        case BlockType::kGoldOre:
        case BlockType::kPlatinumOre:
        case BlockType::kTitaniumOre:
        case BlockType::kAmethystBlock:
        case BlockType::kSapphireBlock:
        case BlockType::kEmeraldBlock:
        case BlockType::kRubyBlock:
        case BlockType::kDiamondBlock:
        case BlockType::kTimeCrystalBlock:
            return true;
        default:
            return false;
    }
}

bool IsSpadeTarget(BlockType type) noexcept {
    switch (type) {
        case BlockType::kGrass:
        case BlockType::kDirt:
        case BlockType::kSand:
        case BlockType::kSnow:
            return true;
        default:
            return false;
    }
}

bool HasMidgroundAnchor(const World& world,
                        int wx,
                        int y,
                        MidgroundType type) noexcept {
    const Tile tile = world.GetTile(wx, y);
    if (y > 0 && IsSolidOpaque(world.GetTile(wx, y - 1).foreground)) {
        return true;
    }
    if (type == MidgroundType::kTorch || type == MidgroundType::kOilLantern ||
        type == MidgroundType::kSteelLantern ||
        type == MidgroundType::kIceTorch ||
        type == MidgroundType::kCopperWire) {
        if (tile.backwall != BlockType::kAir) {
            return true;
        }
        return IsSolidOpaque(world.GetTile(wx - 1, y).foreground) ||
               IsSolidOpaque(world.GetTile(wx + 1, y).foreground);
    }
    if (type == MidgroundType::kLadder || type == MidgroundType::kElevatorShaft ||
        type == MidgroundType::kStairs || IsDoorOrTrapdoor(type)) {
        if (tile.backwall != BlockType::kAir) {
            return true;
        }
        if (y > 0 && world.GetTile(wx, y - 1).midground == type) {
            return true;
        }
        return IsSolidOpaque(world.GetTile(wx - 1, y).foreground) ||
               IsSolidOpaque(world.GetTile(wx + 1, y).foreground) ||
               (y + 1 < world.Height() &&
                IsSolidOpaque(world.GetTile(wx, y + 1).foreground));
    }
    return tile.backwall != BlockType::kAir;
}

ItemId ItemForBlock(BlockType type) noexcept {
    switch (type) {
        case BlockType::kGrass:
        case BlockType::kDirt:
            return ItemId::kDirt;
        case BlockType::kStone:
            return ItemId::kStone;
        case BlockType::kLimestone:
            return ItemId::kLimestone;
        case BlockType::kMarble:
            return ItemId::kMarble;
        case BlockType::kSand:
            return ItemId::kSand;
        case BlockType::kGlass:
            return ItemId::kGlass;
        case BlockType::kReinforcedPlatform:
            return ItemId::kReinforcedPlatform;
        case BlockType::kSandstone:
            return ItemId::kSandstone;
        case BlockType::kRedMarble:
            return ItemId::kRedMarble;
        case BlockType::kGranite:
            return ItemId::kGranite;
        case BlockType::kBlackSand:
            return ItemId::kBlackSand;
        case BlockType::kLapisLazuli:
            return ItemId::kLapisLazuli;
        case BlockType::kBasalt:
            return ItemId::kBasalt;
        case BlockType::kCompost:
            return ItemId::kCompost;
        default:
            return ItemId::kNone;
    }
}

ItemId ItemForMidground(MidgroundType type) noexcept {
    switch (type) {
        case MidgroundType::kTorch:
            return ItemId::kTorch;
        case MidgroundType::kOilLantern:
            return ItemId::kOilLantern;
        case MidgroundType::kSteelLantern:
            return ItemId::kSteelLantern;
        case MidgroundType::kWorkbench:
            return ItemId::kWorkbench;
        case MidgroundType::kCampfire:
            return ItemId::kCampfire;
        case MidgroundType::kWoodworkBench:
            return ItemId::kWoodworkBench;
        case MidgroundType::kCraftBench:
            return ItemId::kCraftBench;
        case MidgroundType::kToolBench:
            return ItemId::kToolBench;
        case MidgroundType::kKiln:
            return ItemId::kKiln;
        case MidgroundType::kFurnace:
            return ItemId::kFurnace;
        case MidgroundType::kWoodenBed:
            return ItemId::kWoodenBed;
        case MidgroundType::kSoftBed:
            return ItemId::kSoftBed;
        case MidgroundType::kWoodenChest:
            return ItemId::kWoodenChest;
        case MidgroundType::kGoldenChest:
            return ItemId::kGoldenChest;
        case MidgroundType::kTailorBench:
            return ItemId::kTailorBench;
        case MidgroundType::kDyeBench:
            return ItemId::kDyeBench;
        case MidgroundType::kMixingBench:
            return ItemId::kMixingBench;
        case MidgroundType::kPress:
            return ItemId::kPress;
        case MidgroundType::kBuildersBench:
            return ItemId::kBuildersBench;
        case MidgroundType::kMetalworkBench:
            return ItemId::kMetalworkBench;
        case MidgroundType::kArmorBench:
            return ItemId::kArmorBench;
        case MidgroundType::kTrainYard:
            return ItemId::kTrainYard;
        case MidgroundType::kRefinery:
            return ItemId::kRefinery;
        case MidgroundType::kElectricSluice:
            return ItemId::kElectricSluice;
        case MidgroundType::kEggExtractor:
            return ItemId::kEggExtractor;
        case MidgroundType::kSteamGenerator:
            return ItemId::kSteamGenerator;
        case MidgroundType::kSolarPanel:
            return ItemId::kSolarPanel;
        case MidgroundType::kFlywheel:
            return ItemId::kFlywheel;
        case MidgroundType::kCopperWire:
            return ItemId::kCopperWire;
        case MidgroundType::kElevatorMotor:
            return ItemId::kElevatorMotor;
        case MidgroundType::kLadder:
            return ItemId::kLadder;
        case MidgroundType::kStairs:
            return ItemId::kStairs;
        case MidgroundType::kWoodenDoor:
            return ItemId::kWoodenDoor;
        case MidgroundType::kIronDoor:
            return ItemId::kIronDoor;
        case MidgroundType::kTrapdoor:
            return ItemId::kTrapdoor;
        case MidgroundType::kElevatorShaft:
            return ItemId::kElevatorShaft;
        case MidgroundType::kRail:
            return ItemId::kRail;
        case MidgroundType::kTrainStation:
            return ItemId::kTrainStation;
        case MidgroundType::kSafe:
            return ItemId::kSafe;
        case MidgroundType::kDisplayCabinet:
            return ItemId::kDisplayCabinet;
        case MidgroundType::kFeederChest:
            return ItemId::kFeederChest;
        case MidgroundType::kPortalChest:
            return ItemId::kPortalChest;
        case MidgroundType::kOwnershipSign:
            return ItemId::kOwnershipSign;
        case MidgroundType::kGoldenBed:
            return ItemId::kGoldenBed;
        case MidgroundType::kTradePortal:
            return ItemId::kTradePortal;
        case MidgroundType::kCompostBin:
            return ItemId::kCompostBin;
        case MidgroundType::kShop:
            return ItemId::kShop;
        default:
            return ItemId::kNone;
    }
}

float WrapFloatX(float x, int world_width) noexcept {
    if (world_width <= 0) {
        return x;
    }
    const float w = static_cast<float>(world_width);
    float wrapped = std::fmod(x, w);
    if (wrapped < 0.0F) {
        wrapped += w;
    }
    if (wrapped >= w) {
        wrapped -= w;
    }
    return wrapped;
}

float ShortestWrappedDeltaFloat(float from_x,
                                float to_x,
                                int world_width) noexcept {
    if (world_width <= 0) {
        return to_x - from_x;
    }
    const float w = static_cast<float>(world_width);
    float delta = std::fmod(to_x - from_x, w);
    if (delta > w * 0.5F) {
        delta -= w;
    } else if (delta < -w * 0.5F) {
        delta += w;
    }
    return delta;
}

int ResolveMoveTargetY(const World& world, int wx, int y) noexcept {
    if (IsStandableOrClimbable(world, wx, y)) {
        return y;
    }
    for (int dy = 1; dy <= 8; ++dy) {
        const int candidate_y = y - dy;
        if (!world.IsValidY(candidate_y)) {
            break;
        }
        if (IsSolidOpaque(world.GetTile(wx, candidate_y).foreground)) {
            break;
        }
        if (IsStandableOrClimbable(world, wx, candidate_y)) {
            return candidate_y;
        }
    }
    return y;
}

std::uint32_t NextRand(std::uint32_t& state) noexcept {
    state = state * 1664525U + 1013904223U;
    return state;
}

}  // namespace

ToolMatch EvaluateToolMatch(ItemId item,
                            Tile target_tile,
                            bool hit_foreground,
                            bool backwall_exposed) noexcept {
    const ItemInfo& info = GetItemInfo(item);
    if (info.place_block != BlockType::kAir) {
        return IsSolidOpaque(target_tile.foreground) ? ToolMatch::kWrong
                                                     : ToolMatch::kNeutral;
    }
    if (info.place_midground != MidgroundType::kNone) {
        return (!IsSolidOpaque(target_tile.foreground) &&
                target_tile.midground == MidgroundType::kNone)
                   ? ToolMatch::kNeutral
                   : ToolMatch::kWrong;
    }

    BlockType target = BlockType::kAir;
    if (hit_foreground && IsSolidOpaque(target_tile.foreground)) {
        target = target_tile.foreground;
    } else if (!IsSolidOpaque(target_tile.foreground) &&
               target_tile.midground != MidgroundType::kNone) {
        return (target_tile.midground == MidgroundType::kPortal)
                   ? ToolMatch::kWrong
                   : ToolMatch::kNeutral;
    } else if (!IsSolidOpaque(target_tile.foreground) &&
               target_tile.backwall != BlockType::kAir &&
               item != ItemId::kNone) {
        if (!backwall_exposed) {
            return ToolMatch::kWrong;
        }
        target = target_tile.backwall;
    } else {
        return ToolMatch::kNeutral;
    }

    if (target == BlockType::kMagma) {
        return ToolMatch::kWrong;
    }

    if (IsPickaxeItem(item)) {
        return IsPickaxeTarget(target) ? ToolMatch::kOptimal : ToolMatch::kWrong;
    }
    if (IsSpadeItem(item)) {
        return IsSpadeTarget(target) ? ToolMatch::kOptimal : ToolMatch::kWrong;
    }
    return ToolMatch::kNeutral;
}

float ComputeMineDuration(ItemId item, BlockType target) noexcept {
    const bool hard_block = IsPickaxeTarget(target);
    if (hard_block && IsPickaxeTool(item)) {
        switch (item) {
            case ItemId::kDiamondPickaxe:
                return 0.06F;
            case ItemId::kTitaniumPickaxe:
            case ItemId::kRubyPickaxe:
                return 0.07F;
            case ItemId::kSteelPickaxe:
            case ItemId::kEmeraldPickaxe:
                return 0.09F;
            case ItemId::kGoldPickaxe:
            case ItemId::kSapphirePickaxe:
                return 0.11F;
            case ItemId::kIronPickaxe:
            case ItemId::kAmethystPickaxe:
                return 0.14F;
            case ItemId::kBronzePickaxe:
                return 0.25F;
            case ItemId::kStonePickaxe:
                return 0.38F;
            case ItemId::kFlintPickaxe:
                return 0.55F;
            default:
                break;
        }
    } else if (IsPickaxeTool(item)) {
        return 1.10F;
    }
    if (item == ItemId::kTinSpade) {
        return IsSpadeTarget(target) ? 0.14F : 1.90F;
    }
    if (item == ItemId::kStoneSpade) {
        return IsSpadeTarget(target) ? 0.25F : 2.00F;
    }
    if (item == ItemId::kFlintSpade) {
        return IsSpadeTarget(target) ? 0.35F : 2.10F;
    }
    return hard_block ? 1.80F : 0.85F;
}

void Worker::Initialize() noexcept {
    initialized_ = true;
}

void Worker::SpawnAt(const World& world, int x, int y) noexcept {
    initialized_ = true;
    const int wx = world.WrapX(x);
    const int sy = std::clamp(y, 0, std::max(0, world.Height() - 2));
    pos_x_ = static_cast<float>(wx) + 0.5F;
    pos_y_ = static_cast<float>(sy);
    portal_spawn_ = SpawnLocation{wx, sy};
    facing_dir_ = 1;
    anim_time_ = 0.0F;
    survival_ = SurvivalStats{};
    inventory_.GiveStarterLoadout();
    ClearQueue();
}

void Worker::SetPortalLocation(SpawnLocation portal) noexcept {
    portal_spawn_ = portal;
}

bool Worker::IsInitialized() const noexcept {
    return initialized_;
}

void Worker::SetConsumeInventory(bool enabled) noexcept {
    consume_inventory_ = enabled;
}

Inventory& Worker::Items() noexcept {
    return inventory_;
}

const Inventory& Worker::Items() const noexcept {
    return inventory_;
}

SurvivalStats& Worker::Survival() noexcept {
    return survival_;
}

const SurvivalStats& Worker::Survival() const noexcept {
    return survival_;
}

bool Worker::QueueOrToggleTile(const World& world,
                               int x,
                               int y,
                               bool hit_foreground) {
    if (!initialized_ || !world.IsValidY(y) ||
        survival_.life_state != LifeState::kAlive) {
        return false;
    }

    WakeUp();
    const int wx = world.WrapX(x);
    const Tile tile = world.GetTile(wx, y);

    for (auto it = queue_.begin(); it != queue_.end(); ++it) {
        if (it->x == wx &&
            (it->y == y || (it->type == ActionType::kMove &&
                            y >= it->y && y <= it->y + 8))) {
            const bool cancelling_front = (it == queue_.begin());
            queue_.erase(it);
            if (cancelling_front) {
                current_path_.clear();
                path_index_ = 0;
                active_task_routed_ = false;
                working_ = false;
                action_elapsed_ = 0.0F;
                action_duration_ = 0.0F;
            }
            return false;
        }
    }

    const ItemId active_item = inventory_.ActiveItemId();
    const ItemInfo& info = GetItemInfo(active_item);

    QueuedAction action;
    action.x = wx;
    action.y = y;
    action.item = active_item;

    if (active_item == ItemId::kPaintBucket ||
        active_item == ItemId::kPaintStripper) {
        if (!IsSolidOpaque(tile.foreground) && tile.backwall == BlockType::kAir) {
            return false;
        }
        action.type = ActionType::kPaintTile;
    } else if (info.place_block != BlockType::kAir) {
        if (IsSolidOpaque(tile.foreground)) {
            return false;
        }
        action.type = ActionType::kPlaceForeground;
        action.place_block = info.place_block;
    } else if (info.place_midground != MidgroundType::kNone) {
        if (IsSolidOpaque(tile.foreground) ||
            tile.midground != MidgroundType::kNone ||
            !HasMidgroundAnchor(world, wx, y, info.place_midground)) {
            return false;
        }
        action.type = ActionType::kPlaceMidground;
        action.place_midground = info.place_midground;
    } else if (hit_foreground && IsSolidOpaque(tile.foreground)) {
        if (tile.foreground == BlockType::kMagma) {
            return false;
        }
        action.type = ActionType::kMineForeground;
    } else if (!IsSolidOpaque(tile.foreground) &&
               IsBed(tile.midground) && active_item == ItemId::kNone) {
        RestMode mode = RestMode::kSleepingWoodenBed;
        if (tile.midground == MidgroundType::kSoftBed) {
            mode = RestMode::kSleepingSoftBed;
        } else if (tile.midground == MidgroundType::kGoldenBed) {
            mode = RestMode::kSleepingGoldenBed;
        }
        return QueueSleepAt(world, wx, y, mode);
    } else if (!IsSolidOpaque(tile.foreground) &&
               tile.midground != MidgroundType::kNone &&
               tile.midground != MidgroundType::kPortal &&
               active_item != ItemId::kNone) {
        action.type = ActionType::kMineForeground;
    } else if (!IsSolidOpaque(tile.foreground) &&
               tile.backwall != BlockType::kAir &&
               active_item != ItemId::kNone) {
        if (!world.CanMineBackwall(wx, y)) {
            return false;
        }
        action.type = ActionType::kMineBackwall;
    } else {
        action.type = ActionType::kMove;
        const TraversalCapabilities caps = BuildTraversalCapabilities(nullptr);
        if (!IsStandableOrClimbable(world, wx, y, caps)) {
            action.y = ResolveMoveTargetY(world, wx, y);
        }
        if (!IsStandableOrClimbable(world, wx, action.y, caps)) {
            return false;
        }
    }

    queue_.push_back(action);
    return true;
}

bool Worker::QueueCraft(const World& world,
                        int station_x,
                        int station_y,
                        const Recipe& recipe,
                        int quantity) {
    if (!initialized_ || !world.IsValidY(station_y) || quantity <= 0 ||
        survival_.life_state != LifeState::kAlive) {
        return false;
    }
    if (!CanCraftRecipe(inventory_, recipe, quantity)) {
        return false;
    }
    WakeUp();

    QueuedAction action;
    action.type = ActionType::kCraft;
    action.x = world.WrapX(station_x);
    action.y = station_y;
    action.craft_recipe = recipe;
    action.craft_remaining = recipe.is_upgrade ? 1 : quantity;
    queue_.push_back(action);
    return true;
}

bool Worker::QueueSleepAt(const World& world, int x, int y, RestMode mode) {
    if (!initialized_ || !world.IsValidY(y) ||
        survival_.life_state != LifeState::kAlive) {
        return false;
    }
    WakeUp();
    QueuedAction action;
    action.type = ActionType::kSleep;
    action.x = world.WrapX(x);
    action.y = y;
    action.target_rest = mode;
    queue_.push_back(action);
    return true;
}

void Worker::StartSleepOnFloor() noexcept {
    if (survival_.life_state != LifeState::kAlive) {
        return;
    }
    ClearQueue();
    survival_.rest_mode = RestMode::kSleepingFloor;
}

void Worker::StartMeditate(const GameRules* rules) noexcept {
    if (survival_.life_state != LifeState::kAlive) {
        return;
    }
    if (rules != nullptr && !rules->allow_meditation) {
        return;
    }
    ClearQueue();
    survival_.rest_mode = RestMode::kMeditating;
}

void Worker::WakeUp() noexcept {
    if (survival_.rest_mode != RestMode::kAwake) {
        survival_.rest_mode = RestMode::kAwake;
    }
}

bool Worker::EatItem(ItemId food_id) noexcept {
    if (!GetItemInfo(food_id).is_food || inventory_.CountItem(food_id) <= 0) {
        return false;
    }
    if (!EatFoodItem(survival_, food_id)) {
        return false;
    }
    return inventory_.RemoveItem(food_id, 1);
}

bool Worker::EatFirstAvailableFood() noexcept {
    constexpr std::array<ItemId, 14> kFoods = {{
        ItemId::kRainbowCake,
        ItemId::kCookedMeat,
        ItemId::kCarrot,
        ItemId::kMango,
        ItemId::kApple,
        ItemId::kMilk,
        ItemId::kCoconut,
        ItemId::kCorn,
        ItemId::kTomato,
        ItemId::kOrange,
        ItemId::kChilli,
        ItemId::kCherry,
        ItemId::kLime,
        ItemId::kKelp,
    }};
    const ItemId active = inventory_.ActiveItemId();
    if (GetItemInfo(active).is_food && EatItem(active)) {
        return true;
    }
    for (const ItemId food : kFoods) {
        if (EatItem(food)) {
            return true;
        }
    }
    return false;
}

bool Worker::QuickUseSlot(const SlotRef& ref) noexcept {
    if (ref.kind == SlotRef::Kind::kWearable) {
        const ItemStack worn = inventory_.Wearable(ref.wearable);
        if (worn.Empty()) {
            return false;
        }
        if (!inventory_.AddItem(worn.id, 1)) {
            return false;
        }
        inventory_.EquipWearable(ref.wearable, ItemId::kNone);
        return true;
    }

    const ItemStack stack = inventory_.GetSlotStack(ref);
    if (stack.Empty()) {
        return false;
    }
    const ItemInfo& info = GetItemInfo(stack.id);
    if (info.is_food) {
        if (!EatFoodItem(survival_, stack.id)) {
            return false;
        }
        return inventory_.ConsumeFromSlot(ref, 1);
    }
    if (info.is_wearable) {
        const ItemStack prev_worn = inventory_.Wearable(info.wearable_slot);
        if (!inventory_.ConsumeFromSlot(ref, 1)) {
            return false;
        }
        if (!inventory_.EquipWearable(info.wearable_slot, stack.id)) {
            inventory_.SetSlotStack(ref, stack);
            return false;
        }
        if (!prev_worn.Empty()) {
            if (inventory_.GetSlotStack(ref).Empty()) {
                inventory_.SetSlotStack(ref, prev_worn);
            } else {
                inventory_.AddItem(prev_worn.id, prev_worn.count);
            }
        }
        return true;
    }
    if (stack.id == ItemId::kJetpackFuel &&
        inventory_.Wearable(WearableSlot::kTorso).id == ItemId::kJetpack) {
        if (inventory_.ConsumeFromSlot(ref, 1)) {
            jetpack_fuel_ = 100.0F;
            return true;
        }
    }
    if (stack.id == ItemId::kBasket && ref.kind == SlotRef::Kind::kPrimary) {
        inventory_.SelectPrimary(ref.primary);
        return true;
    }
    return false;
}

bool Worker::IsRestingOrMeditating() const noexcept {
    return survival_.life_state == LifeState::kAlive &&
           survival_.rest_mode != RestMode::kAwake;
}

void Worker::ClearQueue() noexcept {
    queue_.clear();
    current_path_.clear();
    path_index_ = 0;
    active_task_routed_ = false;
    working_ = false;
    action_elapsed_ = 0.0F;
    action_duration_ = 0.0F;
    gear_indicator_timer_ = 0.0F;
}

void Worker::Update(World& world,
                    float dt,
                    bool is_night,
                    float ambient_temp_c,
                    bool is_raining,
                    const PowerNetwork* power,
                    const GameRules* rules) {
    if (!initialized_ || dt <= 0.0F) {
        return;
    }

    if (gear_indicator_timer_ > 0.0F) {
        gear_indicator_timer_ = std::max(0.0F, gear_indicator_timer_ - dt);
    }

    const SurvivalContext ctx = BuildSurvivalContext(
        world, is_night, ambient_temp_c, is_raining, rules);
    const SurvivalStepResult step_res = UpdateSurvival(survival_, ctx, dt);

    if (step_res.meditation_completed) {
        constexpr std::array<ItemId, 5> kMeditationRewards = {{
            ItemId::kFlint,
            ItemId::kStick,
            ItemId::kApple,
            ItemId::kCopperOre,
            ItemId::kTimeCrystal,
        }};
        const std::uint32_t roll = NextRand(rng_state_) % kMeditationRewards.size();
        inventory_.AddItem(kMeditationRewards[roll], 1);
    }
    if (step_res.just_died) {
        ClearQueue();
        if (rules == nullptr || rules->death_drops_items) {
            inventory_.ClearAll();
        }
        return;
    }
    if (step_res.just_regenerated) {
        pos_x_ = static_cast<float>(portal_spawn_.x) + 0.5F;
        pos_y_ = static_cast<float>(portal_spawn_.y);
        ClearQueue();
        return;
    }

    if (survival_.life_state != LifeState::kAlive ||
        survival_.rest_mode != RestMode::kAwake) {
        working_ = false;
        return;
    }

    // Autonomous AI when wearing Tin Foil Hat.
    if (queue_.empty() &&
        inventory_.Wearable(WearableSlot::kHead).id == ItemId::kTinFoilHat) {
        ai_cooldown_ -= dt;
        if (ai_cooldown_ <= 0.0F) {
            RunAutonomousAiStep(world);
        }
    }

    const float speed_mult = WorkSpeedMultiplier(survival_, ctx.has_speed_artifact);
    const float move_speed_mult = speed_mult * (ctx.has_move_artifact ? 2.0F : 1.0F);
    const TraversalCapabilities caps = BuildTraversalCapabilities(power);

    while (!queue_.empty()) {
        if (!active_task_routed_) {
            if (!TryStartFrontAction(world, power, rules)) {
                queue_.pop_front();
                continue;
            }
        }

        if (path_index_ < current_path_.size()) {
            const GridPos next_tile = current_path_[path_index_];
            const float target_x = static_cast<float>(next_tile.x) + 0.5F;
            const float target_y = static_cast<float>(next_tile.y);

            const float dx =
                ShortestWrappedDeltaFloat(pos_x_, target_x, world.Width());
            const float dy = target_y - pos_y_;
            if (std::abs(dx) > 0.02F) {
                facing_dir_ = dx >= 0.0F ? 1 : -1;
            }

            const float distance = std::hypot(dx, dy);
            const Tile next_world_tile = world.GetTile(next_tile.x, next_tile.y);
            const Tile cur_world_tile = world.GetTile(TileX(), TileY());
            float base_speed = kWalkSpeedTilesPerSec;
            if ((cur_world_tile.midground == MidgroundType::kElevatorShaft ||
                 next_world_tile.midground == MidgroundType::kElevatorShaft) &&
                power != nullptr &&
                (power->IsTilePowered(world, next_tile.x, next_tile.y) ||
                 power->IsTilePowered(world, TileX(), TileY()))) {
                base_speed = 12.0F;
            } else if (cur_world_tile.midground == MidgroundType::kRail &&
                       next_world_tile.midground == MidgroundType::kRail) {
                if (inventory_.CountItem(ItemId::kSteamLocomotive) > 0) {
                    base_speed = 16.0F;
                } else if (inventory_.CountItem(ItemId::kRailHandcar) > 0) {
                    base_speed = 11.0F;
                }
            } else if (caps.has_boat &&
                       next_world_tile.foreground == BlockType::kWater) {
                base_speed = 8.5F;
            } else if (caps.has_jetpack && next_world_tile.backwall == BlockType::kAir &&
                       !IsSolidOpaque(world.GetTile(next_tile.x, std::max(0, next_tile.y - 1)).foreground)) {
                base_speed = 9.5F;
                jetpack_fuel_ = std::max(0.0F, jetpack_fuel_ - 0.85F * dt);
            } else if (std::abs(dy) > 0.1F && std::abs(dx) < 0.1F) {
                base_speed = kClimbSpeedTilesPerSec;
            }
            const float step = base_speed * move_speed_mult * dt;
            anim_time_ += dt * move_speed_mult;

            if (distance <= step || distance < 1e-4F) {
                pos_x_ = WrapFloatX(target_x, world.Width());
                pos_y_ = target_y;
                ++path_index_;
            } else {
                const float ratio = step / distance;
                pos_x_ = WrapFloatX(pos_x_ + dx * ratio, world.Width());
                pos_y_ += dy * ratio;
            }
            return;
        }

        QueuedAction& front = queue_.front();
        if (front.type == ActionType::kMove) {
            queue_.pop_front();
            active_task_routed_ = false;
            current_path_.clear();
            path_index_ = 0;
            continue;
        }

        if (front.type == ActionType::kSleep) {
            survival_.rest_mode = front.target_rest;
            queue_.pop_front();
            active_task_routed_ = false;
            current_path_.clear();
            path_index_ = 0;
            working_ = false;
            return;
        }

        const GridPos feet{TileX(), TileY()};
        const bool avoid_overlap = (front.type == ActionType::kPlaceForeground);
        if (!IsWithinActionReach(
                world, feet, GridPos{front.x, front.y}, avoid_overlap)) {
            active_task_routed_ = false;
            continue;
        }

        const int face_dx = WrappedDeltaX(feet.x, front.x, world.Width());
        if (face_dx != 0) {
            facing_dir_ = face_dx > 0 ? 1 : -1;
        }

        working_ = true;
        anim_time_ += dt * speed_mult;
        action_elapsed_ += dt * speed_mult;
        if (action_elapsed_ >= action_duration_) {
            ExecuteCompletedAction(world, front, power, rules);
            if (front.type == ActionType::kCraft && front.craft_remaining > 0 &&
                CanCraftRecipe(inventory_, front.craft_recipe, 1)) {
                action_elapsed_ = 0.0F;
                return;
            }
            queue_.pop_front();
            active_task_routed_ = false;
            current_path_.clear();
            path_index_ = 0;
            working_ = false;
            action_elapsed_ = 0.0F;
            action_duration_ = 0.0F;
        }
        return;
    }

    working_ = false;
}

void Worker::SetAppearance(const WorkerAppearance& app) {
    appearance_ = app;
}

const WorkerAppearance& Worker::Appearance() const noexcept {
    return appearance_;
}

void Worker::CycleAppearance() noexcept {
    appearance_preset_ = (appearance_preset_ + 1) % 5;
    constexpr std::array<std::array<float, 3>, 5> kTunics = {{
        {0.18F, 0.46F, 0.80F},
        {0.78F, 0.26F, 0.42F},
        {0.22F, 0.64F, 0.36F},
        {0.62F, 0.32F, 0.76F},
        {0.86F, 0.52F, 0.18F},
    }};
    constexpr std::array<std::array<float, 3>, 5> kHairs = {{
        {0.27F, 0.18F, 0.12F},
        {0.72F, 0.24F, 0.16F},
        {0.14F, 0.12F, 0.12F},
        {0.88F, 0.72F, 0.24F},
        {0.16F, 0.18F, 0.24F},
    }};
    appearance_.tunic = kTunics[static_cast<std::size_t>(appearance_preset_)];
    appearance_.hair = kHairs[static_cast<std::size_t>(appearance_preset_)];
}

void Worker::SelectPaintColor(std::uint8_t paint_id) noexcept {
    if (paint_id == 0U || paint_id > kPaintColorCount) {
        return;
    }
    paint_color_ = paint_id;
}

void Worker::CyclePaintColor(int delta) noexcept {
    int c = static_cast<int>(paint_color_) - 1 + delta;
    c = ((c % kPaintColorCount) + kPaintColorCount) % kPaintColorCount;
    paint_color_ = static_cast<std::uint8_t>(c + 1);
}

std::uint8_t Worker::SelectedPaintColor() const noexcept {
    return paint_color_;
}

int Worker::PaintBucketUses() const noexcept {
    return paint_bucket_uses_;
}

float Worker::JetpackFuel() const noexcept {
    return jetpack_fuel_;
}

void Worker::SetJetpackFuel(float fuel) noexcept {
    jetpack_fuel_ = std::clamp(fuel, 0.0F, 100.0F);
}

void Worker::ApplyStartingRules(const GameRules& rules) noexcept {
    if (rules.empty_handed_start) {
        inventory_.ClearAll();
    }
}

void Worker::SetPositionAndFacing(float x, float y, int facing_dir) noexcept {
    pos_x_ = x;
    pos_y_ = y;
    facing_dir_ = (facing_dir >= 0) ? 1 : -1;
}

void Worker::SetPaintState(std::uint8_t color, int uses) noexcept {
    if (color >= 1U && color <= kPaintColorCount) {
        paint_color_ = color;
    }
    paint_bucket_uses_ = std::clamp(uses, 0, kPaintBucketUses);
}

void Worker::SetAppearancePreset(int preset) noexcept {
    appearance_preset_ = ((preset % 5) + 5) % 5;
}

int Worker::AppearancePreset() const noexcept {
    return appearance_preset_;
}

SpawnLocation Worker::PortalLocation() const noexcept {
    return portal_spawn_;
}

void Worker::SetOwnerPlayerId(std::uint32_t player_id) noexcept {
    owner_player_id_ = (player_id == 0U) ? 1U : player_id;
}

std::uint32_t Worker::OwnerPlayerId() const noexcept {
    return owner_player_id_;
}

void Worker::ApplyNetworkVisualState(float x,
                                     float y,
                                     int facing_dir,
                                     float anim_time,
                                     bool is_working,
                                     float action_progress,
                                     bool show_gear) noexcept {
    initialized_ = true;
    pos_x_ = x;
    pos_y_ = y;
    facing_dir_ = (facing_dir >= 0) ? 1 : -1;
    anim_time_ = anim_time;
    working_ = is_working;
    action_duration_ = 1.0F;
    action_elapsed_ = std::clamp(action_progress, 0.0F, 1.0F);
    gear_indicator_timer_ = show_gear ? 0.25F : 0.0F;
}

void Worker::SetQueueForSync(std::deque<QueuedAction> queue) {
    queue_ = std::move(queue);
}

TraversalCapabilities Worker::BuildTraversalCapabilities(
    const PowerNetwork* power) const noexcept {
    TraversalCapabilities caps;
    caps.has_jetpack =
        (inventory_.Wearable(WearableSlot::kTorso).id == ItemId::kJetpack &&
         jetpack_fuel_ > 0.0F);
    caps.has_boat = (inventory_.CountItem(ItemId::kBoat) > 0);
    caps.has_rail_vehicle =
        (inventory_.CountItem(ItemId::kRailHandcar) > 0 ||
         inventory_.CountItem(ItemId::kSteamLocomotive) > 0);
    caps.power = power;
    return caps;
}

void Worker::RunAutonomousAiStep(World& world) {
    if (survival_.hunger < 45.0F && EatFirstAvailableFood()) {
        ai_cooldown_ = 1.0F;
        return;
    }
    if (survival_.energy < 20.0F) {
        StartSleepOnFloor();
        ai_cooldown_ = 2.0F;
        return;
    }

    const int wx = world.WrapX(TileX());
    const int wy = TileY();
    int target_x = 0;
    int target_y = -1;
    for (int r = 1; r <= 5 && target_y < 0; ++r) {
        for (int dy = -2; dy <= 3 && target_y < 0; ++dy) {
            for (const int dx : {-r, r}) {
                const int cx = world.WrapX(wx + dx);
                const int cy = wy + dy;
                if (!world.IsValidY(cy)) {
                    continue;
                }
                const BlockType fg = world.GetTile(cx, cy).foreground;
                if ((fg >= BlockType::kCoalOre && fg <= BlockType::kTimeCrystalBlock)) {
                    target_x = cx;
                    target_y = cy;
                    break;
                }
            }
        }
    }

    if (target_y >= 0) {
        QueuedAction mine;
        mine.type = ActionType::kMineForeground;
        mine.x = target_x;
        mine.y = target_y;
        mine.item = inventory_.ActiveItemId();
        queue_.push_back(mine);
        ai_cooldown_ = 1.2F;
        return;
    }

    // Otherwise patrol a step ahead along passable ground.
    for (int step = 2; step <= 4; ++step) {
        const int gx = world.WrapX(wx + facing_dir_ * step);
        const int gy = ResolveMoveTargetY(world, gx, wy);
        if (IsStandableOrClimbable(world, gx, gy, BuildTraversalCapabilities(nullptr))) {
            QueuedAction mv;
            mv.type = ActionType::kMove;
            mv.x = gx;
            mv.y = gy;
            queue_.push_back(mv);
            ai_cooldown_ = 1.4F;
            return;
        }
    }
    facing_dir_ = -facing_dir_;
    ai_cooldown_ = 0.8F;
}

float Worker::PosX() const noexcept {
    return pos_x_;
}

float Worker::PosY() const noexcept {
    return pos_y_;
}

int Worker::TileX() const noexcept {
    return static_cast<int>(std::floor(pos_x_));
}

int Worker::TileY() const noexcept {
    return static_cast<int>(std::floor(pos_y_ + 0.05F));
}

int Worker::FacingDir() const noexcept {
    return facing_dir_;
}

float Worker::AnimTime() const noexcept {
    return anim_time_;
}

bool Worker::IsMoving() const noexcept {
    return active_task_routed_ && path_index_ < current_path_.size();
}

bool Worker::IsWorking() const noexcept {
    return working_;
}

bool Worker::ShowGearIndicator() const noexcept {
    return gear_indicator_timer_ > 0.0F;
}

float Worker::ActionProgress() const noexcept {
    if (!working_ || action_duration_ <= 0.0F) {
        return 0.0F;
    }
    return std::clamp(action_elapsed_ / action_duration_, 0.0F, 1.0F);
}

const std::deque<QueuedAction>& Worker::Queue() const noexcept {
    return queue_;
}

bool Worker::ContainsWorldPoint(const World& world,
                                float wx,
                                float wy) const noexcept {
    if (!initialized_) {
        return false;
    }
    const float dx =
        std::abs(ShortestWrappedDeltaFloat(pos_x_, wx, world.Width()));
    return dx <= 0.55F && wy >= pos_y_ - 0.1F && wy <= pos_y_ + 2.1F;
}

bool Worker::TryStartFrontAction(const World& world,
                                 const PowerNetwork* power,
                                 const GameRules* rules) {
    const QueuedAction& front = queue_.front();
    const GridPos start{world.WrapX(TileX()), TileY()};
    const GridPos target{front.x, front.y};
    const TraversalCapabilities caps = BuildTraversalCapabilities(power);

    PathResult path;
    if (front.type == ActionType::kMove) {
        path = FindPath(world, start, target, 4096, caps);
    } else if (front.type == ActionType::kSleep) {
        path = FindPathToInteract(world, start, target, false, 4096, caps);
    } else if (front.type == ActionType::kCraft) {
        const Tile tile = world.GetTile(front.x, front.y);
        if (tile.midground != front.craft_recipe.station ||
            !CanCraftRecipe(inventory_, front.craft_recipe, 1)) {
            return false;
        }
        if (front.craft_recipe.output == ItemId::kTradePortal &&
            rules != nullptr && rules->trade_portal_requires_diamond_portal &&
            world.GetStationLevel(front.x, front.y) < 6) {
            return false;
        }
        if (front.craft_recipe.requires_power &&
            (power == nullptr || !power->IsTilePowered(world, front.x, front.y))) {
            return false;
        }
        path = FindPathToInteract(world, start, target, false, 4096, caps);
        action_duration_ = front.craft_recipe.craft_seconds;
    } else {
        const Tile tile = world.GetTile(front.x, front.y);
        if (front.type == ActionType::kMineForeground &&
            !IsSolidOpaque(tile.foreground) &&
            tile.midground == MidgroundType::kNone) {
            return false;
        }
        if (front.type == ActionType::kMineBackwall &&
            !world.CanMineBackwall(front.x, front.y)) {
            return false;
        }
        if (front.type == ActionType::kPlaceForeground &&
            IsSolidOpaque(tile.foreground)) {
            return false;
        }
        if (front.type == ActionType::kPlaceMidground &&
            (IsSolidOpaque(tile.foreground) ||
             tile.midground != MidgroundType::kNone)) {
            return false;
        }

        const bool avoid_overlap =
            (front.type == ActionType::kPlaceForeground);
        path = FindPathToInteract(world, start, target, avoid_overlap, 4096, caps);

        if (front.type == ActionType::kPlaceForeground ||
            front.type == ActionType::kPlaceMidground ||
            front.type == ActionType::kPaintTile) {
            action_duration_ = kPlaceDurationSec;
        } else if (front.type == ActionType::kMineForeground) {
            action_duration_ =
                IsSolidOpaque(tile.foreground)
                    ? ComputeMineDuration(front.item, tile.foreground)
                    : 0.22F;
        } else {
            action_duration_ = ComputeMineDuration(front.item, tile.backwall);
        }
    }

    if (!path.found) {
        return false;
    }

    current_path_ = std::move(path.steps);
    path_index_ = 0;
    active_task_routed_ = true;
    working_ = false;
    action_elapsed_ = 0.0F;
    gear_indicator_timer_ = kGearPulseDurationSec;
    return true;
}

void Worker::ExecuteCompletedAction(World& world,
                                    QueuedAction& action,
                                    const PowerNetwork* power,
                                    const GameRules* rules) {
    const Tile tile = world.GetTile(action.x, action.y);
    bool changed = false;

    if (action.type == ActionType::kPaintTile) {
        if (action.item == ItemId::kPaintBucket && paint_bucket_uses_ > 0) {
            if (IsSolidOpaque(tile.foreground)) {
                world.SetForegroundPaint(action.x, action.y, paint_color_);
            } else if (tile.backwall != BlockType::kAir) {
                world.SetBackwallPaint(action.x, action.y, paint_color_);
            }
            --paint_bucket_uses_;
            if (paint_bucket_uses_ <= 0 && consume_inventory_) {
                inventory_.RemoveItem(ItemId::kPaintBucket, 1);
                paint_bucket_uses_ = kPaintBucketUses;
            }
        } else if (action.item == ItemId::kPaintStripper) {
            world.SetForegroundPaint(action.x, action.y, 0U);
            world.SetBackwallPaint(action.x, action.y, 0U);
        }
    } else if (action.type == ActionType::kMineForeground) {
        if (IsSolidOpaque(tile.foreground) &&
            tile.foreground != BlockType::kMagma) {
            const BlockType mined = tile.foreground;
            world.SetForeground(action.x, action.y, BlockType::kAir);
            GrantMineDrops(
                world, action.x, action.y, mined, MidgroundType::kNone, action.item, rules);
            changed = true;
        } else if (tile.midground != MidgroundType::kNone &&
                   tile.midground != MidgroundType::kPortal) {
            const MidgroundType mined_mid = tile.midground;
            world.SetMidground(action.x, action.y, MidgroundType::kNone);
            GrantMineDrops(
                world, action.x, action.y, BlockType::kAir, mined_mid, action.item, rules);
            changed = true;
        }
    } else if (action.type == ActionType::kMineBackwall) {
        if (world.CanMineBackwall(action.x, action.y)) {
            const BlockType wall = tile.backwall;
            world.SetBackwall(action.x, action.y, BlockType::kAir);
            GrantMineDrops(
                world, action.x, action.y, wall, MidgroundType::kNone, action.item, rules);
            changed = true;
        }
    } else if (action.type == ActionType::kPlaceForeground) {
        const int wx = world.WrapX(TileX());
        const int wy = TileY();
        const bool overlaps_worker =
            (action.x == wx && (action.y == wy || action.y == wy + 1));
        if (!overlaps_worker && !IsSolidOpaque(tile.foreground) &&
            action.place_block != BlockType::kAir) {
            if (!consume_inventory_ || inventory_.RemoveItem(action.item, 1)) {
                world.PlaceSolidBlockWithBackwall(
                    action.x, action.y, action.place_block);
                changed = true;
            }
        }
    } else if (action.type == ActionType::kPlaceMidground) {
        if (!IsSolidOpaque(tile.foreground) &&
            tile.midground == MidgroundType::kNone &&
            action.place_midground != MidgroundType::kNone &&
            HasMidgroundAnchor(world, action.x, action.y, action.place_midground)) {
            if (!consume_inventory_ || inventory_.RemoveItem(action.item, 1)) {
                world.SetMidground(action.x, action.y, action.place_midground);
                world.SetStationLevel(action.x, action.y, 1);
                changed = true;
            }
        }
    } else if (action.type == ActionType::kCraft) {
        const bool power_ok = !action.craft_recipe.requires_power ||
                              (power != nullptr &&
                               power->IsTilePowered(world, action.x, action.y));
        if (power_ok && tile.midground == action.craft_recipe.station &&
            ConsumeRecipeIngredients(inventory_, action.craft_recipe, 1)) {
            if (action.craft_recipe.is_upgrade) {
                world.SetStationLevel(
                    action.x, action.y, action.craft_recipe.target_level);
                action.craft_remaining = 0;
            } else {
                inventory_.AddItem(action.craft_recipe.output,
                                   action.craft_recipe.output_count);
                --action.craft_remaining;
            }
        } else {
            action.craft_remaining = 0;
        }
    }

    if (changed) {
        UpdateLightingRegion(world, action.x, action.y);
    }
}

void Worker::GrantMineDrops(const World& world,
                            int x,
                            int y,
                            BlockType block,
                            MidgroundType midground,
                            ItemId tool,
                            const GameRules* rules) {
    if (midground != MidgroundType::kNone) {
        if (midground == MidgroundType::kGoldenChest) {
            const int wx = world.WrapX(x);
            bool granted_landmark = false;
            if (wx == world.LandmarkX(0)) {
                inventory_.AddItem(ItemId::kNorthPoleHat, 1);
                granted_landmark = true;
            } else if (wx == world.LandmarkX(1)) {
                inventory_.AddItem(ItemId::kSunriseHat, 1);
                granted_landmark = true;
            } else if (wx == world.LandmarkX(2)) {
                inventory_.AddItem(ItemId::kSouthPoleBoots, 1);
                granted_landmark = true;
            } else if (wx == world.LandmarkX(3)) {
                inventory_.AddItem(ItemId::kSunsetSkirt, 1);
                granted_landmark = true;
            }
            if (granted_landmark) {
                inventory_.AddItem(ItemId::kGoldIngot, 3);
                inventory_.AddItem(ItemId::kTimeCrystal, 2);
            } else {
                inventory_.AddItem(ItemId::kGoldenChest, 1);
                inventory_.AddItem(ItemId::kGoldIngot, 2);
                const std::uint32_t gem_roll = NextRand(rng_state_) % 5U;
                constexpr std::array<ItemId, 5> kGems = {{
                    ItemId::kAmethyst,
                    ItemId::kSapphire,
                    ItemId::kEmerald,
                    ItemId::kRuby,
                    ItemId::kDiamond,
                }};
                inventory_.AddItem(kGems[gem_roll], 2);
                inventory_.AddItem(ItemId::kTimeCrystal, 1);
            }
            return;
        }
        const ItemId mid_item = ItemForMidground(midground);
        if (mid_item != ItemId::kNone) {
            inventory_.AddItem(mid_item, 1);
        }
        return;
    }

    const int ore_base =
        (rules != nullptr) ? std::max(1, rules->ore_tool_yield_multiplier) : 3;
    const int ore_qty =
        (IsPickaxeItem(tool) ? ore_base : 1) * GetGemPickaxeMultiplier(tool);
    switch (block) {
        case BlockType::kCoalOre:
            inventory_.AddItem(ItemId::kCharcoal, ore_qty);
            return;
        case BlockType::kCopperOre:
            inventory_.AddItem(ItemId::kCopperOre, ore_qty);
            return;
        case BlockType::kTinOre:
            inventory_.AddItem(ItemId::kTinOre, ore_qty);
            return;
        case BlockType::kIronOre:
            inventory_.AddItem(ItemId::kIronOre, ore_qty);
            return;
        case BlockType::kGoldOre:
            inventory_.AddItem(ItemId::kGoldOre, ore_qty);
            return;
        case BlockType::kPlatinumOre:
            inventory_.AddItem(ItemId::kPlatinumOre, ore_qty);
            return;
        case BlockType::kTitaniumOre:
            inventory_.AddItem(ItemId::kTitaniumOre, ore_qty);
            return;
        case BlockType::kAmethystBlock:
            inventory_.AddItem(ItemId::kAmethyst, ore_qty);
            return;
        case BlockType::kSapphireBlock:
            inventory_.AddItem(ItemId::kSapphire, ore_qty);
            return;
        case BlockType::kEmeraldBlock:
            inventory_.AddItem(ItemId::kEmerald, ore_qty);
            return;
        case BlockType::kRubyBlock:
            inventory_.AddItem(ItemId::kRuby, ore_qty);
            return;
        case BlockType::kDiamondBlock:
            inventory_.AddItem(ItemId::kDiamond, ore_qty);
            return;
        case BlockType::kTimeCrystalBlock:
            inventory_.AddItem(ItemId::kTimeCrystal, ore_qty);
            return;
        default:
            break;
    }

    const ItemId base = ItemForBlock(block);
    if (base != ItemId::kNone) {
        inventory_.AddItem(base, 1);
    }

    const std::uint32_t roll = NextRand(rng_state_) % 100U;
    if (block == BlockType::kDirt || block == BlockType::kGrass) {
        if (roll < 16U) {
            inventory_.AddItem(ItemId::kFlint, 1);
        } else if (roll < 30U) {
            inventory_.AddItem(ItemId::kStick, 1);
        } else if (roll < 36U) {
            inventory_.AddItem(ItemId::kApple, 1);
        }
    } else if (block == BlockType::kSand && roll < 22U) {
        inventory_.AddItem(ItemId::kClay, 1);
    } else if (block == BlockType::kStone) {
        if (roll < 14U) {
            inventory_.AddItem(ItemId::kCopperOre, ore_qty);
        } else if (roll < 24U) {
            inventory_.AddItem(ItemId::kTinOre, ore_qty);
        } else if (y < world.SeaLevel() - 30 && roll < 34U) {
            inventory_.AddItem(ItemId::kIronOre, ore_qty);
        } else if (roll < 42U) {
            inventory_.AddItem(ItemId::kFlint, 1);
        }
    }
}

SurvivalContext Worker::BuildSurvivalContext(const World& world,
                                             bool is_night,
                                             float ambient_temp_c,
                                             bool is_raining,
                                             const GameRules* rules) const noexcept {
    SurvivalContext ctx;
    ctx.is_working = working_;
    ctx.is_moving = IsMoving();
    ctx.is_night = is_night;
    ctx.ambient_temp_c = ambient_temp_c;
    if (rules != nullptr) {
        ctx.infinite_health = rules->infinite_health;
        ctx.hunger_enabled = rules->hunger_enabled;
        ctx.happiness_enabled = rules->happiness_enabled;
    }
    ctx.clothing_warmth = inventory_.TotalWarmth();
    ctx.has_fullness_artifact =
        (inventory_.Wearable(WearableSlot::kHead).id == ItemId::kNorthPoleHat);
    ctx.has_speed_artifact =
        (inventory_.Wearable(WearableSlot::kHead).id == ItemId::kSunriseHat);
    ctx.has_move_artifact =
        (inventory_.Wearable(WearableSlot::kFeet).id == ItemId::kSouthPoleBoots);
    ctx.has_happiness_artifact =
        (inventory_.Wearable(WearableSlot::kLegs).id == ItemId::kSunsetSkirt);

    const int wx = world.WrapX(TileX());
    const int wy = std::clamp(TileY(), 0, std::max(0, world.Height() - 1));
    const int head_y = std::clamp(wy + 1, 0, std::max(0, world.Height() - 1));

    ctx.submerged = (world.GetTile(wx, head_y).foreground == BlockType::kWater);
    ctx.in_space = (head_y >= world.Height() - 24);

    const Tile feet_tile = world.GetTile(wx, wy);
    const Tile head_tile = world.GetTile(wx, head_y);
    bool roof_overhead = false;
    for (int dy = 2; dy <= 10 && wy + dy < world.Height(); ++dy) {
        const Tile above = world.GetTile(wx, wy + dy);
        if (IsSolidOpaque(above.foreground) ||
            above.midground == MidgroundType::kTrapdoor) {
            roof_overhead = true;
            break;
        }
    }
    ctx.sheltered = (feet_tile.backwall != BlockType::kAir &&
                     head_tile.backwall != BlockType::kAir && roof_overhead);
    ctx.is_wet = ctx.submerged || (is_raining && !ctx.sheltered);

    const float sky = static_cast<float>(world.GetSkyLight(wx, head_y)) / 24.0F;
    const float blk = static_cast<float>(world.GetBlockLight(wx, head_y)) / 24.0F;
    ctx.ambient_light = std::max(is_night ? sky * 0.25F : sky, blk);

    for (int dy = -3; dy <= 3; ++dy) {
        if (!world.IsValidY(wy + dy)) {
            continue;
        }
        for (int dx = -5; dx <= 5; ++dx) {
            const Tile n = world.GetTile(wx + dx, wy + dy);
            if (n.midground == MidgroundType::kCampfire ||
                n.midground == MidgroundType::kFurnace ||
                n.midground == MidgroundType::kKiln ||
                n.midground == MidgroundType::kSteamGenerator ||
                n.foreground == BlockType::kMagma) {
                ctx.near_heat = true;
                return ctx;
            }
        }
    }
    return ctx;
}

}  // namespace blockheads
