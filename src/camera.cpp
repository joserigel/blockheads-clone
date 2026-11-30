#include "camera.hpp"

#include "world.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <cmath>

namespace blockheads {

namespace {

int FloorDiv(int value, int divisor) noexcept {
    int quotient = value / divisor;
    const int remainder = value % divisor;
    if (remainder != 0 && ((remainder < 0) != (divisor < 0))) {
        --quotient;
    }
    return quotient;
}

}  // namespace

void Camera::Configure(int world_width, int world_height) noexcept {
    world_width_ = std::max(kChunkSize, world_width);
    world_height_ = std::max(kChunkSize, world_height);
    SetCenter(center_x_, center_y_);
    SetVisibleHeight(visible_height_);
}

void Camera::SetCenter(float x, float y) noexcept {
    center_x_ = WrapCenterX(x);
    center_y_ = std::clamp(y, 0.0F, static_cast<float>(world_height_));
}

void Camera::Pan(float dx, float dy) noexcept {
    SetCenter(center_x_ + dx, center_y_ + dy);
}

void Camera::ZoomByFactor(float factor) noexcept {
    if (factor <= 0.0F) {
        return;
    }
    SetVisibleHeight(visible_height_ * factor);
}

void Camera::SetVisibleHeight(float height) noexcept {
    visible_height_ =
        std::clamp(height, kMinVisibleHeight, kMaxVisibleHeight);
}

float Camera::CenterX() const noexcept {
    return center_x_;
}

float Camera::CenterY() const noexcept {
    return center_y_;
}

float Camera::VisibleHeight() const noexcept {
    return visible_height_;
}

bool Camera::IsMapView() const noexcept {
    return visible_height_ >= kMapViewThreshold;
}

float Camera::CameraDistance() const noexcept {
    const float half_fov_rad = glm::radians(kCameraFovDegrees * 0.5F);
    return (visible_height_ * 0.5F) / std::tan(half_fov_rad);
}

glm::mat4 Camera::ViewMatrix() const noexcept {
    const float distance = CameraDistance();
    return glm::lookAt(glm::vec3(center_x_, center_y_, distance),
                       glm::vec3(center_x_, center_y_, 0.0F),
                       glm::vec3(0.0F, 1.0F, 0.0F));
}

glm::mat4 Camera::ProjectionMatrix(float aspect_ratio) const noexcept {
    const float safe_aspect = std::max(0.1F, aspect_ratio);
    const float distance = CameraDistance();
    const float near_plane = std::max(0.1F, distance * 0.02F);
    const float far_plane = distance + 64.0F;
    return glm::perspective(
        glm::radians(kCameraFovDegrees), safe_aspect, near_plane, far_plane);
}

VisibleChunkRange Camera::ComputeVisibleChunks(float aspect_ratio) const noexcept {
    const float safe_aspect = std::max(0.1F, aspect_ratio);
    const float half_fov_rad = glm::radians(kCameraFovDegrees * 0.5F);
    // Evaluate frustum bounds at the recessed backwall plane (z = -1.0) so
    // perspective-revealed edge chunks are always included.
    const float backwall_distance = CameraDistance() + 1.0F;
    const float half_h = backwall_distance * std::tan(half_fov_rad);
    const float half_w = half_h * safe_aspect;

    const int min_tile_x = static_cast<int>(std::floor(center_x_ - half_w));
    const int max_tile_x = static_cast<int>(std::floor(center_x_ + half_w));
    const int min_tile_y = static_cast<int>(std::floor(center_y_ - half_h));
    const int max_tile_y = static_cast<int>(std::floor(center_y_ + half_h));

    const int chunk_count_x = std::max(1, world_width_ / kChunkSize);
    const int chunk_count_y = std::max(1, world_height_ / kChunkSize);

    int min_cx = FloorDiv(min_tile_x, kChunkSize) - 1;
    int max_cx = FloorDiv(max_tile_x, kChunkSize) + 1;
    if (max_cx - min_cx + 1 > chunk_count_x) {
        max_cx = min_cx + chunk_count_x - 1;
    }

    const int min_cy =
        std::clamp(FloorDiv(min_tile_y, kChunkSize) - 1, 0, chunk_count_y - 1);
    const int max_cy =
        std::clamp(FloorDiv(max_tile_y, kChunkSize) + 1, 0, chunk_count_y - 1);

    return VisibleChunkRange{min_cx, max_cx, min_cy, max_cy};
}

float Camera::WrapCenterX(float x) const noexcept {
    const float width = static_cast<float>(world_width_);
    float wrapped = std::fmod(x, width);
    if (wrapped < 0.0F) {
        wrapped += width;
    }
    return wrapped;
}

}  // namespace blockheads
