#ifndef BLOCKHEADS_SRC_WORKER_HPP_
#define BLOCKHEADS_SRC_WORKER_HPP_

#include "crafting.hpp"
#include "inventory.hpp"
#include "pathfinder.hpp"
#include "survival.hpp"
#include "world.hpp"

#include <cstdint>
#include <deque>
#include <vector>

namespace blockheads {

enum class ToolMatch : std::uint8_t {
    kOptimal = 0,
    kNeutral,
    kWrong,
};

enum class ActionType : std::uint8_t {
    kMove = 0,
    kMineForeground,
    kMineBackwall,
    kPlaceForeground,
    kPlaceMidground,
    kCraft,
    kSleep,
};

struct QueuedAction {
    ActionType type = ActionType::kMove;
    int x = 0;
    int y = 0;
    BlockType place_block = BlockType::kAir;
    MidgroundType place_midground = MidgroundType::kNone;
    ItemId item = ItemId::kNone;
    Recipe craft_recipe{};
    int craft_remaining = 1;
    RestMode target_rest = RestMode::kSleepingFloor;
};

ToolMatch EvaluateToolMatch(ItemId item,
                            Tile target_tile,
                            bool hit_foreground,
                            bool backwall_exposed = true) noexcept;

float ComputeMineDuration(ItemId item, BlockType target) noexcept;

class Worker {
public:
    void Initialize() noexcept;
    void SpawnAt(const World& world, int x, int y) noexcept;
    void SetPortalLocation(SpawnLocation portal) noexcept;
    bool IsInitialized() const noexcept;

    void SetConsumeInventory(bool enabled) noexcept;

    Inventory& Items() noexcept;
    const Inventory& Items() const noexcept;
    SurvivalStats& Survival() noexcept;
    const SurvivalStats& Survival() const noexcept;

    bool QueueOrToggleTile(const World& world,
                           int x,
                           int y,
                           bool hit_foreground);
    bool QueueCraft(const World& world,
                    int station_x,
                    int station_y,
                    const Recipe& recipe,
                    int quantity = 1);
    bool QueueSleepAt(const World& world, int x, int y, RestMode mode);

    void StartSleepOnFloor() noexcept;
    void StartMeditate() noexcept;
    void WakeUp() noexcept;
    bool EatItem(ItemId food_id) noexcept;
    bool EatFirstAvailableFood() noexcept;
    bool QuickUseSlot(const SlotRef& ref) noexcept;
    bool IsRestingOrMeditating() const noexcept;

    void ClearQueue() noexcept;
    void Update(World& world,
                float dt,
                bool is_night = false,
                float ambient_temp_c = 20.0F,
                bool is_raining = false);

    float PosX() const noexcept;
    float PosY() const noexcept;
    int TileX() const noexcept;
    int TileY() const noexcept;
    int FacingDir() const noexcept;
    float AnimTime() const noexcept;

    bool IsMoving() const noexcept;
    bool IsWorking() const noexcept;
    bool ShowGearIndicator() const noexcept;
    float ActionProgress() const noexcept;

    const std::deque<QueuedAction>& Queue() const noexcept;
    bool ContainsWorldPoint(const World& world,
                            float wx,
                            float wy) const noexcept;

private:
    bool TryStartFrontAction(const World& world);
    void ExecuteCompletedAction(World& world, QueuedAction& action);
    void GrantMineDrops(const World& world,
                        int x,
                        int y,
                        BlockType block,
                        MidgroundType midground,
                        ItemId tool);
    SurvivalContext BuildSurvivalContext(const World& world,
                                         bool is_night,
                                         float ambient_temp_c,
                                         bool is_raining) const noexcept;

    bool initialized_ = false;
    bool consume_inventory_ = true;
    Inventory inventory_;
    SurvivalStats survival_;
    SpawnLocation portal_spawn_{};

    float pos_x_ = 0.5F;
    float pos_y_ = 0.0F;
    int facing_dir_ = 1;
    float anim_time_ = 0.0F;
    std::uint32_t rng_state_ = 0x12345678U;

    std::deque<QueuedAction> queue_;
    std::vector<GridPos> current_path_;
    std::size_t path_index_ = 0;
    bool active_task_routed_ = false;
    bool working_ = false;
    float action_elapsed_ = 0.0F;
    float action_duration_ = 0.0F;
    float gear_indicator_timer_ = 0.0F;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_WORKER_HPP_
