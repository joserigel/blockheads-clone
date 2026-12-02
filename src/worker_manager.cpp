#include "worker_manager.hpp"

#include <algorithm>
#include <array>

namespace blockheads {

namespace {

const std::array<WorkerAppearance, kMaxBlockheads> kPresetAppearances = {{
    {"William", {0.92F, 0.75F, 0.58F}, {0.27F, 0.18F, 0.12F}, {0.18F, 0.46F, 0.80F}, {0.26F, 0.32F, 0.46F}},
    {"Clara", {0.95F, 0.80F, 0.66F}, {0.72F, 0.24F, 0.16F}, {0.78F, 0.26F, 0.42F}, {0.22F, 0.28F, 0.40F}},
    {"Marcus", {0.62F, 0.42F, 0.28F}, {0.14F, 0.12F, 0.12F}, {0.22F, 0.64F, 0.36F}, {0.32F, 0.26F, 0.20F}},
    {"Elena", {0.88F, 0.72F, 0.56F}, {0.88F, 0.72F, 0.24F}, {0.62F, 0.32F, 0.76F}, {0.24F, 0.28F, 0.38F}},
    {"Kenji", {0.90F, 0.76F, 0.60F}, {0.16F, 0.18F, 0.24F}, {0.86F, 0.52F, 0.18F}, {0.24F, 0.26F, 0.32F}},
}};

}  // namespace

void WorkerManager::SpawnInitial(const World& world,
                                 SpawnLocation spawn,
                                 SpawnLocation portal,
                                 const GameRules* rules) {
    workers_.clear();
    workers_.reserve(kMaxBlockheads);
    workers_.emplace_back();
    workers_.back().SetOwnerPlayerId(1U);
    workers_.back().SpawnAt(world, spawn.x, spawn.y);
    workers_.back().SetPortalLocation(portal);
    workers_.back().SetAppearance(kPresetAppearances[0]);
    if (rules != nullptr) {
        workers_.back().ApplyStartingRules(*rules);
    }
    active_index_ = 0;
}

int WorkerManager::SpawnForPlayer(std::uint32_t player_id,
                                  const std::string& player_name,
                                  const World& world,
                                  SpawnLocation spawn,
                                  SpawnLocation portal,
                                  const GameRules* rules) {
    if (Count() >= kMaxNetworkWorkers) {
        return -1;
    }
    const int new_idx = Count();
    workers_.emplace_back();
    Worker& w = workers_.back();
    w.SetOwnerPlayerId(player_id);
    w.SpawnAt(world, spawn.x, spawn.y);
    w.SetPortalLocation(portal);
    WorkerAppearance app =
        kPresetAppearances[static_cast<std::size_t>(new_idx % kMaxBlockheads)];
    if (!player_name.empty()) {
        app.name = player_name;
    }
    w.SetAppearance(app);
    w.SetAppearancePreset(new_idx % kMaxBlockheads);
    if (rules != nullptr) {
        w.ApplyStartingRules(*rules);
    }
    return new_idx;
}

int WorkerManager::CountForOwner(std::uint32_t player_id) const noexcept {
    int count = 0;
    for (const Worker& w : workers_) {
        if (w.OwnerPlayerId() == player_id) {
            ++count;
        }
    }
    return count;
}

std::vector<int> WorkerManager::IndicesForOwner(std::uint32_t player_id) const {
    std::vector<int> out;
    for (int i = 0; i < Count(); ++i) {
        if (workers_[static_cast<std::size_t>(i)].OwnerPlayerId() == player_id) {
            out.push_back(i);
        }
    }
    return out;
}

bool WorkerManager::SelectNextOwned(std::uint32_t player_id) noexcept {
    const std::vector<int> owned = IndicesForOwner(player_id);
    if (owned.size() <= 1U) {
        if (owned.size() == 1U) {
            active_index_ = owned[0];
        }
        return false;
    }
    for (std::size_t i = 0; i < owned.size(); ++i) {
        if (owned[i] == active_index_) {
            active_index_ = owned[(i + 1U) % owned.size()];
            return true;
        }
    }
    active_index_ = owned[0];
    return true;
}

bool WorkerManager::EnsureActiveOwnedBy(std::uint32_t player_id) noexcept {
    if (active_index_ >= 0 && active_index_ < Count() &&
        workers_[static_cast<std::size_t>(active_index_)].OwnerPlayerId() ==
            player_id) {
        return true;
    }
    for (int i = 0; i < Count(); ++i) {
        if (workers_[static_cast<std::size_t>(i)].OwnerPlayerId() == player_id) {
            active_index_ = i;
            return true;
        }
    }
    return false;
}

void WorkerManager::RemoveWorkersForOwner(std::uint32_t player_id) {
    workers_.erase(
        std::remove_if(workers_.begin(),
                       workers_.end(),
                       [player_id](const Worker& w) {
                           return w.OwnerPlayerId() == player_id;
                       }),
        workers_.end());
    if (workers_.empty()) {
        active_index_ = 0;
    } else {
        active_index_ = std::clamp(active_index_, 0, Count() - 1);
    }
}

int WorkerManager::Count() const noexcept {
    return static_cast<int>(workers_.size());
}

int WorkerManager::ActiveIndex() const noexcept {
    return active_index_;
}

bool WorkerManager::SelectWorker(int index) noexcept {
    if (index < 0 || index >= Count()) {
        return false;
    }
    active_index_ = index;
    return true;
}

Worker& WorkerManager::ActiveWorker() noexcept {
    return workers_[static_cast<std::size_t>(active_index_)];
}

const Worker& WorkerManager::ActiveWorker() const noexcept {
    return workers_[static_cast<std::size_t>(active_index_)];
}

Worker& WorkerManager::At(int index) noexcept {
    return workers_[static_cast<std::size_t>(index)];
}

const Worker& WorkerManager::At(int index) const noexcept {
    return workers_[static_cast<std::size_t>(index)];
}

const std::vector<Worker>& WorkerManager::All() const noexcept {
    return workers_;
}

bool WorkerManager::RecruitCostForNext(int& out_tc,
                                         ItemId& out_fruit) const noexcept {
    const int n = Count();
    if (n <= 0 || n >= kMaxBlockheads) {
        return false;
    }
    constexpr std::array<int, 4> kTcCosts = {{50, 100, 150, 200}};
    constexpr std::array<ItemId, 4> kFruits = {{
        ItemId::kApple,
        ItemId::kCarrot,
        ItemId::kApple,
        ItemId::kCarrot,
    }};
    out_tc = kTcCosts[static_cast<std::size_t>(n - 1)];
    out_fruit = kFruits[static_cast<std::size_t>(n - 1)];
    return true;
}

bool WorkerManager::RecruitCostForOwner(std::uint32_t player_id,
                                          int& out_tc,
                                          ItemId& out_fruit) const noexcept {
    const int n = CountForOwner(player_id);
    if (n <= 0 || n >= kMaxBlockheads || Count() >= kMaxNetworkWorkers) {
        return false;
    }
    constexpr std::array<int, 4> kTcCosts = {{50, 100, 150, 200}};
    constexpr std::array<ItemId, 4> kFruits = {{
        ItemId::kApple,
        ItemId::kCarrot,
        ItemId::kApple,
        ItemId::kCarrot,
    }};
    out_tc = kTcCosts[static_cast<std::size_t>(n - 1)];
    out_fruit = kFruits[static_cast<std::size_t>(n - 1)];
    return true;
}

bool WorkerManager::CanRecruitNext() const noexcept {
    if (workers_.empty()) {
        return false;
    }
    int tc_cost = 0;
    ItemId fruit = ItemId::kNone;
    if (!RecruitCostForNext(tc_cost, fruit)) {
        return false;
    }
    const Inventory& inv = ActiveWorker().Items();
    return inv.CountItem(ItemId::kTimeCrystal) >= tc_cost &&
           inv.CountItem(fruit) >= 1;
}

bool WorkerManager::RecruitAtPortal(const World& world,
                                    SpawnLocation portal,
                                    const GameRules* rules) {
    if (workers_.empty()) {
        return false;
    }
    return RecruitAtPortalForOwner(
        ActiveWorker().OwnerPlayerId(), active_index_, world, portal, rules);
}

bool WorkerManager::RecruitAtPortalForOwner(std::uint32_t player_id,
                                            int actor_worker_idx,
                                            const World& world,
                                            SpawnLocation portal,
                                            const GameRules* rules) {
    if (actor_worker_idx < 0 || actor_worker_idx >= Count()) {
        return false;
    }
    Worker& actor = workers_[static_cast<std::size_t>(actor_worker_idx)];
    if (actor.OwnerPlayerId() != player_id) {
        return false;
    }
    int tc_cost = 0;
    ItemId fruit = ItemId::kNone;
    if (!RecruitCostForOwner(player_id, tc_cost, fruit)) {
        return false;
    }
    Inventory& inv = actor.Items();
    if (inv.CountItem(ItemId::kTimeCrystal) < tc_cost ||
        inv.CountItem(fruit) < 1) {
        return false;
    }
    if (!inv.RemoveItem(ItemId::kTimeCrystal, tc_cost) ||
        !inv.RemoveItem(fruit, 1)) {
        return false;
    }

    const int new_idx = Count();
    workers_.emplace_back();
    workers_.back().SetOwnerPlayerId(player_id);
    workers_.back().SpawnAt(world, portal.x, portal.y);
    workers_.back().SetPortalLocation(portal);
    workers_.back().SetAppearance(
        kPresetAppearances[static_cast<std::size_t>(new_idx % kMaxBlockheads)]);
    if (rules != nullptr) {
        workers_.back().ApplyStartingRules(*rules);
    }
    if (actor_worker_idx == active_index_) {
        active_index_ = new_idx;
    }
    return true;
}

void WorkerManager::RestoreWorkers(std::vector<Worker> workers, int active_index) {
    workers_ = std::move(workers);
    if (workers_.empty()) {
        active_index_ = 0;
    } else {
        active_index_ = std::clamp(active_index, 0, Count() - 1);
    }
}

bool WorkerManager::AllRestingOrMeditating() const noexcept {
    if (workers_.empty()) {
        return false;
    }
    for (const Worker& w : workers_) {
        if (!w.IsRestingOrMeditating()) {
            return false;
        }
    }
    return true;
}

bool WorkerManager::AnyNeedsAir() const noexcept {
    for (const Worker& w : workers_) {
        if (w.Survival().air < 99.5F) {
            return true;
        }
    }
    return false;
}

void WorkerManager::UpdateAll(World& world,
                              float dt,
                              const SkyState& sky,
                              WeatherType weather,
                              const PowerNetwork* power,
                              const GameRules* rules) {
    const bool is_night = (sky.time_of_day < 0.25F || sky.time_of_day > 0.75F);
    for (Worker& w : workers_) {
        const int wx = world.WrapX(w.TileX());
        const int wy = std::clamp(w.TileY(), 0, std::max(0, world.Height() - 1));
        const float temp_c = ComputeTemperatureCelsius(world, sky, wx, wy);
        w.Update(world,
                 dt,
                 is_night,
                 temp_c,
                 weather == WeatherType::kRain,
                 power,
                 rules);
    }
}

}  // namespace blockheads
