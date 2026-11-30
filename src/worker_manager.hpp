#ifndef BLOCKHEADS_SRC_WORKER_MANAGER_HPP_
#define BLOCKHEADS_SRC_WORKER_MANAGER_HPP_

#include "climate.hpp"
#include "electricity.hpp"
#include "game_rules.hpp"
#include "worker.hpp"
#include "world.hpp"
#include "world_clock.hpp"

#include <vector>

namespace blockheads {

inline constexpr int kMaxBlockheads = 5;

class WorkerManager {
public:
    void SpawnInitial(const World& world,
                      SpawnLocation spawn,
                      SpawnLocation portal,
                      const GameRules* rules = nullptr);

    int Count() const noexcept;
    int ActiveIndex() const noexcept;
    bool SelectWorker(int index) noexcept;

    Worker& ActiveWorker() noexcept;
    const Worker& ActiveWorker() const noexcept;
    Worker& At(int index) noexcept;
    const Worker& At(int index) const noexcept;
    const std::vector<Worker>& All() const noexcept;
    void RestoreWorkers(std::vector<Worker> workers, int active_index);

    bool RecruitCostForNext(int& out_tc, ItemId& out_fruit) const noexcept;
    bool CanRecruitNext() const noexcept;
    bool RecruitAtPortal(const World& world,
                         SpawnLocation portal,
                         const GameRules* rules = nullptr);

    bool AllRestingOrMeditating() const noexcept;
    bool AnyNeedsAir() const noexcept;

    void UpdateAll(World& world,
                   float dt,
                   const SkyState& sky,
                   WeatherType weather,
                   const PowerNetwork* power = nullptr,
                   const GameRules* rules = nullptr);

private:
    std::vector<Worker> workers_;
    int active_index_ = 0;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_WORKER_MANAGER_HPP_
