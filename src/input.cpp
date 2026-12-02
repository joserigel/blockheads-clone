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

bool PollEdgeTrigger(GLFWwindow* window, int key, bool& was_down) noexcept {
    const bool down = (glfwGetKey(window, key) == GLFW_PRESS);
    const bool triggered = down && !was_down;
    was_down = down;
    return triggered;
}

}  // namespace

void Input::Attach(GLFWwindow* window) noexcept {
    window_ = window;
    if (window_ != nullptr) {
        glfwSetWindowUserPointer(window_, this);
        glfwSetScrollCallback(window_, &Input::ScrollCallback);
        glfwSetCharCallback(window_, &Input::CharCallback);
    }
}

void Input::Update(Camera& camera, float dt, bool block_scroll_zoom) noexcept {
    did_manual_pan_ = false;
    time_fast_forward_held_ = false;
    if (window_ == nullptr) {
        return;
    }

    if (PollEdgeTrigger(window_, GLFW_KEY_ESCAPE, escape_key_was_down_)) {
        escape_requested_ = true;
    }

    if (text_capture_enabled_) {
        if (PollEdgeTrigger(window_, GLFW_KEY_BACKSPACE, text_backspace_was_down_)) {
            text_backspace_requested_ = true;
        }
        if (PollEdgeTrigger(window_, GLFW_KEY_ENTER, text_enter_was_down_)) {
            text_enter_requested_ = true;
        }
    } else {
        const bool recenter_down =
            IsAnyKeyPressed(window_, GLFW_KEY_C, GLFW_KEY_HOME);
        if (recenter_down && !recenter_key_was_down_) {
            recenter_requested_ = true;
        }
        recenter_key_was_down_ = recenter_down;

        if (PollEdgeTrigger(window_, GLFW_KEY_F, follow_key_was_down_)) {
            follow_toggle_requested_ = true;
        }
        const bool clear_down =
            IsAnyKeyPressed(window_, GLFW_KEY_X, GLFW_KEY_BACKSPACE);
        if (clear_down && !clear_key_was_down_) {
            clear_queue_requested_ = true;
        }
        clear_key_was_down_ = clear_down;

        if (PollEdgeTrigger(window_, GLFW_KEY_N, day_night_key_was_down_)) {
            day_night_toggle_requested_ = true;
        }
        if (PollEdgeTrigger(window_, GLFW_KEY_P, profile_key_was_down_)) {
            profile_toggle_requested_ = true;
        }
        const bool inv_down = IsAnyKeyPressed(window_, GLFW_KEY_I, GLFW_KEY_TAB);
        if (inv_down && !inventory_key_was_down_) {
            inventory_toggle_requested_ = true;
        }
        inventory_key_was_down_ = inv_down;

        const bool help_down = IsAnyKeyPressed(window_, GLFW_KEY_H, GLFW_KEY_F1);
        if (help_down && !help_key_was_down_) {
            help_toggle_requested_ = true;
        }
        help_key_was_down_ = help_down;

        if (PollEdgeTrigger(window_, GLFW_KEY_F2, camera_mode_was_down_)) {
            camera_mode_requested_ = true;
        }
        if (PollEdgeTrigger(window_, GLFW_KEY_F5, save_was_down_)) {
            save_requested_ = true;
        }
        if (PollEdgeTrigger(window_, GLFW_KEY_F9, load_was_down_)) {
            load_requested_ = true;
        }

        if (PollEdgeTrigger(window_, GLFW_KEY_Q, basket_cycle_key_was_down_)) {
            basket_cycle_requested_ = true;
        }
        if (PollEdgeTrigger(window_, GLFW_KEY_LEFT_BRACKET, paint_prev_was_down_)) {
            paint_cycle_delta_ -= 1;
        }
        if (PollEdgeTrigger(window_, GLFW_KEY_RIGHT_BRACKET, paint_next_was_down_)) {
            paint_cycle_delta_ += 1;
        }
        if (PollEdgeTrigger(window_, GLFW_KEY_G, next_worker_was_down_)) {
            next_worker_requested_ = true;
        }
        if (PollEdgeTrigger(window_, GLFW_KEY_E, eat_key_was_down_)) {
            eat_requested_ = true;
        }
        if (PollEdgeTrigger(window_, GLFW_KEY_M, meditate_key_was_down_)) {
            meditate_requested_ = true;
        }
        if (PollEdgeTrigger(window_, GLFW_KEY_Z, sleep_key_was_down_)) {
            sleep_toggle_requested_ = true;
        }

        time_fast_forward_held_ = (glfwGetKey(window_, GLFW_KEY_T) == GLFW_PRESS);

        constexpr std::array<int, kPrimarySlotCount> kSlotKeys = {{
            GLFW_KEY_1,
            GLFW_KEY_2,
            GLFW_KEY_3,
            GLFW_KEY_4,
            GLFW_KEY_5,
            GLFW_KEY_6,
            GLFW_KEY_7,
        }};
        for (int i = 0; i < kPrimarySlotCount; ++i) {
            if (glfwGetKey(window_, kSlotKeys[static_cast<std::size_t>(i)]) ==
                GLFW_PRESS) {
                selected_hotbar_slot_ = i;
                hotbar_slot_pending_ = true;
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

    const bool rmb_down =
        glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    const bool mmb_down =
        glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;
    if (rmb_down) {
        if (!right_was_down_) {
            right_press_x_ = cursor_x;
            right_press_y_ = cursor_y;
            right_dragging_ = false;
        } else if (!right_dragging_ &&
                   std::hypot(cursor_x - right_press_x_,
                              cursor_y - right_press_y_) > kLeftDragThresholdPx) {
            right_dragging_ = true;
        }
        right_was_down_ = true;
    } else {
        if (right_was_down_ && !right_dragging_) {
            pending_right_click_ = true;
            right_click_x_ = cursor_x;
            right_click_y_ = cursor_y;
        }
        right_was_down_ = false;
        right_dragging_ = false;
    }

    const bool alt_drag_held = (rmb_down && right_dragging_) || mmb_down;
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
        if (!block_scroll_zoom) {
            const float zoom_factor =
                std::pow(0.86F, static_cast<float>(pending_scroll_y_));
            camera.ZoomByFactor(zoom_factor);
        }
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

bool Input::CursorWindowPos(float& out_px,
                            float& out_py,
                            int& out_win_w,
                            int& out_win_h) const noexcept {
    if (window_ == nullptr) {
        return false;
    }
    glfwGetWindowSize(window_, &out_win_w, &out_win_h);
    if (out_win_w <= 0 || out_win_h <= 0) {
        return false;
    }
    double cx = 0.0;
    double cy = 0.0;
    glfwGetCursorPos(window_, &cx, &cy);
    out_px = static_cast<float>(cx);
    out_py = static_cast<float>(cy);
    return true;
}

bool Input::ConsumeLeftClick(float& out_px,
                             float& out_py,
                             float& out_ndc_x,
                             float& out_ndc_y,
                             int& out_win_w,
                             int& out_win_h) noexcept {
    if (!pending_left_click_ || window_ == nullptr) {
        return false;
    }
    pending_left_click_ = false;
    glfwGetWindowSize(window_, &out_win_w, &out_win_h);
    out_px = static_cast<float>(click_x_);
    out_py = static_cast<float>(click_y_);
    return WindowPixelToNdc(click_x_, click_y_, out_ndc_x, out_ndc_y);
}

bool Input::ConsumeRightClick(float& out_px,
                              float& out_py,
                              float& out_ndc_x,
                              float& out_ndc_y,
                              int& out_win_w,
                              int& out_win_h) noexcept {
    if (!pending_right_click_ || window_ == nullptr) {
        return false;
    }
    pending_right_click_ = false;
    glfwGetWindowSize(window_, &out_win_w, &out_win_h);
    out_px = static_cast<float>(right_click_x_);
    out_py = static_cast<float>(right_click_y_);
    return WindowPixelToNdc(right_click_x_, right_click_y_, out_ndc_x, out_ndc_y);
}

bool Input::ConsumeEscapeRequest() noexcept {
    const bool r = escape_requested_;
    escape_requested_ = false;
    return r;
}

void Input::RequestCloseWindow() noexcept {
    if (window_ != nullptr) {
        glfwSetWindowShouldClose(window_, GLFW_TRUE);
    }
}

bool Input::ConsumeRecenterRequest() noexcept {
    const bool r = recenter_requested_;
    recenter_requested_ = false;
    return r;
}

bool Input::ConsumeFollowToggle() noexcept {
    const bool r = follow_toggle_requested_;
    follow_toggle_requested_ = false;
    return r;
}

bool Input::ConsumeClearQueue() noexcept {
    const bool r = clear_queue_requested_;
    clear_queue_requested_ = false;
    return r;
}

bool Input::ConsumeDayNightToggle() noexcept {
    const bool r = day_night_toggle_requested_;
    day_night_toggle_requested_ = false;
    return r;
}

bool Input::ConsumeProfileToggle() noexcept {
    const bool r = profile_toggle_requested_;
    profile_toggle_requested_ = false;
    return r;
}

bool Input::ConsumeInventoryToggle() noexcept {
    const bool r = inventory_toggle_requested_;
    inventory_toggle_requested_ = false;
    return r;
}

bool Input::ConsumeHelpToggle() noexcept {
    const bool r = help_toggle_requested_;
    help_toggle_requested_ = false;
    return r;
}

bool Input::ConsumeCameraModeToggle() noexcept {
    const bool r = camera_mode_requested_;
    camera_mode_requested_ = false;
    return r;
}

bool Input::ConsumeSaveRequest() noexcept {
    const bool r = save_requested_;
    save_requested_ = false;
    return r;
}

bool Input::ConsumeLoadRequest() noexcept {
    const bool r = load_requested_;
    load_requested_ = false;
    return r;
}

bool Input::ConsumeBasketSubCycle() noexcept {
    const bool r = basket_cycle_requested_;
    basket_cycle_requested_ = false;
    return r;
}

int Input::ConsumePaintCycleDelta() noexcept {
    const int d = paint_cycle_delta_;
    paint_cycle_delta_ = 0;
    return d;
}

bool Input::ConsumeNextWorkerRequest() noexcept {
    const bool r = next_worker_requested_;
    next_worker_requested_ = false;
    return r;
}

bool Input::ConsumeEatRequest() noexcept {
    const bool r = eat_requested_;
    eat_requested_ = false;
    return r;
}

bool Input::ConsumeMeditateRequest() noexcept {
    const bool r = meditate_requested_;
    meditate_requested_ = false;
    return r;
}

bool Input::ConsumeSleepToggle() noexcept {
    const bool r = sleep_toggle_requested_;
    sleep_toggle_requested_ = false;
    return r;
}

bool Input::IsTimeFastForwardHeld() const noexcept {
    return time_fast_forward_held_;
}

bool Input::ConsumeHotbarSlot(int& out_slot) noexcept {
    if (!hotbar_slot_pending_) {
        return false;
    }
    hotbar_slot_pending_ = false;
    out_slot = selected_hotbar_slot_;
    return true;
}

bool Input::DidManualPan() const noexcept {
    return did_manual_pan_;
}

void Input::SetTextCaptureEnabled(bool enabled) noexcept {
    if (!enabled) {
        typed_chars_.clear();
        text_backspace_requested_ = false;
        text_enter_requested_ = false;
    }
    text_capture_enabled_ = enabled;
}

bool Input::ConsumeTypedText(std::string& out_chars,
                             bool& out_backspace,
                             bool& out_enter) {
    out_chars = std::move(typed_chars_);
    typed_chars_.clear();
    out_backspace = text_backspace_requested_;
    text_backspace_requested_ = false;
    out_enter = text_enter_requested_;
    text_enter_requested_ = false;
    return !out_chars.empty() || out_backspace || out_enter;
}

void Input::ScrollCallback(GLFWwindow* window,
                           double,
                           double y_offset) noexcept {
    auto* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (input != nullptr) {
        input->pending_scroll_y_ += y_offset;
    }
}

void Input::CharCallback(GLFWwindow* window, unsigned int codepoint) noexcept {
    auto* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (input != nullptr && input->text_capture_enabled_ &&
        codepoint >= 32U && codepoint < 127U) {
        input->typed_chars_.push_back(static_cast<char>(codepoint));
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
