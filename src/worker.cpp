#include "worker.hpp"

#include "lighting.hpp"

#include <algorithm>
#include <cmath>

namespace blockheads {

namespace {

constexpr float kWalkSpeedTilesPerSec = 4.8F;
constexpr float kClimbSpeedTilesPerSec = 2.6F;
constexpr float kPlaceDurationSec = 0.18F;
constexpr float kGearPulseDurationSec = 0.35F;

bool IsPickaxeTarget(BlockType type) noexcept {
    switch (type) {
        case BlockType::kStone:
        case BlockType::kLimestone:
        case BlockType::kMarble:
        case BlockType::kIce:
        case BlockType::kBasalt:
        case BlockType::kGlass:
        case BlockType::kReinforcedPlatform:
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

bool IsPlaceForegroundItem(HeldItem item) noexcept {
    return item == HeldItem::kPlaceDirt || item == HeldItem::kPlaceStone ||
           item == HeldItem::kPlaceGlass || item == HeldItem::kPlacePlatform;
}

BlockType PlaceBlockForItem(HeldItem item) noexcept {
    switch (item) {
        case HeldItem::kPlaceDirt:
            return BlockType::kDirt;
        case HeldItem::kPlaceStone:
            return BlockType::kStone;
        case HeldItem::kPlaceGlass:
            return BlockType::kGlass;
        case HeldItem::kPlacePlatform:
            return BlockType::kReinforcedPlatform;
        default:
            return BlockType::kAir;
    }
}

bool HasTorchAnchor(const World& world, int wx, int y) noexcept {
    const Tile tile = world.GetTile(wx, y);
    if (tile.backwall != BlockType::kAir) {
        return true;
    }
    if (y > 0 && IsSolidOpaque(world.GetTile(wx, y - 1).foreground)) {
        return true;
    }
    return IsSolidOpaque(world.GetTile(wx - 1, y).foreground) ||
           IsSolidOpaque(world.GetTile(wx + 1, y).foreground);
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

}  // namespace

const char* HeldItemName(HeldItem item) noexcept {
    switch (item) {
        case HeldItem::kHand:
            return "Bare Hand";
        case HeldItem::kFlintPickaxe:
            return "Flint Pickaxe";
        case HeldItem::kFlintSpade:
            return "Flint Spade";
        case HeldItem::kPlaceDirt:
            return "Dirt Block";
        case HeldItem::kPlaceStone:
            return "Stone Block";
        case HeldItem::kPlaceGlass:
            return "Glass";
        case HeldItem::kPlaceTorch:
            return "Torch";
        case HeldItem::kPlacePlatform:
            return "Platform";
    }
    return "Unknown";
}

ToolMatch EvaluateToolMatch(HeldItem item,
                            Tile target_tile,
                            bool hit_foreground,
                            bool backwall_exposed) noexcept {
    if (IsPlaceForegroundItem(item)) {
        return IsSolidOpaque(target_tile.foreground) ? ToolMatch::kWrong
                                                     : ToolMatch::kNeutral;
    }
    if (item == HeldItem::kPlaceTorch) {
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
        return ToolMatch::kNeutral;
    } else if (!IsSolidOpaque(target_tile.foreground) &&
               target_tile.backwall != BlockType::kAir &&
               item != HeldItem::kHand) {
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

    if (item == HeldItem::kFlintPickaxe) {
        return IsPickaxeTarget(target) ? ToolMatch::kOptimal : ToolMatch::kWrong;
    }
    if (item == HeldItem::kFlintSpade) {
        return IsSpadeTarget(target) ? ToolMatch::kOptimal : ToolMatch::kWrong;
    }
    return ToolMatch::kNeutral;
}

float ComputeMineDuration(HeldItem item, BlockType target) noexcept {
    const bool hard_block = IsPickaxeTarget(target);
    if (item == HeldItem::kFlintPickaxe) {
        return IsPickaxeTarget(target) ? 0.55F : 1.45F;
    }
    if (item == HeldItem::kFlintSpade) {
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
    pos_x_ = static_cast<float>(wx) + 0.5F;
    pos_y_ = static_cast<float>(std::clamp(y, 0, std::max(0, world.Height() - 2)));
    facing_dir_ = 1;
    anim_time_ = 0.0F;
    ClearQueue();
}

bool Worker::IsInitialized() const noexcept {
    return initialized_;
}

void Worker::SetHeldItem(HeldItem item) noexcept {
    held_item_ = item;
}

HeldItem Worker::ActiveItem() const noexcept {
    return held_item_;
}

bool Worker::QueueOrToggleTile(const World& world,
                               int x,
                               int y,
                               bool hit_foreground) {
    if (!initialized_ || !world.IsValidY(y)) {
        return false;
    }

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

    QueuedAction action;
    action.x = wx;
    action.y = y;
    action.item = held_item_;

    if (IsPlaceForegroundItem(held_item_)) {
        if (IsSolidOpaque(tile.foreground)) {
            return false;
        }
        action.type = ActionType::kPlaceForeground;
        action.place_block = PlaceBlockForItem(held_item_);
    } else if (held_item_ == HeldItem::kPlaceTorch) {
        if (IsSolidOpaque(tile.foreground) ||
            tile.midground != MidgroundType::kNone ||
            !HasTorchAnchor(world, wx, y)) {
            return false;
        }
        action.type = ActionType::kPlaceMidground;
        action.place_midground = MidgroundType::kTorch;
    } else if (hit_foreground && IsSolidOpaque(tile.foreground)) {
        if (tile.foreground == BlockType::kMagma) {
            return false;
        }
        action.type = ActionType::kMineForeground;
    } else if (!IsSolidOpaque(tile.foreground) &&
               tile.midground != MidgroundType::kNone &&
               held_item_ != HeldItem::kHand) {
        action.type = ActionType::kMineForeground;
    } else if (!IsSolidOpaque(tile.foreground) &&
               tile.backwall != BlockType::kAir &&
               held_item_ != HeldItem::kHand) {
        if (!world.CanMineBackwall(wx, y)) {
            return false;
        }
        action.type = ActionType::kMineBackwall;
    } else {
        action.type = ActionType::kMove;
        action.y = ResolveMoveTargetY(world, wx, y);
        if (!IsStandableOrClimbable(world, wx, action.y)) {
            return false;
        }
    }

    queue_.push_back(action);
    return true;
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

void Worker::Update(World& world, float dt) {
    if (!initialized_ || dt <= 0.0F) {
        return;
    }

    if (gear_indicator_timer_ > 0.0F) {
        gear_indicator_timer_ = std::max(0.0F, gear_indicator_timer_ - dt);
    }

    while (!queue_.empty()) {
        if (!active_task_routed_) {
            if (!TryStartFrontAction(world)) {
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
            const float speed = (std::abs(dy) > 0.1F && std::abs(dx) < 0.1F)
                                    ? kClimbSpeedTilesPerSec
                                    : kWalkSpeedTilesPerSec;
            const float step = speed * dt;
            anim_time_ += dt;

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

        const QueuedAction front = queue_.front();
        if (front.type == ActionType::kMove) {
            queue_.pop_front();
            active_task_routed_ = false;
            current_path_.clear();
            path_index_ = 0;
            continue;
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
        anim_time_ += dt;
        action_elapsed_ += dt;
        if (action_elapsed_ >= action_duration_) {
            ExecuteCompletedAction(world, front);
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

bool Worker::TryStartFrontAction(const World& world) {
    const QueuedAction& front = queue_.front();
    const GridPos start{world.WrapX(TileX()), TileY()};
    const GridPos target{front.x, front.y};

    PathResult path;
    if (front.type == ActionType::kMove) {
        path = FindPath(world, start, target);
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
        path = FindPathToInteract(world, start, target, avoid_overlap);

        if (front.type == ActionType::kPlaceForeground ||
            front.type == ActionType::kPlaceMidground) {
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

void Worker::ExecuteCompletedAction(World& world, const QueuedAction& action) {
    const Tile tile = world.GetTile(action.x, action.y);
    bool changed = false;

    if (action.type == ActionType::kMineForeground) {
        if (IsSolidOpaque(tile.foreground) &&
            tile.foreground != BlockType::kMagma) {
            world.SetForeground(action.x, action.y, BlockType::kAir);
            changed = true;
        } else if (tile.midground != MidgroundType::kNone) {
            world.SetMidground(action.x, action.y, MidgroundType::kNone);
            changed = true;
        }
    } else if (action.type == ActionType::kMineBackwall) {
        if (world.CanMineBackwall(action.x, action.y)) {
            world.SetBackwall(action.x, action.y, BlockType::kAir);
            changed = true;
        }
    } else if (action.type == ActionType::kPlaceForeground) {
        const int wx = world.WrapX(TileX());
        const int wy = TileY();
        const bool overlaps_worker =
            (action.x == wx && (action.y == wy || action.y == wy + 1));
        if (!overlaps_worker && !IsSolidOpaque(tile.foreground) &&
            action.place_block != BlockType::kAir) {
            world.PlaceSolidBlockWithBackwall(
                action.x, action.y, action.place_block);
            changed = true;
        }
    } else if (action.type == ActionType::kPlaceMidground) {
        if (!IsSolidOpaque(tile.foreground) &&
            tile.midground == MidgroundType::kNone &&
            action.place_midground != MidgroundType::kNone &&
            HasTorchAnchor(world, action.x, action.y)) {
            world.SetMidground(action.x, action.y, action.place_midground);
            changed = true;
        }
    }

    if (changed) {
        UpdateLightingRegion(world, action.x, action.y);
    }
}

}  // namespace blockheads
