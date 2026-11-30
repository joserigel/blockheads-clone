#include "electricity.hpp"

#include <algorithm>
#include <array>
#include <queue>
#include <vector>

namespace blockheads {

namespace {

constexpr int kMaxWireRange = 40;
constexpr float kMaxFlywheelCharge = 100.0F;

bool IsConductiveTile(const World& world, int x, int y) noexcept {
    if (!world.IsValidY(y)) {
        return false;
    }
    const Tile tile = world.GetTile(x, y);
    return IsPowerConductor(tile.midground) ||
           tile.foreground == BlockType::kReinforcedPlatform;
}

bool HasClearSkyAbove(const World& world, int wx, int y) noexcept {
    for (int ty = y + 1; ty < world.Height(); ++ty) {
        if (IsOpaqueToLight(world.GetTile(wx, ty).foreground)) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::uint64_t PowerNetwork::PackCoord(int wrapped_x, int y) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(wrapped_x)) << 32) |
           static_cast<std::uint64_t>(static_cast<std::uint32_t>(y));
}

bool PowerNetwork::AddGeneratorFuel(const World& world,
                                    int x,
                                    int y,
                                    ItemId fuel_item) {
    if (!world.IsValidY(y)) {
        return false;
    }
    const int wx = world.WrapX(x);
    if (world.GetTile(wx, y).midground != MidgroundType::kSteamGenerator) {
        return false;
    }
    float fuel_units = 0.0F;
    if (fuel_item == ItemId::kWood || fuel_item == ItemId::kStick) {
        fuel_units = 1.0F;
    } else if (fuel_item == ItemId::kCharcoal) {
        fuel_units = 2.0F;
    } else if (fuel_item == ItemId::kOil) {
        fuel_units = 5.0F;
    }
    if (fuel_units <= 0.0F) {
        return false;
    }
    generator_fuel_sec_[PackCoord(wx, y)] += fuel_units * 20.0F;
    return true;
}

float PowerNetwork::GetGeneratorFuel(const World& world,
                                     int x,
                                     int y) const noexcept {
    if (!world.IsValidY(y)) {
        return 0.0F;
    }
    const auto it = generator_fuel_sec_.find(PackCoord(world.WrapX(x), y));
    return (it == generator_fuel_sec_.end()) ? 0.0F : it->second;
}

float PowerNetwork::GetFlywheelCharge(const World& world,
                                      int x,
                                      int y) const noexcept {
    if (!world.IsValidY(y)) {
        return 0.0F;
    }
    const auto it = flywheel_charge_.find(PackCoord(world.WrapX(x), y));
    return (it == flywheel_charge_.end()) ? 0.0F : it->second;
}

bool PowerNetwork::IsTilePowered(const World& world,
                                 int x,
                                 int y) const noexcept {
    if (!world.IsValidY(y)) {
        return false;
    }
    return powered_tiles_.contains(PackCoord(world.WrapX(x), y));
}

void PowerNetwork::Step(const World& world,
                        const SkyState& sky,
                        WeatherType weather,
                        float dt,
                        int center_x,
                        int center_y,
                        int radius) {
    powered_tiles_.clear();
    if (world.Width() <= 0 || world.Height() <= 0) {
        return;
    }

    const int min_y = std::max(0, center_y - radius);
    const int max_y = std::min(world.Height() - 1, center_y + radius);
    const bool is_daylight =
        (sky.time_of_day >= 0.25F && sky.time_of_day <= 0.75F);
    const bool solar_ok =
        is_daylight && weather != WeatherType::kRain && weather != WeatherType::kSnow;

    struct Pos {
        int x;
        int y;
    };
    std::vector<Pos> active_sources;
    std::vector<Pos> flywheels;
    std::vector<Pos> elevator_motors;

    for (int y = min_y; y <= max_y; ++y) {
        for (int dx = -radius; dx <= radius; ++dx) {
            const int wx = world.WrapX(center_x + dx);
            const MidgroundType mid = world.GetTile(wx, y).midground;
            if (mid == MidgroundType::kSteamGenerator) {
                const std::uint64_t key = PackCoord(wx, y);
                auto it = generator_fuel_sec_.find(key);
                if (it != generator_fuel_sec_.end() && it->second > 0.0F) {
                    active_sources.push_back(Pos{wx, y});
                    if (dt > 0.0F) {
                        it->second = std::max(0.0F, it->second - dt);
                    }
                }
            } else if (mid == MidgroundType::kSolarPanel) {
                if (solar_ok && HasClearSkyAbove(world, wx, y)) {
                    active_sources.push_back(Pos{wx, y});
                }
            } else if (mid == MidgroundType::kFlywheel) {
                flywheels.push_back(Pos{wx, y});
            } else if (mid == MidgroundType::kElevatorMotor) {
                elevator_motors.push_back(Pos{wx, y});
            }
        }
    }

    constexpr std::array<std::array<int, 2>, 4> kDirs = {
        {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};

    // BFS 1: Flood from active generators along conductive tiles.
    struct Node {
        int x;
        int y;
        int dist;
    };
    std::queue<Node> q;
    for (const Pos& src : active_sources) {
        const std::uint64_t key = PackCoord(src.x, src.y);
        if (powered_tiles_.insert(key).second) {
            q.push(Node{src.x, src.y, 0});
        }
    }
    while (!q.empty()) {
        const Node cur = q.front();
        q.pop();
        if (cur.dist >= kMaxWireRange) {
            continue;
        }
        for (const auto& d : kDirs) {
            const int nx = world.WrapX(cur.x + d[0]);
            const int ny = cur.y + d[1];
            if (!IsConductiveTile(world, nx, ny)) {
                continue;
            }
            const std::uint64_t nkey = PackCoord(nx, ny);
            if (powered_tiles_.insert(nkey).second) {
                q.push(Node{nx, ny, cur.dist + 1});
            }
        }
    }

    // Step Flywheels: charge if reached by active generators; otherwise discharge as backup.
    std::vector<Pos> backup_flywheels;
    for (const Pos& fw : flywheels) {
        const std::uint64_t key = PackCoord(fw.x, fw.y);
        if (powered_tiles_.contains(key)) {
            flywheel_charge_[key] =
                std::min(kMaxFlywheelCharge, flywheel_charge_[key] + 22.0F * dt);
        } else {
            auto it = flywheel_charge_.find(key);
            if (it != flywheel_charge_.end() && it->second > 0.0F) {
                backup_flywheels.push_back(fw);
                if (dt > 0.0F) {
                    it->second = std::max(0.0F, it->second - 6.0F * dt);
                }
            }
        }
    }

    // BFS 2: Flood backup power from charged flywheels.
    for (const Pos& src : backup_flywheels) {
        const std::uint64_t key = PackCoord(src.x, src.y);
        if (powered_tiles_.insert(key).second) {
            q.push(Node{src.x, src.y, 0});
        }
    }
    while (!q.empty()) {
        const Node cur = q.front();
        q.pop();
        if (cur.dist >= kMaxWireRange) {
            continue;
        }
        for (const auto& d : kDirs) {
            const int nx = world.WrapX(cur.x + d[0]);
            const int ny = cur.y + d[1];
            if (!IsConductiveTile(world, nx, ny)) {
                continue;
            }
            const std::uint64_t nkey = PackCoord(nx, ny);
            if (powered_tiles_.insert(nkey).second) {
                q.push(Node{nx, ny, cur.dist + 1});
            }
        }
    }

    // Propagate vertical shaft power from powered Elevator Motors.
    for (const Pos& motor : elevator_motors) {
        if (!powered_tiles_.contains(PackCoord(motor.x, motor.y))) {
            continue;
        }
        for (const int step_y : {1, -1}) {
            int sy = motor.y + step_y;
            while (world.IsValidY(sy) &&
                   (world.GetTile(motor.x, sy).midground ==
                        MidgroundType::kElevatorShaft ||
                    world.GetTile(motor.x, sy).midground ==
                        MidgroundType::kElevatorMotor)) {
                powered_tiles_.insert(PackCoord(motor.x, sy));
                sy += step_y;
            }
        }
    }
}

const std::unordered_map<std::uint64_t, float>&
PowerNetwork::GeneratorFuelMap() const noexcept {
    return generator_fuel_sec_;
}

const std::unordered_map<std::uint64_t, float>&
PowerNetwork::FlywheelChargeMap() const noexcept {
    return flywheel_charge_;
}

void PowerNetwork::RestoreState(
    std::unordered_map<std::uint64_t, float> generator_fuel_sec,
    std::unordered_map<std::uint64_t, float> flywheel_charge) {
    generator_fuel_sec_ = std::move(generator_fuel_sec);
    flywheel_charge_ = std::move(flywheel_charge);
    powered_tiles_.clear();
}

}  // namespace blockheads
