#ifndef BLOCKHEADS_SRC_WORLD_CLOCK_HPP_
#define BLOCKHEADS_SRC_WORLD_CLOCK_HPP_

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace blockheads {

inline constexpr float kDayDurationSeconds = 1200.0F;
inline constexpr int kDaysPerSeason = 3;

enum class Season : std::uint8_t {
    kSpring = 0,
    kSummer,
    kAutumn,
    kWinter,
};

constexpr const char* SeasonName(Season season) noexcept {
    switch (season) {
        case Season::kSpring:
            return "Spring";
        case Season::kSummer:
            return "Summer";
        case Season::kAutumn:
            return "Autumn";
        case Season::kWinter:
            return "Winter";
    }
    return "Spring";
}

struct SkyState {
    float time_of_day = 0.36F;  // [0, 1): 0.0 midnight, 0.25 dawn, 0.5 noon, 0.75 dusk.
    int day_number = 1;
    int moon_phase = 0;         // 0..7
    Season season = Season::kSpring;
    glm::vec3 sky_top_color{0.20F, 0.45F, 0.78F};
    glm::vec3 sky_horizon_color{0.55F, 0.76F, 0.94F};
    glm::vec3 sky_light_tint{1.0F, 1.0F, 1.0F};
    float star_visibility = 0.0F;
    glm::vec2 sun_screen_offset{0.0F, 0.6F};
    glm::vec2 moon_screen_offset{0.0F, -0.6F};
};

class WorldClock {
public:
    WorldClock();

    void Advance(float dt_seconds, float speed_multiplier = 1.0F) noexcept;
    void SetTimeOfDay(float fraction) noexcept;
    void SetElapsedSeconds(double seconds) noexcept;
    void ToggleDayNight() noexcept;

    float TimeOfDay() const noexcept;
    int DayNumber() const noexcept;
    int MoonPhase() const noexcept;
    Season CurrentSeason() const noexcept;
    double ElapsedSeconds() const noexcept;

    SkyState EvaluateSky(float camera_world_x, int world_width) const noexcept;

private:
    double elapsed_seconds_ = 0.0;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_WORLD_CLOCK_HPP_
