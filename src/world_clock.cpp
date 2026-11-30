#include "world_clock.hpp"

#include <algorithm>
#include <cmath>

namespace blockheads {

namespace {

constexpr float kTwoPi = 6.28318530717958647692F;

glm::vec3 LerpVec3(const glm::vec3& a, const glm::vec3& b, float t) noexcept {
    return a * (1.0F - t) + b * t;
}

}  // namespace

WorldClock::WorldClock()
    : elapsed_seconds_(0.38 * static_cast<double>(kDayDurationSeconds)) {}

void WorldClock::Advance(float dt_seconds, float speed_multiplier) noexcept {
    if (dt_seconds <= 0.0F || speed_multiplier <= 0.0F) {
        return;
    }
    elapsed_seconds_ +=
        static_cast<double>(dt_seconds) * static_cast<double>(speed_multiplier);
}

void WorldClock::SetTimeOfDay(float fraction) noexcept {
    float wrapped = std::fmod(fraction, 1.0F);
    if (wrapped < 0.0F) {
        wrapped += 1.0F;
    }
    const int current_day = DayNumber() - 1;
    elapsed_seconds_ =
        (static_cast<double>(current_day) + static_cast<double>(wrapped)) *
        static_cast<double>(kDayDurationSeconds);
}

void WorldClock::SetElapsedSeconds(double seconds) noexcept {
    elapsed_seconds_ = std::max(0.0, seconds);
}

void WorldClock::ToggleDayNight() noexcept {
    const float t = TimeOfDay();
    const bool is_day = (t >= 0.25F && t <= 0.75F);
    SetTimeOfDay(is_day ? 0.02F : 0.45F);
}

float WorldClock::TimeOfDay() const noexcept {
    const double days = elapsed_seconds_ / static_cast<double>(kDayDurationSeconds);
    const double frac = days - std::floor(days);
    return static_cast<float>(frac);
}

int WorldClock::DayNumber() const noexcept {
    return static_cast<int>(
               std::floor(elapsed_seconds_ / static_cast<double>(kDayDurationSeconds))) +
           1;
}

int WorldClock::MoonPhase() const noexcept {
    return (DayNumber() - 1) % 8;
}

Season WorldClock::CurrentSeason() const noexcept {
    const int season_idx = ((DayNumber() - 1) / kDaysPerSeason) % 4;
    return static_cast<Season>(season_idx);
}

double WorldClock::ElapsedSeconds() const noexcept {
    return elapsed_seconds_;
}

SkyState WorldClock::EvaluateSky(float camera_world_x,
                                 int world_width) const noexcept {
    SkyState sky;
    sky.time_of_day = TimeOfDay();
    sky.day_number = DayNumber();
    sky.moon_phase = MoonPhase();
    sky.season = CurrentSeason();

    // Sun elevation: -1 at midnight (0.0), 0 at dawn/dusk (0.25/0.75), +1 at noon (0.5).
    const float sun_elev = -std::cos(sky.time_of_day * kTwoPi);

    const glm::vec3 night_top(0.03F, 0.06F, 0.14F);
    const glm::vec3 night_horizon(0.07F, 0.13F, 0.26F);
    const glm::vec3 dawn_top(0.24F, 0.34F, 0.58F);
    const glm::vec3 dawn_horizon(0.88F, 0.54F, 0.36F);
    const glm::vec3 day_top(0.18F, 0.46F, 0.80F);
    const glm::vec3 day_horizon(0.56F, 0.78F, 0.95F);

    const glm::vec3 night_tint(0.16F, 0.22F, 0.38F);
    const glm::vec3 dawn_tint(0.88F, 0.70F, 0.56F);
    const glm::vec3 day_tint(1.00F, 0.99F, 0.96F);

    if (sun_elev < -0.15F) {
        sky.sky_top_color = night_top;
        sky.sky_horizon_color = night_horizon;
        sky.sky_light_tint = night_tint;
        sky.star_visibility = 1.0F;
    } else if (sun_elev < 0.20F) {
        const float u = (sun_elev + 0.15F) / 0.35F;
        sky.sky_top_color = LerpVec3(night_top, dawn_top, u);
        sky.sky_horizon_color = LerpVec3(night_horizon, dawn_horizon, u);
        sky.sky_light_tint = LerpVec3(night_tint, dawn_tint, u);
        sky.star_visibility = 1.0F - u;
    } else if (sun_elev < 0.55F) {
        const float u = (sun_elev - 0.20F) / 0.35F;
        sky.sky_top_color = LerpVec3(dawn_top, day_top, u);
        sky.sky_horizon_color = LerpVec3(dawn_horizon, day_horizon, u);
        sky.sky_light_tint = LerpVec3(dawn_tint, day_tint, u);
        sky.star_visibility = 0.0F;
    } else {
        sky.sky_top_color = day_top;
        sky.sky_horizon_color = day_horizon;
        sky.sky_light_tint = day_tint;
        sky.star_visibility = 0.0F;
    }

    // Latitude-driven celestial path matching cylindrical planet orientation:
    // 0° North Pole: left->right; 90° East Equator: vertical upward;
    // 180° South Pole: right->left; 270° West Equator: vertical downward.
    const float lat =
        (world_width > 0)
            ? (kTwoPi * camera_world_x / static_cast<float>(world_width))
            : 0.0F;
    const float orbit = (sky.time_of_day - 0.5F) * kTwoPi;
    const float lat_cos = std::cos(lat);
    const float lat_sin = std::sin(lat);

    const float sun_x = std::sin(orbit) * lat_cos * 0.72F;
    const float sun_y =
        sun_elev * 0.62F + std::sin(orbit) * lat_sin * 0.32F;
    sky.sun_screen_offset = glm::vec2(sun_x, sun_y);
    sky.moon_screen_offset = glm::vec2(-sun_x, -sun_y);

    return sky;
}

}  // namespace blockheads
