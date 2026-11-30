#ifndef BLOCKHEADS_SRC_WORKER_HPP_
#define BLOCKHEADS_SRC_WORKER_HPP_

#include "pathfinder.hpp"
#include "world.hpp"

#include <cstdint>
#include <deque>
#include <vector>

namespace blockheads {

enum class HeldItem : std::uint8_t {
    kHand = 0,
    kFlintPickaxe,
    kFlintSpade,
    kPlaceDirt,
    kPlaceStone,
    kPlaceGlass,
    kPlaceTorch,
    kPlacePlatform,
};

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
};

struct QueuedAction {
    ActionType type = ActionType::kMove;
    int x = 0;
    int y = 0;
    BlockType place_block = BlockType::kAir;
    MidgroundType place_midground = MidgroundType::kNone;
    HeldItem item = HeldItem::kHand;
};

const char* HeldItemName(HeldItem item) noexcept;

ToolMatch EvaluateToolMatch(HeldItem item,
                            Tile target_tile,
                            bool hit_foreground,
                            bool backwall_exposed = true) noexcept;

float ComputeMineDuration(HeldItem item, BlockType target) noexcept;

class Worker {
public:
    void Initialize() noexcept;
    void SpawnAt(const World& world, int x, int y) noexcept;
    bool IsInitialized() const noexcept;

    void SetHeldItem(HeldItem item) noexcept;
    HeldItem ActiveItem() const noexcept;

    // Appends a contextual action for (x, y), or cancels it if already queued.
    // Returns true if queued, false if cancelled or ignored.
    bool QueueOrToggleTile(const World& world,
                           int x,
                           int y,
                           bool hit_foreground);
    void ClearQueue() noexcept;
    void Update(World& world, float dt);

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
    void ExecuteCompletedAction(World& world, const QueuedAction& action);

    bool initialized_ = false;
    HeldItem held_item_ = HeldItem::kHand;
    float pos_x_ = 0.5F;
    float pos_y_ = 0.0F;
    int facing_dir_ = 1;
    float anim_time_ = 0.0F;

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
