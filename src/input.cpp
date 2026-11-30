#include "input.hpp"

#include <GLFW/glfw3.h>

#include <array>
#include <cmath>

namespace blockheads {

namespace {

constexpr double kLeftDragThresholdPx = 5.0;

bool IsAnyKeyPressed(GLFWwindow* window, int primary, int secondary) noexcept {
    return glfwGetKey(window, primary) == GLFW_PRESS ||
           glfwGetKey(window, secondary) == GLFW_PRESS;
}

}  // namespace

void Input::Attach(GLFWwindow* window) noexcept {
    window_ = window;
    if (window_ != nullptr) {
        glfwSetWindowUserPointer(window_, this);
        glfwSetScrollCallback(window_, &Input::ScrollCallback);
    }
}

void Input::Update(Camera& camera, float dt) noexcept {
    did_manual_pan_ = false;
    time_fast_forward_held_ = false;
    if (window_ == nullptr) {
        return;
    }

    if (glfwGetKey(window_, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window_, GLFW_TRUE);
    }

    const bool recenter_down =
        IsAnyKeyPressed(window_, GLFW_KEY_C, GLFW_KEY_HOME);
    if (recenter_down && !recenter_key_was_down_) {
        recenter_requested_ = true;
    }
    recenter_key_was_down_ = recenter_down;

    const bool follow_down = (glfwGetKey(window_, GLFW_KEY_F) == GLFW_PRESS);
    if (follow_down && !follow_key_was_down_) {
        follow_toggle_requested_ = true;
    }
    follow_key_was_down_ = follow_down;

    const bool clear_down =
        IsAnyKeyPressed(window_, GLFW_KEY_X, GLFW_KEY_BACKSPACE);
    if (clear_down && !clear_key_was_down_) {
        clear_queue_requested_ = true;
    }
    clear_key_was_down_ = clear_down;

    const bool day_night_down = (glfwGetKey(window_, GLFW_KEY_N) == GLFW_PRESS);
    if (day_night_down && !day_night_key_was_down_) {
        day_night_toggle_requested_ = true;
    }
    day_night_key_was_down_ = day_night_down;

    time_fast_forward_held_ = (glfwGetKey(window_, GLFW_KEY_T) == GLFW_PRESS);

    constexpr std::array<std::pair<int, HeldItem>, 8> kHotbarKeys = {{
        {GLFW_KEY_1, HeldItem::kHand},
        {GLFW_KEY_2, HeldItem::kFlintPickaxe},
        {GLFW_KEY_3, HeldItem::kFlintSpade},
        {GLFW_KEY_4, HeldItem::kPlaceDirt},
        {GLFW_KEY_5, HeldItem::kPlaceStone},
        {GLFW_KEY_6, HeldItem::kPlaceGlass},
        {GLFW_KEY_7, HeldItem::kPlaceTorch},
        {GLFW_KEY_8, HeldItem::kPlacePlatform},
    }};
    for (const auto& [key, item] : kHotbarKeys) {
        if (glfwGetKey(window_, key) == GLFW_PRESS) {
            selected_item_ = item;
            selected_item_pending_ = true;
        }
    }

    float pan_dir_x = 0.0F;
    float pan_dir_y = 0.0F;
    if (IsAnyKeyPressed(window_, GLFW_KEY_A, GLFW_KEY_LEFT)) {
        pan_dir_x -= 1.0F;
    }
    if (IsAnyKeyPressed(window_, GLFW_KEY_D, GLFW_KEY_RIGHT)) {
        pan_dir_x += 1.0F;
    }
    if (IsAnyKeyPressed(window_, GLFW_KEY_S, GLFW_KEY_DOWN)) {
        pan_dir_y -= 1.0F;
    }
    if (IsAnyKeyPressed(window_, GLFW_KEY_W, GLFW_KEY_UP)) {
        pan_dir_y += 1.0F;
    }

    if (pan_dir_x != 0.0F || pan_dir_y != 0.0F) {
        const float pan_speed = camera.VisibleHeight() * 0.90F * dt;
        camera.Pan(pan_dir_x * pan_speed, pan_dir_y * pan_speed);
        did_manual_pan_ = true;
    }

    double cursor_x = 0.0;
    double cursor_y = 0.0;
    glfwGetCursorPos(window_, &cursor_x, &cursor_y);

    int window_width = 0;
    int window_height = 0;
    glfwGetWindowSize(window_, &window_width, &window_height);
    const float units_per_pixel =
        (window_height > 0)
            ? (camera.VisibleHeight() / static_cast<float>(window_height))
            : 0.0F;

    const bool alt_drag_held =
        glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS ||
        glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;
    if (alt_drag_held) {
        if (alt_dragging_ && units_per_pixel > 0.0F) {
            const float dx = static_cast<float>(cursor_x - last_cursor_x_);
            const float dy = static_cast<float>(cursor_y - last_cursor_y_);
            if (std::abs(dx) > 0.0F || std::abs(dy) > 0.0F) {
                camera.Pan(-dx * units_per_pixel, dy * units_per_pixel);
                did_manual_pan_ = true;
            }
        }
        alt_dragging_ = true;
    } else {
        alt_dragging_ = false;
    }

    const bool left_down =
        glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    if (left_down) {
        if (!left_was_down_) {
            left_press_x_ = cursor_x;
            left_press_y_ = cursor_y;
            left_dragging_ = false;
        } else {
            if (!left_dragging_ &&
                std::hypot(cursor_x - left_press_x_,
                           cursor_y - left_press_y_) > kLeftDragThresholdPx) {
                left_dragging_ = true;
            }
            if (left_dragging_ && units_per_pixel > 0.0F) {
                const float dx = static_cast<float>(cursor_x - last_cursor_x_);
                const float dy = static_cast<float>(cursor_y - last_cursor_y_);
                if (std::abs(dx) > 0.0F || std::abs(dy) > 0.0F) {
                    camera.Pan(-dx * units_per_pixel, dy * units_per_pixel);
                    did_manual_pan_ = true;
                }
            }
        }
        left_was_down_ = true;
    } else {
        if (left_was_down_ && !left_dragging_) {
            pending_left_click_ = true;
            click_x_ = cursor_x;
            click_y_ = cursor_y;
        }
        left_was_down_ = false;
        left_dragging_ = false;
    }

    last_cursor_x_ = cursor_x;
    last_cursor_y_ = cursor_y;

    if (pending_scroll_y_ != 0.0) {
        const float zoom_factor =
            std::pow(0.86F, static_cast<float>(pending_scroll_y_));
        camera.ZoomByFactor(zoom_factor);
        pending_scroll_y_ = 0.0;
    }

    if (IsAnyKeyPressed(window_, GLFW_KEY_EQUAL, GLFW_KEY_KP_ADD)) {
        camera.ZoomByFactor(std::pow(0.45F, dt));
    }
    if (IsAnyKeyPressed(window_, GLFW_KEY_MINUS, GLFW_KEY_KP_SUBTRACT)) {
        camera.ZoomByFactor(std::pow(2.20F, dt));
    }
}

bool Input::CursorNdc(float& out_ndc_x, float& out_ndc_y) const noexcept {
    if (window_ == nullptr) {
        return false;
    }
    double cursor_x = 0.0;
    double cursor_y = 0.0;
    glfwGetCursorPos(window_, &cursor_x, &cursor_y);
    return WindowPixelToNdc(cursor_x, cursor_y, out_ndc_x, out_ndc_y);
}

bool Input::ConsumeLeftClickNdc(float& out_ndc_x, float& out_ndc_y) noexcept {
    if (!pending_left_click_) {
        return false;
    }
    pending_left_click_ = false;
    return WindowPixelToNdc(click_x_, click_y_, out_ndc_x, out_ndc_y);
}

bool Input::ConsumeRecenterRequest() noexcept {
    const bool requested = recenter_requested_;
    recenter_requested_ = false;
    return requested;
}

bool Input::ConsumeFollowToggle() noexcept {
    const bool requested = follow_toggle_requested_;
    follow_toggle_requested_ = false;
    return requested;
}

bool Input::ConsumeClearQueue() noexcept {
    const bool requested = clear_queue_requested_;
    clear_queue_requested_ = false;
    return requested;
}

bool Input::ConsumeDayNightToggle() noexcept {
    const bool requested = day_night_toggle_requested_;
    day_night_toggle_requested_ = false;
    return requested;
}

bool Input::IsTimeFastForwardHeld() const noexcept {
    return time_fast_forward_held_;
}

bool Input::ConsumeSelectedItem(HeldItem& out_item) noexcept {
    if (!selected_item_pending_) {
        return false;
    }
    selected_item_pending_ = false;
    out_item = selected_item_;
    return true;
}

bool Input::DidManualPan() const noexcept {
    return did_manual_pan_;
}

void Input::ScrollCallback(GLFWwindow* window,
                           double,
                           double y_offset) noexcept {
    auto* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (input != nullptr) {
        input->pending_scroll_y_ += y_offset;
    }
}

bool Input::WindowPixelToNdc(double px,
                             double py,
                             float& out_ndc_x,
                             float& out_ndc_y) const noexcept {
    if (window_ == nullptr) {
        return false;
    }
    int width = 0;
    int height = 0;
    glfwGetWindowSize(window_, &width, &height);
    if (width <= 0 || height <= 0) {
        return false;
    }
    out_ndc_x =
        static_cast<float>((px / static_cast<double>(width)) * 2.0 - 1.0);
    out_ndc_y =
        static_cast<float>(1.0 - (py / static_cast<double>(height)) * 2.0);
    return out_ndc_x >= -1.0F && out_ndc_x <= 1.0F &&
           out_ndc_y >= -1.0F && out_ndc_y <= 1.0F;
}

}  // namespace blockheads
