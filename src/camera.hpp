#ifndef BLOCKHEADS_SRC_CAMERA_HPP_
#define BLOCKHEADS_SRC_CAMERA_HPP_

#include "world.hpp"

#include <glm/mat4x4.hpp>

namespace blockheads {

inline constexpr float kMinVisibleHeight = 8.0F;
inline constexpr float kDefaultVisibleHeight = 15.0F;
inline constexpr float kMapViewThreshold = 160.0F;
inline constexpr float kMaxVisibleHeight = 1080.0F;
inline constexpr float kCameraFovDegrees = 54.0F;

struct VisibleChunkRange {
    int min_cx = 0;
    int max_cx = 0;
    int min_cy = 0;
    int max_cy = 0;
};

struct PickResult {
    bool valid = false;
    int wrapped_x = 0;
    int unwrapped_x = 0;
    int y = 0;
    bool hit_foreground = false;
    float world_x = 0.0F;
    float world_y = 0.0F;
};

class Camera {
public:
    void Configure(int world_width, int world_height) noexcept;
    void SetCenter(float x, float y) noexcept;
    void Pan(float dx, float dy) noexcept;
    void ZoomByFactor(float factor) noexcept;
    void SetVisibleHeight(float height) noexcept;

    float CenterX() const noexcept;
    float CenterY() const noexcept;
    float VisibleHeight() const noexcept;
    bool IsMapView() const noexcept;

    float CameraDistance() const noexcept;
    glm::mat4 ViewMatrix() const noexcept;
    glm::mat4 ProjectionMatrix(float aspect_ratio) const noexcept;
    VisibleChunkRange ComputeVisibleChunks(float aspect_ratio) const noexcept;
    PickResult PickTile(const World& world,
                        float ndc_x,
                        float ndc_y,
                        float aspect_ratio) const noexcept;

private:
    float WrapCenterX(float x) const noexcept;

    int world_width_ = 1024;
    int world_height_ = 1024;
    float center_x_ = 0.5F;
    float center_y_ = 514.0F;
    float visible_height_ = kDefaultVisibleHeight;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_CAMERA_HPP_
