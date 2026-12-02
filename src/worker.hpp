#ifndef BLOCKHEADS_SRC_WORKER_HPP_
#define BLOCKHEADS_SRC_WORKER_HPP_

#include "crafting.hpp"
#include "game_rules.hpp"
#include "inventory.hpp"
#include "pathfinder.hpp"
#include "survival.hpp"
#include "world.hpp"

#include <array>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace blockheads {

class PowerNetwork;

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
    kPaintTile,
};

struct WorkerAppearance {
    std::string name = "Blockhead";
    std::array<float, 3> skin{0.92F, 0.75F, 0.58F};
    std::array<float, 3> hair{0.27F, 0.18F, 0.12F};
    std::array<float, 3> tunic{0.18F, 0.46F, 0.80F};
    std::array<float, 3> pants{0.26F, 0.32F, 0.46F};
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
    void StartMeditate(const GameRules* rules = nullptr) noexcept;
    void WakeUp() noexcept;
    bool EatItem(ItemId food_id) noexcept;
    bool EatFirstAvailableFood() noexcept;
    bool QuickUseSlot(const SlotRef& ref) noexcept;
    bool IsRestingOrMeditating() const noexcept;

    void ApplyStartingRules(const GameRules& rules) noexcept;
    void SetPositionAndFacing(float x, float y, int facing_dir) noexcept;
    void SetPaintState(std::uint8_t color, int uses) noexcept;
    void SetAppearancePreset(int preset) noexcept;
    int AppearancePreset() const noexcept;
    SpawnLocation PortalLocation() const noexcept;

    void SetOwnerPlayerId(std::uint32_t player_id) noexcept;
    std::uint32_t OwnerPlayerId() const noexcept;
    void ApplyNetworkVisualState(float x,
                                 float y,
                                 int facing_dir,
                                 float anim_time,
                                 bool is_working,
                                 float action_progress,
                                 bool show_gear) noexcept;
    void SetQueueForSync(std::deque<QueuedAction> queue);

    void ClearQueue() noexcept;
    void Update(World& world,
                float dt,
                bool is_night = false,
                float ambient_temp_c = 20.0F,
                bool is_raining = false,
                const PowerNetwork* power = nullptr,
                const GameRules* rules = nullptr);

    void SetAppearance(const WorkerAppearance& app);
    const WorkerAppearance& Appearance() const noexcept;
    void CycleAppearance() noexcept;

    void SelectPaintColor(std::uint8_t paint_id) noexcept;
    void CyclePaintColor(int delta) noexcept;
    std::uint8_t SelectedPaintColor() const noexcept;
    int PaintBucketUses() const noexcept;
    float JetpackFuel() const noexcept;
    void SetJetpackFuel(float fuel) noexcept;

    TraversalCapabilities BuildTraversalCapabilities(
        const PowerNetwork* power = nullptr) const noexcept;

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
    bool TryStartFrontAction(const World& world,
                             const PowerNetwork* power,
                             const GameRules* rules);
    void ExecuteCompletedAction(World& world,
                                QueuedAction& action,
                                const PowerNetwork* power,
                                const GameRules* rules);
    void RunAutonomousAiStep(World& world);
    void GrantMineDrops(const World& world,
                        int x,
                        int y,
                        BlockType block,
                        MidgroundType midground,
                        ItemId tool,
                        const GameRules* rules);
    SurvivalContext BuildSurvivalContext(const World& world,
                                         bool is_night,
                                         float ambient_temp_c,
                                         bool is_raining,
                                         const GameRules* rules) const noexcept;

    bool initialized_ = false;
    bool consume_inventory_ = true;
    std::uint32_t owner_player_id_ = 1U;
    Inventory inventory_;
    SurvivalStats survival_;
    WorkerAppearance appearance_{};
    int appearance_preset_ = 0;
    SpawnLocation portal_spawn_{};

    std::uint8_t paint_color_ = 2;
    int paint_bucket_uses_ = 128;
    float jetpack_fuel_ = 100.0F;
    float ai_cooldown_ = 0.0F;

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
